#include "CloudProvider.hpp"
#include "../core/Logger.hpp"

#include <mutex>

namespace stratos::vm {

// Static provider registry
static std::map<std::string, std::unique_ptr<CloudProvider>> providerRegistry;
static std::mutex providerMutex;

CloudProvider::~CloudProvider() {}

std::map<std::string, std::unique_ptr<CloudProvider>>& CloudProvider::getProviders() {
    return providerRegistry;
}

CloudProvider* CloudProvider::getProvider(const std::string& name) {
    std::lock_guard<std::mutex> lock(providerMutex);
    
    auto it = providerRegistry.find(name);
    if (it != providerRegistry.end()) {
        return it->second.get();
    }
    
    LOG_WARNING("CloudProvider", "Provider not found: " + name);
    return nullptr;
}

void CloudProvider::registerProvider(const std::string& name,
                                    std::unique_ptr<CloudProvider> provider) {
    std::lock_guard<std::mutex> lock(providerMutex);
    providerRegistry[name] = std::move(provider);
    LOG_INFO("CloudProvider", "Provider registered: " + name);
}

} // namespace stratos::vm
