#include "VMManager.hpp"
#include "CloudProvider.hpp"
#include "../core/Logger.hpp"
#include "../core/Configuration.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <random>
#include <sstream>
#include <thread>

using namespace std::chrono_literals;

namespace stratos::vm {

// ============================================================================
// VM State Utilities
// ============================================================================

std::string vmStateToString(VMState state) {
    switch (state) {
        case VMState::PENDING: return "pending";
        case VMState::PROVISIONING: return "provisioning";
        case VMState::RUNNING: return "running";
        case VMState::STOPPED: return "stopped";
        case VMState::REBOOTING: return "rebooting";
        case VMState::SUSPENDED: return "suspended";
        case VMState::MIGRATING: return "migrating";
        case VMState::DELETING: return "deleting";
        case VMState::ERROR: return "error";
        default: return "unknown";
    }
}

VMState stringToVMState(const std::string& str) {
    if (str == "pending") return VMState::PENDING;
    if (str == "provisioning") return VMState::PROVISIONING;
    if (str == "running") return VMState::RUNNING;
    if (str == "stopped") return VMState::STOPPED;
    if (str == "rebooting") return VMState::REBOOTING;
    if (str == "suspended") return VMState::SUSPENDED;
    if (str == "migrating") return VMState::MIGRATING;
    if (str == "deleting") return VMState::DELETING;
    if (str == "error") return VMState::ERROR;
    return VMState::PENDING;
}

// ============================================================================
// VMManager Implementation
// ============================================================================

VMManager& VMManager::getInstance() {
    static VMManager instance;
    return instance;
}

VMManager::~VMManager() {
    shutdown();
}

bool VMManager::initialize() {
    std::lock_guard<std::mutex> lock(mutex);
    
    try {
        LOG_INFO("VMManager", "Initializing VM Manager...");
        
        running = true;
        
        // Load VMs from database
        if (!loadVMsFromDatabase()) {
            LOG_WARNING("VMManager", "No VMs loaded from database or database not available");
        }
        
        // Start monitoring thread
        monitoringThread = std::make_unique<std::thread>(&VMManager::monitoringLoop, this);
        
        LOG_INFO("VMManager", "VM Manager initialized successfully");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Initialization failed: ") + e.what());
        return false;
    }
}

void VMManager::shutdown() {
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (!running) return;
        running = false;
    }
    
    LOG_INFO("VMManager", "Shutting down VM Manager...");
    
    if (monitoringThread && monitoringThread->joinable()) {
        monitoringThread->join();
    }
    
    LOG_INFO("VMManager", "VM Manager shutdown complete");
}

std::string VMManager::generateVMId() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    
    const char* hex = "0123456789abcdef";
    std::stringstream ss;
    ss << "vm-";
    for (int i = 0; i < 8; ++i) {
        ss << hex[dis(gen)];
    }
    return ss.str();
}

bool VMManager::validateVMConfig(const VMConfig& config) const {
    if (config.name.empty()) {
        LOG_ERROR("VMManager", "VM name cannot be empty");
        return false;
    }
    
    if (config.cpuCount < 1 || config.cpuCount > 128) {
        LOG_ERROR("VMManager", "Invalid CPU count: " + std::to_string(config.cpuCount));
        return false;
    }
    
    if (config.memoryGB < 1 || config.memoryGB > 1024) {
        LOG_ERROR("VMManager", "Invalid memory size: " + std::to_string(config.memoryGB));
        return false;
    }
    
    if (config.diskGB < 10 || config.diskGB > 10000) {
        LOG_ERROR("VMManager", "Invalid disk size: " + std::to_string(config.diskGB));
        return false;
    }
    
    if (config.provider.empty()) {
        LOG_ERROR("VMManager", "Provider cannot be empty");
        return false;
    }
    
    return true;
}

