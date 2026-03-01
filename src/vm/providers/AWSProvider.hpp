#ifndef STRATOS_VM_PROVIDERS_AWSPROVIDER_HPP
#define STRATOS_VM_PROVIDERS_AWSPROVIDER_HPP

#include "../CloudProvider.hpp"
#include "../VMManager.hpp"

namespace stratos::vm {

/**
 * @brief AWS EC2 Provider implementation
 */
class AWSProvider : public CloudProvider {
public:
    AWSProvider();
    ~AWSProvider() override;
    
    // Provider info
    std::string getName() const override;
    std::string getDisplayName() const override;
    
    // Lifecycle
    bool initialize(const std::map<std::string, std::string>& config) override;
    void shutdown() override;
    bool testConnection() override;
    
    // Instance operations
    std::string createInstance(const VMConfig& config) override;
    bool startInstance(const std::string& vmId) override;
    bool stopInstance(const std::string& vmId, bool force = false) override;
    bool rebootInstance(const std::string& vmId, bool force = false) override;
    bool terminateInstance(const std::string& vmId) override;
    bool suspendInstance(const std::string& vmId) override;
    bool resumeInstance(const std::string& vmId) override;
    std::optional<VMInfo> getInstanceInfo(const std::string& vmId) override;
    std::string getConsoleUrl(const std::string& vmId) override;
    
    // Snapshot operations
    std::string createSnapshot(const std::string& vmId, const std::string& name) override;
    bool restoreFromSnapshot(const std::string& snapshotId, const std::string& targetVmId) override;
    bool deleteSnapshot(const std::string& snapshotId) override;
    bool exportSnapshot(const std::string& snapshotId, CloudProvider* targetProvider,
                       const std::string& targetRegion) override;
    
    // Backup operations
    std::string createBackup(const std::string& vmId, const std::string& backupId) override;
    bool restoreFromBackup(const std::string& backupId, const std::string& targetVmId) override;
    bool deleteBackup(const std::string& backupId) override;
    std::string createInstanceFromSnapshot(const std::string& snapshotId,
                                          const VMConfig& config) override;
    
    // Resource discovery
    std::vector<Region> listRegions() override;
    std::vector<InstanceType> listInstanceTypes(const std::string& region) override;
    std::vector<Image> listImages(const std::string& region,
                                 const std::string& osType = "") override;
    
    // Networking
    std::string allocateElasticIp(const std::string& region) override;
    bool releaseElasticIp(const std::string& ip) override;
    bool associateElasticIp(const std::string& ip, const std::string& vmId) override;
    bool disassociateElasticIp(const std::string& ip) override;
    
private:
    std::string accessKeyId;
    std::string secretAccessKey;
    std::string region;
    bool initialized = false;
    
    /**
     * @brief Convert AWS instance state to VMState
     */
    VMState convertState(const std::string& awsState) const;
    
    /**
     * @brief Make AWS API call (stub for real implementation)
     */
    std::string makeApiCall(const std::string& action,
                           const std::map<std::string, std::string>& params) const;
};

} // namespace stratos::vm

#endif // STRATOS_VM_PROVIDERS_AWSPROVIDER_HPP
