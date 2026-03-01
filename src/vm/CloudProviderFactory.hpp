#ifndef STRATOS_VM_CLOUDPROVIDERFACTORY_HPP
#define STRATOS_VM_CLOUDPROVIDERFACTORY_HPP

#include "CloudProvider.hpp"
#include <memory>

namespace stratos::vm {

/**
 * @brief Factory for creating cloud provider instances
 */
class CloudProviderFactory {
public:
    /**
     * @brief Create a cloud provider instance
     * @param name Provider name (aws, gcp, aliyun)
     * @return Provider instance or nullptr
     */
    static std::unique_ptr<CloudProvider> createProvider(const std::string& name);
    
    /**
     * @brief Get list of available provider names
     * @return Vector of provider names
     */
    static std::vector<std::string> getAvailableProviders();
    
    /**
     * @brief Initialize all registered providers
     */
    static void initializeProviders();
    
private:
    CloudProviderFactory() = default;
};

} // namespace stratos::vm

#endif // STRATOS_VM_CLOUDPROVIDERFACTORY_HPP