std::string VMManager::createVM(const VMConfig& config) {
    std::lock_guard<std::mutex> lock(mutex);
    
    if (!validateVMConfig(config)) {
        return "";
    }
    
    try {
        VMConfig newConfig = config;
        newConfig.id = generateVMId();
        
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::gmtime(&time), "%Y-%m-%dT%H:%M:%SZ");
        newConfig.createdAt = ss.str();
        newConfig.updatedAt = ss.str();
        
        // Get provider and create VM
        auto* provider = CloudProvider::getProvider(config.provider);
        if (!provider) {
            LOG_ERROR("VMManager", "Provider not found: " + config.provider);
            return "";
        }
        
        LOG_INFO("VMManager", "Creating VM " + newConfig.id + " on " + config.provider);
        
        // Create VM through provider
        std::string providerVmId = provider->createInstance(newConfig);
        if (providerVmId.empty()) {
            LOG_ERROR("VMManager", "Failed to create VM on provider");
            return "";
        }
        
        // Store configuration
        vmConfigs[newConfig.id] = newConfig;
        
        // Initialize VM info
        VMInfo info;
        info.id = newConfig.id;
        info.providerId = providerVmId;
        info.state = VMState::PROVISIONING;
        info.cpuUsage = 0;
        info.memoryUsage = 0;
        info.diskUsage = 0;
        vmInfos[newConfig.id] = info;
        
        // Save to database
        saveVMToDatabase(newConfig);
        
        // Emit event
        core::EventManager::getInstance().dispatch("vm.created", {
            {"vmId", newConfig.id},
            {"provider", config.provider},
            {"name", config.name}
        });
        
        LOG_INFO("VMManager", "VM " + newConfig.id + " created successfully");
        return newConfig.id;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to create VM: ") + e.what());
        return "";
    }
}

bool VMManager::startVM(const std::string& vmId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return false;
    }
    
    auto infoIt = vmInfos.find(vmId);
    if (infoIt == vmInfos.end()) {
        LOG_ERROR("VMManager", "VM info not found: " + vmId);
        return false;
    }
    
    if (infoIt->second.state == VMState::RUNNING) {
        LOG_WARNING("VMManager", "VM " + vmId + " is already running");
        return true;
    }
    
    try {
        auto* provider = getProviderForVM(vmId);
        if (!provider) {
            LOG_ERROR("VMManager", "Provider not found for VM: " + vmId);
            return false;
        }
        
        LOG_INFO("VMManager", "Starting VM " + vmId);
        
        if (!provider->startInstance(vmId)) {
            LOG_ERROR("VMManager", "Failed to start VM " + vmId);
            return false;
        }
        
        updateVMState(vmId, VMState::RUNNING);
        
        core::EventManager::getInstance().dispatch("vm.started", {{"vmId", vmId}});
        
        LOG_INFO("VMManager", "VM " + vmId + " started successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to start VM: ") + e.what());
        return false;
    }
}

bool VMManager::stopVM(const std::string& vmId, bool force) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return false;
    }
    
    auto infoIt = vmInfos.find(vmId);
    if (infoIt == vmInfos.end()) {
        LOG_ERROR("VMManager", "VM info not found: " + vmId);
        return false;
    }
    
    if (infoIt->second.state == VMState::STOPPED) {
        LOG_WARNING("VMManager", "VM " + vmId + " is already stopped");
        return true;
    }
    
    try {
        auto* provider = getProviderForVM(vmId);
        if (!provider) {
            return false;
        }
        
        LOG_INFO("VMManager", "Stopping VM " + vmId + (force ? " (force)" : ""));
        
        if (!provider->stopInstance(vmId, force)) {
            LOG_ERROR("VMManager", "Failed to stop VM " + vmId);
            return false;
        }
        
        updateVMState(vmId, VMState::STOPPED);
        
        core::EventManager::getInstance().dispatch("vm.stopped", {{"vmId", vmId}});
        
        LOG_INFO("VMManager", "VM " + vmId + " stopped successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to stop VM: ") + e.what());
        return false;
    }
}

