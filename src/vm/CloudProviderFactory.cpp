#include "CloudProviderFactory.hpp"
#include "providers/AWSProvider.hpp"
#include "providers/GCPProvider.hpp"
#include "providers/AliyunProvider.hpp"
#include "../core/Logger.hpp"
#include "../core/Configuration.hpp"

namespace stratos::vm {

std::unique_ptr<CloudProvider> CloudProviderFactory::createProvider(const std::string& name) {
    if (name == "aws") {
        return std::make_unique<AWSProvider>();
    } else if (name == "gcp") {
        return std::make_unique<GCPProvider>();
    } else if (name == "aliyun") {
        return std::make_unique<AliyunProvider>();
    }
    
    LOG_ERROR("CloudProviderFactory", "Unknown provider: " + name);
    return nullptr;
}

std::vector<std::string> CloudProviderFactory::getAvailableProviders() {
    return {"aws", "gcp", "aliyun"};
}

void CloudProviderFactory::initializeProviders() {
    LOG_INFO("CloudProviderFactory", "Initializing cloud providers...");
    
    auto& config = core::Configuration::getInstance();
    
    // Initialize AWS
    if (config.getBool("cloud", "aws.enabled", false)) {
        auto awsProvider = std::make_unique<AWSProvider>();
        std::map<std::string, std::string> awsConfig = {
            {"access_key_id", config.getString("cloud", "aws.access_key_id", "")},
            {"secret_access_key", config.getString("cloud", "aws.secret_access_key", "")},
            {"region", config.getString("cloud", "aws.region", "us-east-1")}
        };
        
        if (awsProvider->initialize(awsConfig)) {
            CloudProvider::registerProvider("aws", std::move(awsProvider));
            LOG_INFO("CloudProviderFactory", "AWS Provider initialized");
        }
    }
    
    // Initialize GCP
    if (config.getBool("cloud", "gcp.enabled", false)) {
        auto gcpProvider = std::make_unique<GCPProvider>();
        std::map<std::string, std::string> gcpConfig = {
            {"project_id", config.getString("cloud", "gcp.project_id", "")},
            {"credentials_file", config.getString("cloud", "gcp.credentials_file", "")},
            {"region", config.getString("cloud", "gcp.region", "us-central1")}
        };
        
        if (gcpProvider->initialize(gcpConfig)) {
            CloudProvider::registerProvider("gcp", std::move(gcpProvider));
            LOG_INFO("CloudProviderFactory", "GCP Provider initialized");
        }
    }
    
    // Initialize Aliyun
    if (config.getBool("cloud", "aliyun.enabled", false)) {
        auto aliyunProvider = std::make_unique<AliyunProvider>();
        std::map<std::string, std::string> aliyunConfig = {
            {"access_key_id", config.getString("cloud", "aliyun.access_key_id", "")},
            {"access_key_secret", config.getString("cloud", "aliyun.access_key_secret", "")},
            {"region", config.getString("cloud", "aliyun.region", "cn-hangzhou")}
        };
        
        if (aliyunProvider->initialize(aliyunConfig)) {
            CloudProvider::registerProvider("aliyun", std::move(aliyunProvider));
            LOG_INFO("CloudProviderFactory", "Aliyun Provider initialized");
        }
    }
    
    LOG_INFO("CloudProviderFactory", "Cloud provider initialization complete");
}

} // namespace stratos::vm
