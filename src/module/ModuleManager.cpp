#include "ModuleManager.hpp"
#include "../core/Logger.hpp"
#include "../core/Configuration.hpp"
#include "../utils/Utils.hpp"

#include <filesystem>
#include <thread>
#include <chrono>
#include <memory>

using namespace std::chrono_literals;

namespace stratos::module {

ModuleManager& ModuleManager::getInstance() {
    static ModuleManager instance;
    return instance;
}

ModuleManager::~ModuleManager() {
    shutdown();
}

bool ModuleManager::initialize(const std::string& modulesPath) {
    std::lock_guard<std::mutex> lock(mutex);
    
    try {
        LOG_INFO("ModuleManager", "Initializing Module Manager...");
        
        this->modulesPath = modulesPath;
        running = true;
        
        // Create modules directory if it doesn't exist
        std::filesystem::create_directories(modulesPath);
        
        // Load modules from database
        loadModulesFromDatabase();
        
        // Discover available modules
        discoverModules();
        
        // Start health check thread
        healthThreadStarted = false;
        healthCheckThread = std::thread(&ModuleManager::healthCheckLoop, this);
        healthThreadStarted = true;
        
        LOG_INFO("ModuleManager", "Module Manager initialized. Path: " + modulesPath);
        LOG_INFO("ModuleManager", "Discovered " + std::to_string(modules.size()) + " modules");
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("ModuleManager", std::string("Initialization failed: ") + e.what());
        return false;
    }
}

void ModuleManager::shutdown() {
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (!running) return;
        running = false;
    }
    
    LOG_INFO("ModuleManager", "Shutting down Module Manager...");
    
    // Stop all modules
    for (auto& [name, instance] : modules) {
        if (instance.state == ModuleState::RUNNING) {
            stopModule(name);
        }
    }
    
    // Wait for health check thread
    if (healthThreadStarted && healthCheckThread.joinable()) {
        healthCheckThread.join();
    }
    
    // Unload all modules
    for (auto& [name, instance] : modules) {
        unloadModule(name, true);
    }
    
    modules.clear();
    LOG_INFO("ModuleManager", "Module Manager shutdown complete");
}

int ModuleManager::discoverModules() {
    std::lock_guard<std::mutex> lock(mutex);
    
    int count = 0;
    
    try {
        if (!std::filesystem::exists(modulesPath)) {
            LOG_WARNING("ModuleManager", "Modules path does not exist: " + modulesPath);
            return 0;
        }
        
        for (const auto& entry : std::filesystem::directory_iterator(modulesPath)) {
            if (entry.is_directory()) {
                std::string name = entry.path().filename().string();
                
                // Check for manifest.json
                auto manifestPath = entry.path() / "manifest.json";
                if (std::filesystem::exists(manifestPath)) {
                    if (modules.find(name) == modules.end()) {
                        ModuleInstance instance;
                        instance.name = name;
                        instance.path = entry.path().string();
                        instance.state = ModuleState::UNINSTALLED;
                        instance.libraryHandle = nullptr;
                        instance.instance = nullptr;
                        
                        // Read manifest
                        std::ifstream file(manifestPath);
                        if (file.is_open()) {
                            nlohmann::json manifest = nlohmann::json::parse(file);
                            instance.version = manifest.value("version", "1.0.0");
                            instance.config = manifest.value("config", nlohmann::json::object());
                        }
                        
                        modules[name] = instance;
                        count++;
                        LOG_INFO("ModuleManager", "Discovered module: " + name + " v" + instance.version);
                    }
                }
            }
        }
    } catch (const std::exception& e) {
        LOG_ERROR("ModuleManager", std::string("Failed to discover modules: ") + e.what());
    }
    
    return count;
}