bool VMManager::rebootVM(const std::string& vmId, bool force) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return false;
    }
    
    try {
        auto* provider = getProviderForVM(vmId);
        if (!provider) {
            return false;
        }
        
        LOG_INFO("VMManager", "Rebooting VM " + vmId + (force ? " (force)" : ""));
        
        updateVMState(vmId, VMState::REBOOTING);
        
        if (!provider->rebootInstance(vmId, force)) {
            LOG_ERROR("VMManager", "Failed to reboot VM " + vmId);
            updateVMState(vmId, VMState::ERROR);
            return false;
        }
        
        updateVMState(vmId, VMState::RUNNING);
        
        core::EventManager::getInstance().dispatch("vm.rebooted", {{"vmId", vmId}});
        
        LOG_INFO("VMManager", "VM " + vmId + " rebooted successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to reboot VM: ") + e.what());
        return false;
    }
}

bool VMManager::deleteVM(const std::string& vmId, bool force) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return false;
    }
    
    try {
        auto* provider = getProviderForVM(vmId);
        if (!provider) {
            return false;
        }
        
        LOG_INFO("VMManager", "Deleting VM " + vmId + (force ? " (force)" : ""));
        
        updateVMState(vmId, VMState::DELETING);
        
        if (!provider->terminateInstance(vmId)) {
            if (!force) {
                LOG_ERROR("VMManager", "Failed to delete VM " + vmId);
                updateVMState(vmId, VMState::ERROR);
                return false;
            }
        }
        
        // Remove from memory
        vmConfigs.erase(vmId);
        vmInfos.erase(vmId);
        
        // TODO: Remove from database
        
        core::EventManager::getInstance().dispatch("vm.deleted", {{"vmId", vmId}});
        
        LOG_INFO("VMManager", "VM " + vmId + " deleted successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to delete VM: ") + e.what());
        return false;
    }
}

bool VMManager::suspendVM(const std::string& vmId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmInfos.find(vmId);
    if (it == vmInfos.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return false;
    }
    
    if (it->second.state != VMState::RUNNING) {
        LOG_ERROR("VMManager", "VM " + vmId + " is not running");
        return false;
    }
    
    try {
        auto* provider = getProviderForVM(vmId);
        if (!provider) {
            return false;
        }
        
        LOG_INFO("VMManager", "Suspending VM " + vmId);
        
        if (!provider->suspendInstance(vmId)) {
            LOG_ERROR("VMManager", "Failed to suspend VM " + vmId);
            return false;
        }
        
        updateVMState(vmId, VMState::SUSPENDED);
        
        LOG_INFO("VMManager", "VM " + vmId + " suspended successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to suspend VM: ") + e.what());
        return false;
    }
}

bool VMManager::resumeVM(const std::string& vmId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmInfos.find(vmId);
    if (it == vmInfos.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return false;
    }
    
    if (it->second.state != VMState::SUSPENDED) {
        LOG_ERROR("VMManager", "VM " + vmId + " is not suspended");
        return false;
    }
    
    try {
        auto* provider = getProviderForVM(vmId);
        if (!provider) {
            return false;
        }
        
        LOG_INFO("VMManager", "Resuming VM " + vmId);
        
        if (!provider->resumeInstance(vmId)) {
            LOG_ERROR("VMManager", "Failed to resume VM " + vmId);
            return false;
        }
        
        updateVMState(vmId, VMState::RUNNING);
        
        LOG_INFO("VMManager", "VM " + vmId + " resumed successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to resume VM: ") + e.what());
        return false;
    }
}

std::optional<VMConfig> VMManager::getVMConfig(const std::string& vmId) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        return std::nullopt;
    }
    
    return it->second;
}

std::optional<VMInfo> VMManager::getVMInfo(const std::string& vmId) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmInfos.find(vmId);
    if (it == vmInfos.end()) {
        return std::nullopt;
    }
    
    return it->second;
}

std::vector<VMConfig> VMManager::listVMs() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<VMConfig> result;
    result.reserve(vmConfigs.size());
    
    for (const auto& [id, config] : vmConfigs) {
        result.push_back(config);
    }
    
    return result;
}

std::vector<VMConfig> VMManager::listVMsByProvider(const std::string& provider) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<VMConfig> result;
    
    for (const auto& [id, config] : vmConfigs) {
        if (config.provider == provider) {
            result.push_back(config);
        }
    }
    
    return result;
}

