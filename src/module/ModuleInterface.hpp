#ifndef STRATOS_MODULE_MODULEINTERFACE_HPP
#define STRATOS_MODULE_MODULEINTERFACE_HPP

#include <nlohmann/json.hpp>

#include <map>
#include <string>

namespace stratos::module {

/**
 * @brief Module state enumeration
 */
enum class ModuleState {
    UNINSTALLED,
    INSTALLED,
    CONFIGURING,
    STARTING,
    RUNNING,
    PAUSED,
    STOPPING,
    STOPPED,
    ERROR
};

/**
 * @brief Convert module state to string
 */
std::string moduleStateToString(ModuleState state);

/**
 * @brief Health status structure
 */
struct HealthStatus {
    bool healthy;
    std::string status;
    std::string message;
    int responseTimeMs;
    int consecutiveFailures;
};

/**
 * @brief Module metrics structure
 */
struct ModuleMetrics {
    int64_t uptimeSeconds;
    uint64_t requests;
    uint64_t errors;
    double cpuUsage;
    double memoryUsage;
    std::map<std::string, double> customMetrics;
};

/**
 * @brief Module information structure
 */
struct ModuleInfo {
    std::string name;
    std::string version;
    std::string description;
    std::string author;
    std::string license;
    ModuleState state;
    nlohmann::json metadata;
};

/**
 * @brief Module interface that all modules must implement
 */
class IModule {
public:
    virtual ~IModule() = default;
    
    /**
     * @brief Initialize the module
     * @param config Module configuration
     * @return true if successful
     */
    virtual bool initialize(const nlohmann::json& config) = 0;
    
    /**
     * @brief Shutdown the module
     * @return true if successful
     */
    virtual bool shutdown() = 0;
    
    /**
     * @brief Get module state
     * @return Current state
     */
    virtual ModuleState getState() const = 0;
    
    /**
     * @brief Start the module
     * @return true if successful
     */
    virtual bool start() = 0;
    
    /**
     * @brief Stop the module
     * @return true if successful
     */
    virtual bool stop() = 0;
    
    /**
     * @brief Pause the module
     * @return true if successful
     */
    virtual bool pause() = 0;
    
    /**
     * @brief Resume the module
     * @return true if successful
     */
    virtual bool resume() = 0;
    
    /**
     * @brief Restart the module
     * @return true if successful
     */
    virtual bool restart() = 0;
    
    /**
     * @brief Reload module configuration
     * @return true if successful
     */
    virtual bool reload() = 0;
    
    /**
     * @brief Perform health check
     * @return Health status
     */
    virtual HealthStatus healthCheck() = 0;
    
    /**
     * @brief Get module metrics
     * @return Module metrics
     */
    virtual ModuleMetrics getMetrics() = 0;
    
    /**
     * @brief Configure the module
     * @param config Configuration
     * @return true if successful
     */
    virtual bool configure(const nlohmann::json& config) = 0;
    
    /**
     * @brief Get current configuration
     * @return Configuration
     */
    virtual nlohmann::json getConfig() const = 0;
    
    /**
     * @brief Get configuration schema
     * @return JSON schema
     */
    virtual nlohmann::json getSchema() const = 0;
    
    /**
     * @brief Create backup
     * @param path Backup path
     * @return true if successful
     */
    virtual bool backup(const std::string& path) = 0;
    
    /**
     * @brief Restore from backup
     * @param path Backup path
     * @return true if successful
     */
    virtual bool restore(const std::string& path) = 0;
    
    /**
     * @brief Get module information
     * @return Module info
     */
    virtual ModuleInfo getInfo() const = 0;
    
    /**
     * @brief Get module name
     * @return Module name
     */
    virtual std::string getName() const = 0;
    
    /**
     * @brief Get module version
     * @return Module version
     */
    virtual std::string getVersion() const = 0;
};

/**
 * @brief Module factory function type
 */
using ModuleFactory = IModule*(*)();

} // namespace stratos::module

// C interface for dynamic loading
extern "C" {
    stratos::module::IModule* create_module();
    void destroy_module(stratos::module::IModule* module);
}

#endif // STRATOS_MODULE_MODULEINTERFACE_HPP
