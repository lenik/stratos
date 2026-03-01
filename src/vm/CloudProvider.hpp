#ifndef STRATOS_VM_CLOUDPROVIDER_HPP
#define STRATOS_VM_CLOUDPROVIDER_HPP

#include "../utils/Utils.hpp"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace stratos::vm {

// Forward declarations
struct VMConfig;
struct VMInfo;

/**
 * @brief Instance type information
 */
struct InstanceType {
    std::string name;
    int vcpus;
    int memoryGB;
    int storageGB;
    double pricePerHour;
    std::string category; // general, compute, memory, storage
};

/**
 * @brief Region information
 */
struct Region {
    std::string id;
    std::string name;
    std::vector<std::string> zones;
    bool available;
};

/**
 * @brief Image information
 */
struct Image {
    std::string id;
    std::string name;
    std::string description;
    std::string osType;      // linux, windows
    std::string osDistribution; // ubuntu, centos, debian, etc.
    std::string osVersion;
    int sizeGB;
    bool publicImage;
    std::string createdAt;
};

/**
 * @brief Cloud Provider interface for Stratos
 * 
 * Abstract base class for cloud provider implementations
 */
class CloudProvider {
public:
    virtual ~CloudProvider();
    
    /**
     * @brief Get provider name
     * @return Provider name (aws, gcp, aliyun)
     */
    virtual std::string getName() const = 0;
    
    /**
     * @brief Get provider display name
     * @return Display name
     */
    virtual std::string getDisplayName() const = 0;
    
    // Provider Lifecycle
    
    /**
     * @brief Initialize provider with credentials
     * @param config Provider configuration
     * @return true if successful
     */
    virtual bool initialize(const std::map<std::string, std::string>& config) = 0;
    
    /**
     * @brief Shutdown provider
     */
    virtual void shutdown() = 0;
    
    /**
     * @brief Test provider connection
     * @return true if connection successful
     */
    virtual bool testConnection() = 0;
    
    // Instance Operations
    
    /**
     * @brief Create a new VM instance
     * @param config VM configuration
     * @return Provider instance ID if successful
     */
    virtual std::string createInstance(const VMConfig& config) = 0;
    
    /**
     * @brief Start an instance
     * @param vmId VM ID
     * @return true if successful
     */
    virtual bool startInstance(const std::string& vmId) = 0;
    
    /**
     * @brief Stop an instance
     * @param vmId VM ID
     * @param force Force stop
     * @return true if successful
     */
    virtual bool stopInstance(const std::string& vmId, bool force = false) = 0;
    
    /**
     * @brief Reboot an instance
     * @param vmId VM ID
     * @param force Force reboot
     * @return true if successful
     */
    virtual bool rebootInstance(const std::string& vmId, bool force = false) = 0;
    
    /**
     * @brief Terminate an instance
     * @param vmId VM ID
     * @return true if successful
     */
    virtual bool terminateInstance(const std::string& vmId) = 0;
    
    /**
     * @brief Suspend an instance
     * @param vmId VM ID
     * @return true if successful
     */
    virtual bool suspendInstance(const std::string& vmId) = 0;
    
    /**
     * @brief Resume an instance
     * @param vmId VM ID
     * @return true if successful
     */
    virtual bool resumeInstance(const std::string& vmId) = 0;
    
    /**
     * @brief Get instance information
     * @param vmId VM ID
     * @return Instance info if exists
     */
    virtual std::optional<VMInfo> getInstanceInfo(const std::string& vmId) = 0;
    
    /**
     * @brief Get console URL for instance
     * @param vmId VM ID
     * @return Console URL
     */
    virtual std::string getConsoleUrl(const std::string& vmId) = 0;
    
    // Snapshot Operations
    
    /**
     * @brief Create snapshot of instance
     * @param vmId VM ID
     * @param name Snapshot name
     * @return Snapshot ID if successful
     */
    virtual std::string createSnapshot(const std::string& vmId, 
                                       const std::string& name) = 0;
    
