#include "ModuleRegistry.hpp"
#include "../core/Logger.hpp"

namespace stratos::module {

ModuleRegistry& ModuleRegistry::getInstance() {
    static ModuleRegistry instance;
    return instance;
}

bool ModuleRegistry::initialize() {
    LOG_INFO("ModuleRegistry", "Module Registry initialized");
    return true;
}

void ModuleRegistry::shutdown() {
    modules.clear();
    LOG_INFO("ModuleRegistry", "Module Registry shutdown");
}

bool ModuleRegistry::registerModule(const ModuleMetadata& metadata) {
    std::lock_guard<std::mutex> lock(mutex);
    modules[metadata.name] = metadata;
    LOG_INFO("ModuleRegistry", "Registered module: " + metadata.name + " v" + metadata.version);
    return true;
}

bool ModuleRegistry::unregisterModule(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex);
    return modules.erase(name) > 0;
}

std::optional<ModuleMetadata> ModuleRegistry::getModule(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = modules.find(name);
    return it != modules.end() ? std::make_optional(it->second) : std::nullopt;
}

std::vector<ModuleMetadata> ModuleRegistry::listModules() const {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<ModuleMetadata> result;
    for (const auto& [name, metadata] : modules) {
        result.push_back(metadata);
    }
    return result;
}

std::vector<ModuleMetadata> ModuleRegistry::listModulesByProvider(const std::string& provider) const {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<ModuleMetadata> result;
    for (const auto& [name, metadata] : modules) {
        if (metadata.author == provider) {
            result.push_back(metadata);
        }
    }
    return result;
}

std::vector<std::string> ModuleRegistry::getDependencies(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<std::string> deps;
    
    auto it = modules.find(name);
    if (it != modules.end()) {
        for (const auto& dep : it->second.dependencies) {
            deps.push_back(dep.name);
        }
    }
    return deps;
}

bool ModuleRegistry::checkDependencies(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(name);
    if (it == modules.end()) {
        return false;
    }
    
    for (const auto& dep : it->second.dependencies) {
        if (dep.required && modules.find(dep.name) == modules.end()) {
            LOG_ERROR("ModuleRegistry", "Missing required dependency: " + dep.name);
            return false;
        }
    }
    return true;
}

std::vector<std::string> ModuleRegistry::getDependents(const std::string& name) const {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<std::string> dependents;
    
    for (const auto& [moduleName, metadata] : modules) {
        for (const auto& dep : metadata.dependencies) {
            if (dep.name == name) {
                dependents.push_back(moduleName);
            }
        }
    }
    return dependents;
}

bool ModuleRegistry::isCompatible(const std::string& moduleName, const std::string& coreVersion) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = modules.find(moduleName);
    if (it == modules.end()) {
        return false;
    }
    
    auto compatIt = it->second.compatibility.find("core");
    if (compatIt != it->second.compatibility.end()) {
        // Simple version check - production should use semver
        return compatIt->second == coreVersion || compatIt->second == "*";
    }
    
    return true; // No compatibility requirements
}

} // namespace stratos::module
