#ifndef STRATOS_CORE_SERVICEMANAGER_HPP
#define STRATOS_CORE_SERVICEMANAGER_HPP

#include <string>

namespace stratos::core {

enum class ServiceState {
    STOPPED,
    STARTING,
    RUNNING,
    STOPPING
};

class ServiceManager {
public:
    static ServiceManager& getInstance();
    
    bool initialize();
    void shutdown();
    
    bool startService(const std::string& name);
    bool stopService(const std::string& name);
    bool restartService(const std::string& name);
    ServiceState getServiceState(const std::string& name);
    
private:
    ServiceManager() = default;
    ~ServiceManager() = default;
    
    ServiceManager(const ServiceManager&) = delete;
    ServiceManager& operator=(const ServiceManager&) = delete;
};

} // namespace stratos::core

#endif // STRATOS_CORE_SERVICEMANAGER_HPP
