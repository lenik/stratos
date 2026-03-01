#ifndef STRATOS_MODULE_MODULEMANAGER_HPP
#define STRATOS_MODULE_MODULEMANAGER_HPP

#include "ModuleInterface.hpp"
#include "../core/Database.hpp"
#include "../core/EventManager.hpp"

#include <dlfcn.h>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>
#include <thread>
#include <atomic>

namespace stratos::module {

/**
 * @brief Module instance information
 */
struct ModuleInstance {
    std::string name;
    std::string version;
    std::string path;
    void* libraryHandle;
    IModule* instance;
    ModuleState state;
    nlohmann::json config;
    std::string error;
    int healthCheckFailures;
    std::string lastHealthCheck;
};

/**
 * @brief Module Manager for Stratos
 * 
 * Handles module discovery, loading, lifecycle management
 */
class ModuleManager {
public:
    /**
     * @brief Get the singleton instance
     * @return ModuleManager instance
     */
    static ModuleManager& getInstance();
    
    /**
     * @brief Initialize module manager
     * @param modulesPath Path to modules directory
     * @return true if successful
     */
    bool initialize(const std::string& modulesPath = "/opt/strato/modules");
    
    /**
     * @brief Shutdown module manager
     */
    void shutdown();
    
    // Module Discovery & Loading
    
    /**
     * @brief Discover available modules
     * @return Number of modules discovered
     */
    int discoverModules();
    
    /**
     * @brief Load a module
     * @param name Module name
     * @return true if successful
     */
    bool loadModule(const std::string& name);
    
    /**
     * @brief Unload a module
     * @param name Module name
     * @param force Force unload
     * @return true if successful
     */
    bool unloadModule(const std::string& name, bool force = false);
    
    /**
     * @brief Reload a module
     * @param name Module name
     * @return true if successful
     */
    bool reloadModule(const std::string& name);
    
    // Module Lifecycle
    
    /**
     * @brief Start a module
     * @param name Module name
     * @return true if successful
     */
    bool startModule(const std::string& name);
    
    /**
     * @brief Stop a module
     * @param name Module name
     * @param force Force stop
     * @return true if successful
     */
    bool stopModule(const std::string& name, bool force = false);
    
    /**
     * @brief Restart a module
     * @param name Module name
     * @return true if successful
     */
    bool restartModule(const std::string& name);
    
    /**
     * @brief Pause a module
     * @param name Module name
     * @return true if successful
     */
    bool pauseModule(const std::string& name);
    
    /**
     * @brief Resume a module
     * @param name Module name
     * @return true if successful
     */
    bool resumeModule(const std::string& name);
    
    // Module Information
    
    /**
     * @brief Get module instance
     * @param name Module name
     * @return Module instance if exists
     */
    std::optional<ModuleInstance> getModule(const std::string& name) const;
    
    /**
     * @brief List all modules
     * @return Vector of module instances
     */
    std::vector<ModuleInstance> listModules() const;
    
    /**
     * @brief List modules by state
     * @param state Module state
     * @return Vector of module instances
     */
    std::vector<ModuleInstance> listModulesByState(ModuleState state) const;
    
    /**
     * @brief Check if module is loaded
     * @param name Module name
     * @return true if loaded
     */
    bool isModuleLoaded(const std::string& name) const;
    
    /**
     * @brief Check if module is running
     * @param name Module name
     * @return true if running
     */
    bool isModuleRunning(const std::string& name) const;
    
    // Module Configuration
    
    /**
     * @brief Configure a module
     * @param name Module name
     * @param config Configuration
     * @return true if successful
     */
    bool configureModule(const std::string& name, const nlohmann::json& config);
    
    /**
     * @brief Get module configuration
     * @param name Module name
     * @return Configuration if exists
     */
    std::optional<nlohmann::json> getModuleConfig(const std::string& name) const;
    
    // Module Health & Metrics
    
    /**
     * @brief Perform health check on module
     * @param name Module name
     * @return Health status
     */
    HealthStatus checkModuleHealth(const std::string& name);
    
    /**
     * @brief Perform health checks on all modules
     */
    void checkAllModuleHealth();
    
    /**
     * @brief Get module metrics
     * @param name Module name
     * @return Module metrics
     */
    ModuleMetrics getModuleMetrics(const std::string& name);
    
    // Module Backup/Restore
    
    /**
     * @brief Create module backup
     * @param name Module name
     * @param path Backup path
     * @return true if successful
     */
    bool backupModule(const std::string& name, const std::string& path);
    
    /**
     * @brief Restore module from backup
     * @param name Module name
     * @param path Backup path
     * @return true if successful
     */
    bool restoreModule(const std::string& name, const std::string& path);
    
private:
    ModuleManager() = default;
    ~ModuleManager();
    
    // Non-copyable
    ModuleManager(const ModuleManager&) = delete;
    ModuleManager& operator=(const ModuleManager&) = delete;
    
    mutable std::mutex mutex;
    std::string modulesPath;
    std::map<std::string, ModuleInstance> modules;
    
    std::thread healthCheckThread;
    std::atomic<bool> running;
    std::atomic<bool> healthThreadStarted;
    
    /**
     * @brief Health check thread function
     */
    void healthCheckLoop();
    
    /**
     * @brief Load module from shared library
     * @param path Path to library
     * @return Module instance or nullptr
     */
    IModule* loadModuleFromLibrary(const std::string& path);
    
    /**
     * @brief Unload module library
     * @param instance Module instance
     * @return true if successful
     */
    bool unloadModuleLibrary(ModuleInstance& instance);
    
    /**
     * @brief Save module to database
     * @param instance Module instance
     * @return true if successful
     */
    bool saveModuleToDatabase(const ModuleInstance& instance);
    
    /**
     * @brief Load modules from database
     * @return true if successful
     */
    bool loadModulesFromDatabase();
    
    /**
     * @brief Get module state string
     * @param state Module state
     * @return State string
     */
    static std::string stateToString(ModuleState state);
};

} // namespace stratos::module

#endif // STRATOS_MODULE_MODULEMANAGER_HPP