    /**
     * @brief Restore instance from snapshot
     * @param snapshotId Snapshot ID
     * @param targetVmId Target VM ID
     * @return true if successful
     */
    virtual bool restoreFromSnapshot(const std::string& snapshotId,
                                    const std::string& targetVmId) = 0;
    
    /**
     * @brief Delete snapshot
     * @param snapshotId Snapshot ID
     * @return true if successful
     */
    virtual bool deleteSnapshot(const std::string& snapshotId) = 0;
    
    /**
     * @brief Export snapshot to another provider
     * @param snapshotId Snapshot ID
     * @param targetProvider Target provider
     * @param targetRegion Target region
     * @return true if successful
     */
    virtual bool exportSnapshot(const std::string& snapshotId,
                               CloudProvider* targetProvider,
                               const std::string& targetRegion) = 0;
    
    // Backup Operations
    
    /**
     * @brief Create backup of instance
     * @param vmId VM ID
     * @param backupId Backup ID
     * @return Provider backup ID if successful
     */
    virtual std::string createBackup(const std::string& vmId,
                                    const std::string& backupId) = 0;
    
    /**
     * @brief Restore instance from backup
     * @param backupId Backup ID
     * @param targetVmId Target VM ID
     * @return true if successful
     */
    virtual bool restoreFromBackup(const std::string& backupId,
                                  const std::string& targetVmId) = 0;
    
    /**
     * @brief Delete backup
     * @param backupId Backup ID
     * @return true if successful
     */
    virtual bool deleteBackup(const std::string& backupId) = 0;
    
    /**
     * @brief Create instance from snapshot
     * @param snapshotId Snapshot ID
     * @param config VM configuration
     * @return New VM ID if successful
     */
    virtual std::string createInstanceFromSnapshot(const std::string& snapshotId,
                                                   const VMConfig& config) = 0;
    
    // Resource Discovery
    
    /**
     * @brief List available regions
     * @return Vector of regions
     */
    virtual std::vector<Region> listRegions() = 0;
    
    /**
     * @brief List available instance types
     * @param region Region
     * @return Vector of instance types
     */
    virtual std::vector<InstanceType> listInstanceTypes(const std::string& region) = 0;
    
    /**
     * @brief List available images
     * @param region Region
     * @param osType OS type filter (optional)
     * @return Vector of images
     */
    virtual std::vector<Image> listImages(const std::string& region,
                                         const std::string& osType = "") = 0;
    
    // Networking
    
    /**
     * @brief Allocate elastic IP
     * @param region Region
     * @return Elastic IP address
     */
    virtual std::string allocateElasticIp(const std::string& region) = 0;
    
    /**
     * @brief Release elastic IP
     * @param ip IP address
     * @return true if successful
     */
    virtual bool releaseElasticIp(const std::string& ip) = 0;
    
    /**
     * @brief Associate elastic IP with instance
     * @param ip IP address
     * @param vmId VM ID
     * @return true if successful
     */
    virtual bool associateElasticIp(const std::string& ip,
                                   const std::string& vmId) = 0;
    
    /**
     * @brief Disassociate elastic IP from instance
     * @param ip IP address
     * @return true if successful
     */
    virtual bool disassociateElasticIp(const std::string& ip) = 0;
    
    // Static factory method
    
    /**
     * @brief Get provider by name
     * @param name Provider name (aws, gcp, aliyun)
     * @return Provider instance or nullptr
     */
    static CloudProvider* getProvider(const std::string& name);
    
    /**
     * @brief Register a provider
     * @param name Provider name
     * @param provider Provider instance
     */
    static void registerProvider(const std::string& name,
                                std::unique_ptr<CloudProvider> provider);
    
protected:
    CloudProvider() = default;
    
private:
    static std::map<std::string, std::unique_ptr<CloudProvider>>& getProviders();
};

} // namespace stratos::vm

#endif // STRATOS_VM_CLOUDPROVIDER_HPP