bool ModuleManager::loadModule(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end()) {
        LOG_ERROR("ModuleManager", "Module not found: " + name);
        return false;
    }
    
    if (it->second.state != ModuleState::UNINSTALLED) {
        LOG_WARNING("ModuleManager", "Module " + name + " is already loaded");
        return true;
    }
    
    try {
        LOG_INFO("ModuleManager", "Loading module: " + name);
        
        // Look for shared library
        std::string libPath = it->second.path + "/lib" + name + ".so";
        if (!std::filesystem::exists(libPath)) {
            libPath = it->second.path + "/module.so";
        }
        
        if (!std::filesystem::exists(libPath)) {
            LOG_ERROR("ModuleManager", "Module library not found: " + libPath);
            it->second.error = "Library not found";
            return false;
        }
        
        // Load library
        void* handle = dlopen(libPath.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!handle) {
            LOG_ERROR("ModuleManager", "Failed to load library: " + std::string(dlerror()));
            it->second.error = dlerror();
            return false;
        }
        
        // Get create function
        using CreateFunc = IModule*(*)();
        CreateFunc createModule = (CreateFunc)dlsym(handle, "create_module");
        if (!createModule) {
            LOG_ERROR("ModuleManager", "create_module not found: " + std::string(dlerror()));
            dlclose(handle);
            it->second.error = dlerror();
            return false;
        }
        
        // Create module instance
        IModule* module = createModule();
        if (!module) {
            LOG_ERROR("ModuleManager", "create_module returned null");
            dlclose(handle);
            it->second.error = "create_module returned null";
            return false;
        }
        
        // Initialize module
        if (!module->initialize(it->second.config)) {
            LOG_ERROR("ModuleManager", "Module initialization failed");
            delete module;
            dlclose(handle);
            it->second.error = "Initialization failed";
            return false;
        }
        
        it->second.libraryHandle = handle;
        it->second.instance = module;
        it->second.state = ModuleState::INSTALLED;
        
        saveModuleToDatabase(it->second);
        
        core::EventManager::getInstance().dispatch("module.loaded", {
            {"name", name},
            {"version", it->second.version}
        });
        
        LOG_INFO("ModuleManager", "Module " + name + " loaded successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("ModuleManager", std::string("Failed to load module: ") + e.what());
        it->second.error = e.what();
        return false;
    }
}

bool ModuleManager::unloadModule(const std::string& name, bool force) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end()) {
        LOG_ERROR("ModuleManager", "Module not found: " + name);
        return false;
    }
    
    if (it->second.state == ModuleState::RUNNING && !force) {
        LOG_ERROR("ModuleManager", "Module " + name + " is running, stop first");
        return false;
    }
    
    try {
        LOG_INFO("ModuleManager", "Unloading module: " + name);
        
        if (it->second.instance) {
            it->second.instance->shutdown();
            delete it->second.instance;
            it->second.instance = nullptr;
        }
        
        if (it->second.libraryHandle) {
            dlclose(it->second.libraryHandle);
            it->second.libraryHandle = nullptr;
        }
        
        it->second.state = ModuleState::UNINSTALLED;
        
        core::EventManager::getInstance().dispatch("module.unloaded", {{"name", name}});
        
        LOG_INFO("ModuleManager", "Module " + name + " unloaded");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("ModuleManager", std::string("Failed to unload module: ") + e.what());
        return false;
    }
}

bool ModuleManager::reloadModule(const std::string& name) {
    stopModule(name, true);
    unloadModule(name, true);
    
    if (!loadModule(name)) {
        return false;
    }
    
    return startModule(name);
}

bool ModuleManager::startModule(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end()) {
        LOG_ERROR("ModuleManager", "Module not found: " + name);
        return false;
    }
    
    if (it->second.state != ModuleState::INSTALLED && 
        it->second.state != ModuleState::STOPPED) {
        LOG_ERROR("ModuleManager", "Module " + name + " is not in a startable state");
        return false;
    }
    
    try {
        LOG_INFO("ModuleManager", "Starting module: " + name);
        
        if (!it->second.instance) {
            LOG_ERROR("ModuleManager", "Module " + name + " is not loaded");
            return false;
        }
        
        if (!it->second.instance->start()) {
            LOG_ERROR("ModuleManager", "Module " + name + " failed to start");
            return false;
        }
        
        it->second.state = ModuleState::RUNNING;
        
        core::EventManager::getInstance().dispatch("module.started", {{"name", name}});
        
        LOG_INFO("ModuleManager", "Module " + name + " started");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("ModuleManager", std::string("Failed to start module: ") + e.what());
        return false;
    }
}

