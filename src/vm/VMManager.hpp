#ifndef STRATOS_VM_VMMANAGER_HPP
#define STRATOS_VM_VMMANAGER_HPP

#include "../core/Database.hpp"
#include "../core/EventManager.hpp"
#include "../utils/Utils.hpp"

#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace stratos::vm {

// Forward declaration
class CloudProvider;

/**
 * @brief VM states
 */
enum class VMState {
    PENDING = 0,
    PROVISIONING = 1,
    RUNNING = 2,
    STOPPED = 3,
    REBOOTING = 4,
    SUSPENDED = 5,
    MIGRATING = 6,
    DELETING = 7,
    ERROR = 8
};

/**
 * @brief Convert VM state to string
 * @param state VM state
 * @return String representation
 */
std::string vmStateToString(VMState state);

/**
 * @brief Parse VM state from string
 * @param str String representation
 * @return VM state
 */
VMState stringToVMState(const std::string& str);

/**
 * @brief VM configuration
 */
struct VMConfig {
    std::string id;
    std::string name;
    std::string description;
    std::string provider;      // aws, gcp, aliyun
    std::string region;
    std::string zone;
    std::string instanceType;
    std::string imageId;
    std::string sshKeyId;
    int cpuCount;
    int memoryGB;
    int diskGB;
    std::string diskType;      // ssd, hdd
    std::string networkId;
    std::string securityGroupId;
    std::map<std::string, std::string> tags;
    std::string userData;      // Cloud-init script
    bool autoBackup;
    int backupRetentionDays;
    bool monitoring;
    std::string createdAt;
    std::string updatedAt;
};

/**
 * @brief VM runtime information
 */
struct VMInfo {
    std::string id;
    std::string providerId;    // Provider's VM ID
    VMState state;
    std::string publicIp;
    std::string privateIp;
    std::vector<std::string> elasticIps;
    int cpuUsage;              // Percentage
    int memoryUsage;           // Percentage
    int diskUsage;             // Percentage
    std::string launchedAt;
    std::string lastChecked;
    std::string errorMessage;
};

/**
 * @brief VM snapshot information
 */
struct VMSnapshot {
    std::string id;
    std::string vmId;
    std::string name;
    std::string description;
    std::string snapshotId;    // Provider's snapshot ID
    std::string state;         // pending, completed, error
    int sizeGB;
    std::string createdAt;
    std::string expiresAt;
};

/**
 * @brief VM backup information
 */
struct VMBackup {
    std::string id;
    std::string vmId;
    std::string snapshotId;
    std::string type;          // manual, automatic
    std::string state;         // pending, running, completed, failed
    int sizeGB;
    std::string storageLocation;
    std::string startedAt;
    std::string completedAt;
    std::string errorMessage;
};

/**
 * @brief VM Manager for Stratos
 * 
 * Handles VM lifecycle management across multiple cloud providers
 */
class VMManager {
public:
    /**
     * @brief Get the singleton instance
     * @return VMManager instance
     */
    static VMManager& getInstance();
    
    /**
     * @brief Initialize VM manager
     * @return true if successful
     */
    bool initialize();
    
    /**
     * @brief Shutdown VM manager
     */
    void shutdown();
    
    // VM Lifecycle Management
    
    /**
     * @brief Create a new VM
     * @param config VM configuration
     * @return VM ID if successful, empty string otherwise
     */
    std::string createVM(const VMConfig& config);
    
    /**
     * @brief Start a VM
     * @param vmId VM ID
     * @return true if successful
     */
    bool startVM(const std::string& vmId);
    
    /**
     * @brief Stop a VM
     * @param vmId VM ID
     * @param force Force stop if true
     * @return true if successful
     */
    bool stopVM(const std::string& vmId, bool force = false);
    
    /**
     * @brief Reboot a VM
     * @param vmId VM ID
     * @param force Force reboot if true
     * @return true if successful
     */
    bool rebootVM(const std::string& vmId, bool force = false);
    
    /**
     * @brief Delete a VM
     * @param vmId VM ID
     * @param force Force delete if true
     * @return true if successful
     */
    bool deleteVM(const std::string& vmId, bool force = false);
    
    /**
     * @brief Suspend a VM
     * @param vmId VM ID
     * @return true if successful
     */
    bool suspendVM(const std::string& vmId);
    
    /**
     * @brief Resume a VM
     * @param vmId VM ID
     * @return true if successful
     */
    bool resumeVM(const std::string& vmId);
    
    // VM Information
    
    /**
     * @brief Get VM configuration
     * @param vmId VM ID
     * @return VM configuration if exists
     */
    std::optional<VMConfig> getVMConfig(const std::string& vmId) const;
    
    /**
     * @brief Get VM runtime info
     * @param vmId VM ID
     * @return VM info if exists
     */
    std::optional<VMInfo> getVMInfo(const std::string& vmId) const;
    
    /**
     * @brief List all VMs
     * @return Vector of VM configs
     */
    std::vector<VMConfig> listVMs() const;
    
    /**
     * @brief List VMs by provider
     * @param provider Provider name
     * @return Vector of VM configs
     */
    std::vector<VMConfig> listVMsByProvider(const std::string& provider) const;
    
    /**
     * @brief List VMs by state
     * @param state VM state
     * @return Vector of VM configs
     */
    std::vector<VMConfig> listVMsByState(VMState state) const;
    
    /**
     * @brief Update VM configuration
     * @param vmId VM ID
     * @param config New configuration
     * @return true if successful
     */
    bool updateVMConfig(const std::string& vmId, const VMConfig& config);
    
    /**
     * @brief Get VM console URL
     * @param vmId VM ID
     * @return Console URL if available
     */
    std::string getVMConsoleUrl(const std::string& vmId);
    