std::vector<VMConfig> VMManager::listVMsByState(VMState state) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<VMConfig> result;
    
    for (const auto& [id, config] : vmConfigs) {
        auto infoIt = vmInfos.find(id);
        if (infoIt != vmInfos.end() && infoIt->second.state == state) {
            result.push_back(config);
        }
    }
    
    return result;
}

bool VMManager::updateVMConfig(const std::string& vmId, const VMConfig& config) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return false;
    }
    
    it->second = config;
    it->second.updatedAt = utils::getCurrentTimestamp();
    
    saveVMToDatabase(it->second);
    
    LOG_INFO("VMManager", "VM " + vmId + " configuration updated");
    return true;
}

std::string VMManager::getVMConsoleUrl(const std::string& vmId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return "";
    }
    
    auto* provider = getProviderForVM(vmId);
    if (!provider) {
        return "";
    }
    
    return provider->getConsoleUrl(vmId);
}

CloudProvider* VMManager::getProviderForVM(const std::string& vmId) {
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        return nullptr;
    }
    
    return CloudProvider::getProvider(it->second.provider);
}

bool VMManager::saveVMToDatabase(const VMConfig& config) {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = R"(
            INSERT OR REPLACE INTO vms (
                id, name, description, provider, region, zone,
                instance_type, image_id, ssh_key_id, cpu_count,
                memory_gb, disk_gb, disk_type, network_id,
                security_group_id, tags, user_data, auto_backup,
                backup_retention_days, monitoring, created_at, updated_at
            ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        )";
        
        // Serialize tags to JSON
        nlohmann::json tagsJson = config.tags;
        
        db.execute(sql, std::vector<std::string>{
            config.id, config.name, config.description, config.provider,
            config.region, config.zone, config.instanceType, config.imageId,
            config.sshKeyId, std::to_string(config.cpuCount), 
            std::to_string(config.memoryGB), std::to_string(config.diskGB),
            config.diskType, config.networkId, config.securityGroupId,
            tagsJson.dump(), config.userData, 
            std::to_string(config.autoBackup ? 1 : 0),
            std::to_string(config.backupRetentionDays), 
            std::to_string(config.monitoring ? 1 : 0),
            config.createdAt, config.updatedAt
        });
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to save VM to database: ") + e.what());
        return false;
    }
}

bool VMManager::loadVMsFromDatabase() {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = "SELECT * FROM vms ORDER BY created_at DESC";
        
        auto results = db.query(sql);
        
        for (auto& row : results) {
            VMConfig config;
            config.id = row["id"];
            config.name = row["name"];
            config.description = row["description"];
            config.provider = row["provider"];
            config.region = row["region"];
            config.zone = row["zone"];
            config.instanceType = row["instance_type"];
            config.imageId = row["image_id"];
            config.sshKeyId = row["ssh_key_id"];
            config.cpuCount = std::stoi(row["cpu_count"]);
            config.memoryGB = std::stoi(row["memory_gb"]);
            config.diskGB = std::stoi(row["disk_gb"]);
            config.diskType = row["disk_type"];
            config.networkId = row["network_id"];
            config.securityGroupId = row["security_group_id"];
            
            // Parse tags from JSON
            std::string tagsStr = row["tags"];
            if (!tagsStr.empty()) {
                nlohmann::json tagsJson = nlohmann::json::parse(tagsStr);
                for (auto& [key, value] : tagsJson.items()) {
                    config.tags[key] = value.get<std::string>();
                }
            }
            
            config.userData = row["user_data"];
            config.autoBackup = std::stoi(row["auto_backup"]) != 0;
            config.backupRetentionDays = std::stoi(row["backup_retention_days"]);
            config.monitoring = std::stoi(row["monitoring"]) != 0;
            config.createdAt = row["created_at"];
            config.updatedAt = row["updated_at"];
            
            vmConfigs[config.id] = config;
            
            // Initialize VM info
            VMInfo info;
            info.id = config.id;
            info.state = VMState::PENDING;
            info.cpuUsage = 0;
            info.memoryUsage = 0;
            info.diskUsage = 0;
            vmInfos[config.id] = info;
        }
        
        LOG_INFO("VMManager", "Loaded " + std::to_string(results.size()) + " VMs from database");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to load VMs from database: ") + e.what());
        return false;
    }
}

