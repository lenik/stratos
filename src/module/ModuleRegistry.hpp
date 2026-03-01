#ifndef STRATOS_MODULE_MODULEREGISTRY_HPP
#define STRATOS_MODULE_MODULEREGISTRY_HPP

#include "ModuleInterface.hpp"
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace stratos::module {

/**
 * @brief Module dependency information
 */
struct ModuleDependency {
    std::string name;
    std::string version;
    bool required;
};

/**
 * @brief Module metadata information
 */
struct ModuleMetadata {
    std::string name;
    std::string version;
    std::string description;
    std::string author;
    std::string license;
    std::vector<ModuleDependency> dependencies;
    std::vector<std::string> provides;
    std::map<std::string, std::string> compatibility;
};

/**
 * @brief Module Registry for tracking available modules
 */
class ModuleRegistry {
public:
    static ModuleRegistry& getInstance();
    
    bool initialize();
    void shutdown();
    
    // Module Registration
    bool registerModule(const ModuleMetadata& metadata);
    bool unregisterModule(const std::string& name);
    
    // Module Discovery
    std::optional<ModuleMetadata> getModule(const std::string& name) const;
    std::vector<ModuleMetadata> listModules() const;
    std::vector<ModuleMetadata> listModulesByProvider(const std::string& provider) const;
    
    // Dependency Resolution
    std::vector<std::string> getDependencies(const std::string& name) const;
    bool checkDependencies(const std::string& name) const;
    std::vector<std::string> getDependents(const std::string& name) const;
    
    // Compatibility
    bool isCompatible(const std::string& moduleName, const std::string& coreVersion) const;
    
private:
    ModuleRegistry() = default;
    ~ModuleRegistry() = default;
    
    mutable std::mutex mutex;
    std::map<std::string, ModuleMetadata> modules;
};

} // namespace stratos::module

#endif