bool ModuleManager::stopModule(const std::string& name, bool force) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end()) {
        LOG_ERROR("ModuleManager", "Module not found: " + name);
        return false;
    }
    
    if (it->second.state != ModuleState::RUNNING) {
        LOG_WARNING("ModuleManager", "Module " + name + " is not running");
        return true;
    }
    
    try {
        LOG_INFO("ModuleManager", "Stopping module: " + name + (force ? " (force)" : ""));
        
        if (!it->second.instance) {
            return false;
        }
        
        if (!it->second.instance->stop()) {
            if (!force) {
                LOG_ERROR("ModuleManager", "Module " + name + " failed to stop");
                return false;
            }
        }
        
        it->second.state = ModuleState::STOPPED;
        
        core::EventManager::getInstance().dispatch("module.stopped", {{"name", name}});
        
        LOG_INFO("ModuleManager", "Module " + name + " stopped");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("ModuleManager", std::string("Failed to stop module: ") + e.what());
        return false;
    }
}

bool ModuleManager::restartModule(const std::string& name) {
    stopModule(name);
    std::this_thread::sleep_for(100ms);
    return startModule(name);
}

bool ModuleManager::pauseModule(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end() || !it->second.instance) {
        return false;
    }
    
    if (it->second.state != ModuleState::RUNNING) {
        return false;
    }
    
    if (it->second.instance->pause()) {
        it->second.state = ModuleState::PAUSED;
        return true;
    }
    
    return false;
}

bool ModuleManager::resumeModule(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end() || !it->second.instance) {
        return false;
    }
    
    if (it->second.state != ModuleState::PAUSED) {
        return false;
    }
    
    if (it->second.instance->resume()) {
        it->second.state = ModuleState::RUNNING;
        return true;
    }
    
    return false;
}

std::optional<ModuleInstance> ModuleManager::getModule(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it != modules.end()) {
        return it->second;
    }
    return std::nullopt;
}

std::vector<ModuleInstance> ModuleManager::listModules() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<ModuleInstance> result;
    for (const auto& [name, instance] : modules) {
        result.push_back(instance);
    }
    return result;
}

std::vector<ModuleInstance> ModuleManager::listModulesByState(ModuleState state) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<ModuleInstance> result;
    for (const auto& [name, instance] : modules) {
        if (instance.state == state) {
            result.push_back(instance);
        }
    }
    return result;
}

bool ModuleManager::isModuleLoaded(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    return it != modules.end() && it->second.state != ModuleState::UNINSTALLED;
}

bool ModuleManager::isModuleRunning(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    return it != modules.end() && it->second.state == ModuleState::RUNNING;
}

bool ModuleManager::configureModule(const std::string& name, const nlohmann::json& config) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end() || !it->second.instance) {
        return false;
    }
    
    if (it->second.instance->configure(config)) {
        it->second.config = config;
        saveModuleToDatabase(it->second);
        return true;
    }
    
    return false;
}

std::optional<nlohmann::json> ModuleManager::getModuleConfig(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it != modules.end()) {
        return it->second.config;
    }
    return std::nullopt;
}

HealthStatus ModuleManager::checkModuleHealth(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end() || !it->second.instance) {
        return {false, "error", "Module not found", 0, 0};
    }
    
    auto status = it->second.instance->healthCheck();
    it->second.lastHealthCheck = utils::getCurrentTimestamp();
    
    if (status.healthy) {
        it->second.healthCheckFailures = 0;
    } else {
        it->second.healthCheckFailures++;
    }
    
    return status;
}

void ModuleManager::checkAllModuleHealth() {
    std::lock_guard<std::mutex> lock(mutex);
    
    for (auto& [name, instance] : modules) {
        if (instance.state == ModuleState::RUNNING && instance.instance) {
            auto status = instance.instance->healthCheck();
            instance.lastHealthCheck = utils::getCurrentTimestamp();
            
            if (!status.healthy) {
                instance.healthCheckFailures++;
                LOG_WARNING("ModuleManager", "Module " + name + " health check failed: " + status.message);
                
                if (instance.healthCheckFailures >= 3) {
                    LOG_ERROR("ModuleManager", "Module " + name + " has failed 3 health checks");
                    // Could auto-restart here
                }
            } else {
                instance.healthCheckFailures = 0;
            }
        }
    }
}