bool VMManager::updateVMState(const std::string& vmId, VMState state) {
    auto it = vmInfos.find(vmId);
    if (it == vmInfos.end()) {
        return false;
    }
    
    it->second.state = state;
    it->second.lastChecked = utils::getCurrentTimestamp();
    
    try {
        auto& db = core::Database::getInstance();
        std::string sql = "UPDATE vms SET state = ?, updated_at = ? WHERE id = ?";
        db.execute(sql, std::vector<std::string>{
            vmStateToString(state), 
            it->second.lastChecked, 
            vmId
        });
        return true;
    } catch (...) {
        return false;
    }
}

void VMManager::monitoringLoop() {
    LOG_INFO("VMManager", "Monitoring thread started");
    
    while (running) {
        try {
            refreshAllVMStates();
        } catch (const std::exception& e) {
            LOG_ERROR("VMManager", std::string("Monitoring error: ") + e.what());
        }
        
        std::this_thread::sleep_for(30s);
    }
    
    LOG_INFO("VMManager", "Monitoring thread stopped");
}

void VMManager::refreshAllVMStates() {
    std::lock_guard<std::mutex> lock(mutex);
    
    for (auto& [vmId, info] : vmInfos) {
        try {
            auto* provider = getProviderForVM(vmId);
            if (!provider) {
                continue;
            }
            
            auto providerInfo = provider->getInstanceInfo(vmId);
            if (providerInfo.has_value()) {
                info.state = providerInfo->state;
                info.publicIp = providerInfo->publicIp;
                info.privateIp = providerInfo->privateIp;
                info.lastChecked = utils::getCurrentTimestamp();
            }
        } catch (...) {
            // Continue monitoring other VMs
        }
    }
}

bool VMManager::refreshVMState(const std::string& vmId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto* provider = getProviderForVM(vmId);
    if (!provider) {
        return false;
    }
    
    auto it = vmInfos.find(vmId);
    if (it == vmInfos.end()) {
        return false;
    }
    
    auto providerInfo = provider->getInstanceInfo(vmId);
    if (providerInfo.has_value()) {
        it->second.state = providerInfo->state;
        it->second.publicIp = providerInfo->publicIp;
        it->second.privateIp = providerInfo->privateIp;
        it->second.lastChecked = utils::getCurrentTimestamp();
        return true;
    }
    
    return false;
}

std::map<std::string, double> VMManager::getVMMetrics(const std::string& vmId) {
    std::map<std::string, double> metrics;
    
    auto it = vmInfos.find(vmId);
    if (it != vmInfos.end()) {
        metrics["cpu_usage"] = it->second.cpuUsage;
        metrics["memory_usage"] = it->second.memoryUsage;
        metrics["disk_usage"] = it->second.diskUsage;
    }
    
    return metrics;
}

bool VMManager::checkVMHealth(const std::string& vmId) {
    auto it = vmInfos.find(vmId);
    if (it == vmInfos.end()) {
        return false;
    }
    
    // VM is healthy if it's running and not in error state
    return it->second.state == VMState::RUNNING && it->second.errorMessage.empty();
}

// ============================================================================
// Snapshot Management
// ============================================================================