    // VM Snapshots
    
    /**
     * @brief Create VM snapshot
     * @param vmId VM ID
     * @param name Snapshot name
     * @param description Snapshot description
     * @return Snapshot ID if successful
     */
    std::string createSnapshot(const std::string& vmId, 
                               const std::string& name,
                               const std::string& description = "");
    
    /**
     * @brief Restore VM from snapshot
     * @param snapshotId Snapshot ID
     * @param targetVmId Target VM ID (empty for new VM)
     * @return true if successful
     */
    bool restoreSnapshot(const std::string& snapshotId, 
                        const std::string& targetVmId = "");
    
    /**
     * @brief List snapshots for a VM
     * @param vmId VM ID
     * @return Vector of snapshots
     */
    std::vector<VMSnapshot> listSnapshots(const std::string& vmId) const;
    
    /**
     * @brief Delete snapshot
     * @param snapshotId Snapshot ID
     * @return true if successful
     */
    bool deleteSnapshot(const std::string& snapshotId);
    
    // VM Backups
    
    /**
     * @brief Create VM backup
     * @param vmId VM ID
     * @param type Backup type (manual, automatic)
     * @return Backup ID if successful
     */
    std::string createBackup(const std::string& vmId, 
                            const std::string& type = "manual");
    
    /**
     * @brief Restore VM from backup
     * @param backupId Backup ID
     * @param targetVmId Target VM ID (empty for new VM)
     * @return true if successful
     */
    bool restoreBackup(const std::string& backupId,
                      const std::string& targetVmId = "");
    
    /**
     * @brief List backups for a VM
     * @param vmId VM ID
     * @return Vector of backups
     */
    std::vector<VMBackup> listBackups(const std::string& vmId) const;
    
    /**
     * @brief Delete backup
     * @param backupId Backup ID
     * @return true if successful
     */
    bool deleteBackup(const std::string& backupId);
    
    /**
     * @brief Schedule automatic backups
     * @param vmId VM ID
     * @param cronExpr Cron expression for schedule
     * @param retentionDays Number of days to retain backups
     * @return true if successful
     */
    bool scheduleBackup(const std::string& vmId,
                       const std::string& cronExpr,
                       int retentionDays = 7);
    
    /**
     * @brief Cancel scheduled backups
     * @param vmId VM ID
     * @return true if successful
     */
    bool cancelBackupSchedule(const std::string& vmId);
    
    // VM Migration
    
    /**
     * @brief Migrate VM to different provider/region
     * @param vmId VM ID
     * @param targetProvider Target provider
     * @param targetRegion Target region
     * @param live Perform live migration if true
     * @return true if successful
     */
    bool migrateVM(const std::string& vmId,
                  const std::string& targetProvider,
                  const std::string& targetRegion,
                  bool live = false);
    
    // Monitoring
    
    /**
     * @brief Refresh VM state from provider
     * @param vmId VM ID
     * @return true if successful
     */
    bool refreshVMState(const std::string& vmId);
    
    /**
     * @brief Refresh all VM states
     */
    void refreshAllVMStates();
    
    /**
     * @brief Get VM metrics
     * @param vmId VM ID
     * @return Map of metric name to value
     */
    std::map<std::string, double> getVMMetrics(const std::string& vmId);
    
    /**
     * @brief Check VM health
     * @param vmId VM ID
     * @return true if VM is healthy
     */
    bool checkVMHealth(const std::string& vmId);
    
private:
    VMManager() = default;
    ~VMManager();
    
    // Non-copyable
    VMManager(const VMManager&) = delete;
    VMManager& operator=(const VMManager&) = delete;
    
    mutable std::mutex mutex;
    
    std::map<std::string, VMConfig> vmConfigs;
    std::map<std::string, VMInfo> vmInfos;
    std::map<std::string, std::vector<VMSnapshot>> vmSnapshots;
    std::map<std::string, std::vector<VMBackup>> vmBackups;
    
    std::map<std::string, std::string> backupSchedules; // vmId -> cron expression
    std::map<std::string, int> backupRetention;         // vmId -> retention days
    
    std::unique_ptr<std::thread> monitoringThread;
    std::atomic<bool> running;
    
    /**
     * @brief Monitoring thread function
     */
    void monitoringLoop();
    
    /**
     * @brief Get provider for VM
     * @param vmId VM ID
     * @return Cloud provider instance
     */
    CloudProvider* getProviderForVM(const std::string& vmId);
    
    /**
     * @brief Save VM to database
     * @param config VM configuration
     * @return true if successful
     */
    bool saveVMToDatabase(const VMConfig& config);
    
    /**
     * @brief Load VMs from database
     * @return true if successful
     */
    bool loadVMsFromDatabase();
    
    /**
     * @brief Update VM state in database
     * @param vmId VM ID
     * @param state New state
     * @return true if successful
     */
    bool updateVMState(const std::string& vmId, VMState state);
    
    /**
     * @brief Save snapshot to database
     * @param snapshot Snapshot information
     * @return true if successful
     */
    bool saveSnapshotToDatabase(const VMSnapshot& snapshot);
    
    /**
     * @brief Save backup to database
     * @param backup Backup information
     * @return true if successful
     */
    bool saveBackupToDatabase(const VMBackup& backup);
    
    /**
     * @brief Generate unique VM ID
     * @return Unique VM ID
     */
    static std::string generateVMId();
    
    /**
     * @brief Validate VM configuration
     * @param config VM configuration
     * @return true if valid
     */
    bool validateVMConfig(const VMConfig& config) const;
};

} // namespace stratos::vm

#endif // STRATOS_VM_VMMANAGER_HPP