ModuleMetrics ModuleManager::getModuleMetrics(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end() || !it->second.instance) {
        return {};
    }
    
    return it->second.instance->getMetrics();
}

bool ModuleManager::backupModule(const std::string& name, const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end() || !it->second.instance) {
        return false;
    }
    
    return it->second.instance->backup(path);
}

bool ModuleManager::restoreModule(const std::string& name, const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end() || !it->second.instance) {
        return false;
    }
    
    return it->second.instance->restore(path);
}

void ModuleManager::healthCheckLoop() {
    LOG_INFO("ModuleManager", "Health check thread started");
    
    while (running) {
        try {
            checkAllModuleHealth();
        } catch (const std::exception& e) {
            LOG_ERROR("ModuleManager", std::string("Health check error: ") + e.what());
        }
        
        std::this_thread::sleep_for(30s);
    }
    
    LOG_INFO("ModuleManager", "Health check thread stopped");
}

IModule* ModuleManager::loadModuleFromLibrary(const std::string& path) {
    void* handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        LOG_ERROR("ModuleManager", "Failed to load library: " + std::string(dlerror()));
        return nullptr;
    }
    
    using CreateFunc = IModule*(*)();
    CreateFunc createModule = (CreateFunc)dlsym(handle, "create_module");
    if (!createModule) {
        LOG_ERROR("ModuleManager", "create_module not found");
        dlclose(handle);
        return nullptr;
    }
    
    return createModule();
}

bool ModuleManager::unloadModuleLibrary(ModuleInstance& instance) {
    if (instance.libraryHandle) {
        using DestroyFunc = void(*)(IModule*);
        DestroyFunc destroyModule = (DestroyFunc)dlsym(instance.libraryHandle, "destroy_module");
        
        if (destroyModule && instance.instance) {
            destroyModule(instance.instance);
        }
        
        dlclose(instance.libraryHandle);
        instance.libraryHandle = nullptr;
        instance.instance = nullptr;
        return true;
    }
    return false;
}

bool ModuleManager::saveModuleToDatabase(const ModuleInstance& instance) {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = R"(
            INSERT OR REPLACE INTO modules (
                name, version, enabled, config, installed_at
            ) VALUES (?, ?, ?, ?, ?)
        )";
        
        db.execute(sql, std::vector<std::string>{
            instance.name,
            instance.version,
            instance.state != ModuleState::UNINSTALLED ? "1" : "0",
            instance.config.dump(),
            utils::getCurrentTimestamp()
        });
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("ModuleManager", std::string("Failed to save module: ") + e.what());
        return false;
    }
}

bool ModuleManager::loadModulesFromDatabase() {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = "SELECT * FROM modules ORDER BY name";
        auto results = db.query(sql);
        
        for (auto& row : results) {
            ModuleInstance instance;
            instance.name = row["name"];
            instance.version = row["version"];
            instance.state = row["enabled"] == "1" ? ModuleState::INSTALLED : ModuleState::UNINSTALLED;
            instance.config = nlohmann::json::parse(row["config"]);
            
            modules[instance.name] = instance;
        }
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("ModuleManager", std::string("Failed to load modules: ") + e.what());
        return false;
    }
}

std::string ModuleManager::stateToString(ModuleState state) {
    switch (state) {
        case ModuleState::UNINSTALLED: return "uninstalled";
        case ModuleState::INSTALLED: return "installed";
        case ModuleState::CONFIGURING: return "configuring";
        case ModuleState::STARTING: return "starting";
        case ModuleState::RUNNING: return "running";
        case ModuleState::PAUSED: return "paused";
        case ModuleState::STOPPING: return "stopping";
        case ModuleState::STOPPED: return "stopped";
        case ModuleState::ERROR: return "error";
        default: return "unknown";
    }
}

} // namespace stratos::module