std::string VMManager::createSnapshot(const std::string& vmId, 
                                      const std::string& name,
                                      const std::string& description) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return "";
    }
    
    try {
        auto* provider = getProviderForVM(vmId);
        if (!provider) {
            return "";
        }
        
        LOG_INFO("VMManager", "Creating snapshot for VM " + vmId);
        
        std::string snapshotId = provider->createSnapshot(vmId, name);
        if (snapshotId.empty()) {
            LOG_ERROR("VMManager", "Failed to create snapshot for VM " + vmId);
            return "";
        }
        
        VMSnapshot snapshot;
        snapshot.id = "snap-" + utils::generateId(8);
        snapshot.vmId = vmId;
        snapshot.name = name;
        snapshot.description = description;
        snapshot.snapshotId = snapshotId;
        snapshot.state = "pending";
        snapshot.createdAt = utils::getCurrentTimestamp();
        
        vmSnapshots[vmId].push_back(snapshot);
        saveSnapshotToDatabase(snapshot);
        
        LOG_INFO("VMManager", "Snapshot " + snapshot.id + " created for VM " + vmId);
        return snapshot.id;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to create snapshot: ") + e.what());
        return "";
    }
}

bool VMManager::restoreSnapshot(const std::string& snapshotId,
                                const std::string& targetVmId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    // Find snapshot
    VMSnapshot* snapshot = nullptr;
    std::string sourceVmId;
    
    for (auto& [vmId, snapshots] : vmSnapshots) {
        for (auto& s : snapshots) {
            if (s.id == snapshotId) {
                snapshot = &s;
                sourceVmId = vmId;
                break;
            }
        }
        if (snapshot) break;
    }
    
    if (!snapshot) {
        LOG_ERROR("VMManager", "Snapshot not found: " + snapshotId);
        return false;
    }
    
    try {
        auto* provider = getProviderForVM(sourceVmId);
        if (!provider) {
            return false;
        }
        
        LOG_INFO("VMManager", "Restoring snapshot " + snapshotId);
        
        std::string newVmId = targetVmId.empty() ? generateVMId() : targetVmId;
        
        if (!provider->restoreFromSnapshot(snapshot->snapshotId, newVmId)) {
            LOG_ERROR("VMManager", "Failed to restore from snapshot " + snapshotId);
            return false;
        }
        
        core::EventManager::getInstance().dispatch("vm.restored", {
            {"snapshotId", snapshotId},
            {"newVmId", newVmId}
        });
        
        LOG_INFO("VMManager", "Snapshot " + snapshotId + " restored successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to restore snapshot: ") + e.what());
        return false;
    }
}

std::vector<VMSnapshot> VMManager::listSnapshots(const std::string& vmId) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmSnapshots.find(vmId);
    if (it == vmSnapshots.end()) {
        return {};
    }
    
    return it->second;
}

bool VMManager::deleteSnapshot(const std::string& snapshotId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    for (auto it = vmSnapshots.begin(); it != vmSnapshots.end(); ++it) {
        auto& snapshots = it->second;
        for (auto snapIt = snapshots.begin(); snapIt != snapshots.end(); ++snapIt) {
            if (snapIt->id == snapshotId) {
                try {
                    auto* provider = getProviderForVM(it->first);
                    if (provider) {
                        provider->deleteSnapshot(snapIt->snapshotId);
                    }
                    
                    snapshots.erase(snapIt);
                    
                    LOG_INFO("VMManager", "Snapshot " + snapshotId + " deleted");
                    return true;
                    
                } catch (const std::exception& e) {
                    LOG_ERROR("VMManager", std::string("Failed to delete snapshot: ") + e.what());
                    return false;
                }
            }
        }
    }
    
    LOG_ERROR("VMManager", "Snapshot not found: " + snapshotId);
    return false;
}

bool VMManager::saveSnapshotToDatabase(const VMSnapshot& snapshot) {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = R"(
            INSERT INTO vm_snapshots (
                id, vm_id, name, description, snapshot_id,
                state, size_gb, created_at, expires_at
            ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
        )";
        
        db.execute(sql, std::vector<std::string>{
            snapshot.id, snapshot.vmId, snapshot.name,
            snapshot.description, snapshot.snapshotId,
            snapshot.state, std::to_string(snapshot.sizeGB),
            snapshot.createdAt, snapshot.expiresAt
        });
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to save snapshot: ") + e.what());
        return false;
    }
}

// ============================================================================
// Backup Management
// ============================================================================

std::string VMManager::createBackup(const std::string& vmId, 
                                    const std::string& type) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return "";
    }
    
    try {
        auto* provider = getProviderForVM(vmId);
        if (!provider) {
            return "";
        }
        
        LOG_INFO("VMManager", "Creating " + type + " backup for VM " + vmId);
        
        std::string backupId = "backup-" + utils::generateId(8);
        
        VMBackup backup;
        backup.id = backupId;
        backup.vmId = vmId;
        backup.type = type;
        backup.state = "running";
        backup.startedAt = utils::getCurrentTimestamp();
        
        // Create backup through provider
        std::string providerBackupId = provider->createBackup(vmId, backupId);
        if (providerBackupId.empty()) {
            LOG_ERROR("VMManager", "Failed to create backup for VM " + vmId);
            backup.state = "failed";
            backup.errorMessage = "Provider failed to create backup";
            vmBackups[vmId].push_back(backup);
            return "";
        }
        
        backup.snapshotId = providerBackupId;
        backup.state = "completed";
        backup.completedAt = utils::getCurrentTimestamp();
        
        vmBackups[vmId].push_back(backup);
        saveBackupToDatabase(backup);
        
        core::EventManager::getInstance().dispatch("vm.backed_up", {
            {"vmId", vmId},
            {"backupId", backupId},
            {"type", type}
        });
        
        LOG_INFO("VMManager", "Backup " + backupId + " created for VM " + vmId);
        return backupId;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to create backup: ") + e.what());
        return "";
    }
}

bool VMManager::restoreBackup(const std::string& backupId,
                              const std::string& targetVmId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    // Find backup
    VMBackup* backup = nullptr;
    std::string sourceVmId;
    
    for (auto& [vmId, backups] : vmBackups) {
        for (auto& b : backups) {
            if (b.id == backupId) {
                backup = &b;
                sourceVmId = vmId;
                break;
            }
        }
        if (backup) break;
    }
    
    if (!backup) {
        LOG_ERROR("VMManager", "Backup not found: " + backupId);
        return false;
    }
    
    try {
        auto* provider = getProviderForVM(sourceVmId);
        if (!provider) {
            return false;
        }
        
        LOG_INFO("VMManager", "Restoring backup " + backupId);
        
        std::string newVmId = targetVmId.empty() ? generateVMId() : targetVmId;
        
        if (!provider->restoreFromBackup(backup->snapshotId, newVmId)) {
            LOG_ERROR("VMManager", "Failed to restore from backup " + backupId);
            return false;
        }
        
        core::EventManager::getInstance().dispatch("vm.restored", {
            {"backupId", backupId},
            {"newVmId", newVmId}
        });
        
        LOG_INFO("VMManager", "Backup " + backupId + " restored successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to restore backup: ") + e.what());
        return false;
    }
}

std::vector<VMBackup> VMManager::listBackups(const std::string& vmId) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmBackups.find(vmId);
    if (it == vmBackups.end()) {
        return {};
    }
    
    return it->second;
}

bool VMManager::deleteBackup(const std::string& backupId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    for (auto it = vmBackups.begin(); it != vmBackups.end(); ++it) {
        auto& backups = it->second;
        for (auto backupIt = backups.begin(); backupIt != backups.end(); ++backupIt) {
            if (backupIt->id == backupId) {
                try {
                    auto* provider = getProviderForVM(it->first);
                    if (provider) {
                        provider->deleteBackup(backupIt->snapshotId);
                    }
                    
                    backups.erase(backupIt);
                    
                    LOG_INFO("VMManager", "Backup " + backupId + " deleted");
                    return true;
                    
                } catch (const std::exception& e) {
                    LOG_ERROR("VMManager", std::string("Failed to delete backup: ") + e.what());
                    return false;
                }
            }
        }
    }
    
    LOG_ERROR("VMManager", "Backup not found: " + backupId);
    return false;
}

bool VMManager::scheduleBackup(const std::string& vmId,
                               const std::string& cronExpr,
                               int retentionDays) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return false;
    }
    
    backupSchedules[vmId] = cronExpr;
    backupRetention[vmId] = retentionDays;
    
    LOG_INFO("VMManager", "Scheduled backup for VM " + vmId + " with cron: " + cronExpr);
    return true;
}

bool VMManager::cancelBackupSchedule(const std::string& vmId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    backupSchedules.erase(vmId);
    backupRetention.erase(vmId);
    
    LOG_INFO("VMManager", "Cancelled backup schedule for VM " + vmId);
    return true;
}

bool VMManager::saveBackupToDatabase(const VMBackup& backup) {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = R"(
            INSERT INTO vm_backups (
                id, vm_id, snapshot_id, type, state,
                size_gb, storage_location, started_at,
                completed_at, error_message
            ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        )";
        
        db.execute(sql, std::vector<std::string>{
            backup.id, backup.vmId, backup.snapshotId,
            backup.type, backup.state, std::to_string(backup.sizeGB),
            backup.storageLocation, backup.startedAt,
            backup.completedAt, backup.errorMessage
        });
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to save backup: ") + e.what());
        return false;
    }
}

// ============================================================================
// VM Migration
// ============================================================================

bool VMManager::migrateVM(const std::string& vmId,
                          const std::string& targetProviderName,
                          const std::string& targetRegion,
                          bool live) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = vmConfigs.find(vmId);
    if (it == vmConfigs.end()) {
        LOG_ERROR("VMManager", "VM not found: " + vmId);
        return false;
    }
    
    auto& config = it->second;
    
    if (config.provider == targetProviderName && config.region == targetRegion) {
        LOG_WARNING("VMManager", "VM " + vmId + " is already in target location");
        return true;
    }
    
    try {
        LOG_INFO("VMManager", "Migrating VM " + vmId + " to " + targetProviderName + "/" + targetRegion);
        
        updateVMState(vmId, VMState::MIGRATING);
        
        auto* sourceProvider = getProviderForVM(vmId);
        auto* targetProvider = CloudProvider::getProvider(targetProviderName);
        
        if (!sourceProvider || !targetProvider) {
            LOG_ERROR("VMManager", "Provider not found for migration");
            updateVMState(vmId, VMState::ERROR);
            return false;
        }
        
        // Create snapshot of current VM
        std::string snapshotId = sourceProvider->createSnapshot(vmId, "migration-" + vmId);
        if (snapshotId.empty()) {
            LOG_ERROR("VMManager", "Failed to create snapshot for migration");
            updateVMState(vmId, VMState::ERROR);
            return false;
        }
        
        // Export snapshot to target provider
        if (!sourceProvider->exportSnapshot(snapshotId, targetProvider, targetRegion)) {
            LOG_ERROR("VMManager", "Failed to export snapshot");
            updateVMState(vmId, VMState::ERROR);
            return false;
        }
        
        // Create new VM from snapshot in target location
        VMConfig newConfig = config;
        newConfig.provider = targetProviderName;
        newConfig.region = targetRegion;
        newConfig.zone = ""; // Will be set by provider
        
        std::string newVmId = targetProvider->createInstanceFromSnapshot(snapshotId, newConfig);
        if (newVmId.empty()) {
            LOG_ERROR("VMManager", "Failed to create VM in target location");
            updateVMState(vmId, VMState::ERROR);
            return false;
        }
        
        // If live migration, sync data and switch over
        if (live) {
            // TODO: Implement live sync
            LOG_INFO("VMManager", "Live migration not fully implemented, performing cold migration");
        }
        
        // Update configuration
        config.provider = targetProviderName;
        config.region = targetRegion;
        config.updatedAt = utils::getCurrentTimestamp();
        
        updateVMState(vmId, VMState::RUNNING);
        
        core::EventManager::getInstance().dispatch("vm.migrated", {
            {"vmId", vmId},
            {"fromProvider", it->second.provider},
            {"toProvider", targetProviderName},
            {"toRegion", targetRegion}
        });
        
        LOG_INFO("VMManager", "VM " + vmId + " migrated successfully");
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("VMManager", std::string("Failed to migrate VM: ") + e.what());
        updateVMState(vmId, VMState::ERROR);
        return false;
    }
}

} // namespace stratos::vm
