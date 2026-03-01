#include "IPManager.hpp"
#include "../core/Logger.hpp"
#include "../core/Configuration.hpp"
#include "../vm/CloudProvider.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace stratos::ip {

// ============================================================================
// IP Status Utilities
// ============================================================================

std::string ipStatusToString(IPStatus status) {
    switch (status) {
        case IPStatus::AVAILABLE: return "available";
        case IPStatus::ALLOCATED: return "allocated";
        case IPStatus::ASSOCIATED: return "associated";
        case IPStatus::RESERVED: return "reserved";
        case IPStatus::RELEASED: return "released";
        default: return "unknown";
    }
}

IPStatus stringToIPStatus(const std::string& str) {
    if (str == "available") return IPStatus::AVAILABLE;
    if (str == "allocated") return IPStatus::ALLOCATED;
    if (str == "associated") return IPStatus::ASSOCIATED;
    if (str == "reserved") return IPStatus::RESERVED;
    if (str == "released") return IPStatus::RELEASED;
    return IPStatus::AVAILABLE;
}

// ============================================================================
// IPManager Implementation
// ============================================================================

IPManager& IPManager::getInstance() {
    static IPManager instance;
    return instance;
}

IPManager::~IPManager() {
    shutdown();
}

bool IPManager::initialize() {
    std::lock_guard<std::mutex> lock(mutex);
    
    try {
        LOG_INFO("IPManager", "Initializing IP Manager...");
        
        // Load IP pools from database
        if (!loadPoolsFromDatabase()) {
            LOG_WARNING("IPManager", "No IP pools loaded from database");
        }
        
        // Load IP addresses from database
        if (!loadIPsFromDatabase()) {
            LOG_WARNING("IPManager", "No IP addresses loaded from database");
        }
        
        LOG_INFO("IPManager", "IP Manager initialized successfully");
        LOG_INFO("IPManager", "Loaded " + std::to_string(ipPools.size()) + " pools and " + 
                std::to_string(ipAddresses.size()) + " IP addresses");
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Initialization failed: ") + e.what());
        return false;
    }
}

void IPManager::shutdown() {
    LOG_INFO("IPManager", "Shutting down IP Manager...");
    LOG_INFO("IPManager", "IP Manager shutdown complete");
}

std::string IPManager::generateIPId() {
    return "ip-" + utils::generateId(8);
}

bool IPManager::validateIPAddress(const std::string& address, IPType type) {
    if (address.empty()) {
        return false;
    }
    
    if (type == IPType::IPv4) {
        // Simple IPv4 validation without regex
        int dots = 0;
        int num = 0;
        bool hasDigit = false;
        
        for (size_t i = 0; i < address.length(); ++i) {
            char c = address[i];
            
            if (c >= '0' && c <= '9') {
                num = num * 10 + (c - '0');
                if (num > 255) return false;
                hasDigit = true;
            } else if (c == '.') {
                if (!hasDigit || i == 0) return false;
                dots++;
                num = 0;
                hasDigit = false;
            } else {
                return false;
            }
        }
        
        return dots == 3 && hasDigit && num <= 255;
    } else {
        // Simple IPv6 validation
        if (address.empty() || address.length() > 39) {
            return false;
        }
        
        int colons = 0;
        for (char c : address) {
            if (c == ':') {
                colons++;
            } else if (!((c >= '0' && c <= '9') || 
                        (c >= 'a' && c <= 'f') || 
                        (c >= 'A' && c <= 'F'))) {
                return false;
            }
        }
        
        return colons >= 2 && colons <= 7;
    }
}

IPType IPManager::detectIPType(const std::string& address) {
    if (address.find(':') != std::string::npos) {
        return IPType::IPv6;
    }
    return IPType::IPv4;
}

bool IPManager::parseCIDR(const std::string& cidr,
                         std::string& network,
                         std::string& netmask,
                         std::string& broadcast,
                         int& totalHosts) {
    // Parse CIDR without regex: x.x.x.x/yy
    size_t slashPos = cidr.find('/');
    if (slashPos == std::string::npos || slashPos == 0) {
        return false;
    }
    
    std::string ipPart = cidr.substr(0, slashPos);
    std::string prefixStr = cidr.substr(slashPos + 1);
    
    int prefix = std::stoi(prefixStr);
    if (prefix < 0 || prefix > 32) {
        return false;
    }
    
    // Parse IP address
    int octets[4] = {0, 0, 0, 0};
    int octetIdx = 0;
    int currentNum = 0;
    bool hasDigit = false;
    
    for (size_t i = 0; i < ipPart.length(); ++i) {
        char c = ipPart[i];
        
        if (c >= '0' && c <= '9') {
            currentNum = currentNum * 10 + (c - '0');
            if (currentNum > 255) return false;
            hasDigit = true;
        } else if (c == '.') {
            if (!hasDigit) return false;
            if (octetIdx >= 3) return false;
            octets[octetIdx++] = currentNum;
            currentNum = 0;
            hasDigit = false;
        } else {
            return false;
        }
    }
    
    if (!hasDigit || octetIdx != 3) {
        return false;
    }
    octets[3] = currentNum;
    
    // Calculate netmask
    uint32_t mask = (prefix == 0) ? 0 : (~0U << (32 - prefix));
    
    // Build IP as 32-bit value
    uint32_t ip = (octets[0] << 24) | (octets[1] << 16) | (octets[2] << 8) | octets[3];
    
    // Calculate network address
    uint32_t netAddr = ip & mask;
    
    // Calculate broadcast
    uint32_t broadAddr = netAddr | ~mask;
    
    // Convert back to string
    auto toIPString = [](uint32_t addr) -> std::string {
        return std::to_string((addr >> 24) & 0xFF) + "." +
               std::to_string((addr >> 16) & 0xFF) + "." +
               std::to_string((addr >> 8) & 0xFF) + "." +
               std::to_string(addr & 0xFF);
    };
    
    network = toIPString(netAddr);
    netmask = toIPString(mask);
    broadcast = toIPString(broadAddr);
    totalHosts = (prefix == 32) ? 1 : (1 << (32 - prefix));
    
    return true;
}

bool IPManager::isIPInCIDR(const std::string& ip, const std::string& cidr) {
    std::string network, netmask, broadcast;
    int totalHosts;
    
    if (!parseCIDR(cidr, network, netmask, broadcast, totalHosts)) {
        return false;
    }
    
    // Simple check: IP should be between network and broadcast
    // For production, proper bitwise comparison is needed
    return ip >= network && ip <= broadcast;
}

std::string IPManager::allocateIP(const std::string& poolId,
                                  const std::string& provider,
                                  const std::string& region,
                                  IPType type) {
    std::lock_guard<std::mutex> lock(mutex);
    
    try {
        IPAddress ip;
        ip.id = generateIPId();
        
        // If pool specified, allocate from pool
        if (!poolId.empty()) {
            auto poolIt = ipPools.find(poolId);
            if (poolIt == ipPools.end()) {
                LOG_ERROR("IPManager", "Pool not found: " + poolId);
                return "";
            }
            
            // Find available IP in pool
            // For now, generate a simple IP based on pool CIDR
            std::string network, netmask, broadcast;
            int totalHosts;
            
            if (!parseCIDR(poolIt->second.cidr, network, netmask, broadcast, totalHosts)) {
                LOG_ERROR("IPManager", "Invalid pool CIDR: " + poolIt->second.cidr);
                return "";
            }
            
            // Simple allocation: increment last octet
            // Production should track allocated IPs properly
            ip.address = network;
            ip.address.replace(ip.address.rfind('.') + 1, std::string::npos,
                              std::to_string(poolIt->second.allocatedAddresses + 1));
            
            ip.provider = poolIt->second.provider;
            ip.region = poolIt->second.region;
            
            poolIt->second.availableAddresses--;
            poolIt->second.allocatedAddresses++;
            
        } else {
            // Allocate new IP without pool
            if (type == IPType::IPv4) {
                // Generate a random private IP for now
                ip.address = "10.0." + std::to_string(rand() % 256) + "." + std::to_string(rand() % 256);
            } else {
                ip.address = "fd00::" + utils::generateId(4);
            }
            
            ip.provider = provider;
            ip.region = region;
        }
        
        ip.type = type;
        ip.status = IPStatus::ALLOCATED;
        ip.isElastic = false;
        ip.costPerHour = 0.0;
        ip.allocatedAt = utils::getCurrentTimestamp();
        
        // Validate generated IP
        if (!validateIPAddress(ip.address, ip.type)) {
            LOG_ERROR("IPManager", "Generated invalid IP: " + ip.address);
            return "";
        }
        
        // Store IP
        ipAddresses[ip.id] = ip;
        
        if (!poolId.empty()) {
            poolIPs[poolId].push_back(ip.id);
            savePoolToDatabase(ipPools[poolId]);
        }
        
        saveIPToDatabase(ip);
        
        LOG_INFO("IPManager", "Allocated IP " + ip.address + " (" + ip.id + ")");
        
        // Emit event
        core::EventManager::getInstance().dispatch("ip.allocated", {
            {"ipId", ip.id},
            {"address", ip.address},
            {"provider", ip.provider},
            {"region", ip.region}
        });
        
        return ip.address;
        
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to allocate IP: ") + e.what());
        return "";
    }
}

bool IPManager::allocateSpecificIP(const std::string& address,
                                   const std::string& poolId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    if (!validateIPAddress(address)) {
        LOG_ERROR("IPManager", "Invalid IP address: " + address);
        return false;
    }
    
    // Check if already exists
    for (const auto& [id, ip] : ipAddresses) {
        if (ip.address == address) {
            LOG_ERROR("IPManager", "IP already exists: " + address);
            return false;
        }
    }
    
    try {
        IPAddress ip;
        ip.id = generateIPId();
        ip.address = address;
        ip.type = detectIPType(address);
        ip.status = IPStatus::ALLOCATED;
        ip.isElastic = false;
        ip.costPerHour = 0.0;
        ip.allocatedAt = utils::getCurrentTimestamp();
        
        if (!poolId.empty()) {
            auto poolIt = ipPools.find(poolId);
            if (poolIt != ipPools.end()) {
                ip.provider = poolIt->second.provider;
                ip.region = poolIt->second.region;
                poolIPs[poolId].push_back(ip.id);
            }
        }
        
        ipAddresses[ip.id] = ip;
        saveIPToDatabase(ip);
        
        LOG_INFO("IPManager", "Allocated specific IP " + address);
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to allocate specific IP: ") + e.what());
        return false;
    }
}

bool IPManager::releaseIP(const std::string& ipId, bool force) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipAddresses.find(ipId);
    if (it == ipAddresses.end()) {
        // Try to find by address
        for (auto iter = ipAddresses.begin(); iter != ipAddresses.end(); ++iter) {
            if (iter->second.address == ipId) {
                it = iter;
                break;
            }
        }
        
        if (it == ipAddresses.end()) {
            LOG_ERROR("IPManager", "IP not found: " + ipId);
            return false;
        }
    }
    
    if (it->second.status == IPStatus::ASSOCIATED && !force) {
        LOG_ERROR("IPManager", "IP " + it->second.address + " is still associated");
        return false;
    }
    
    try {
        LOG_INFO("IPManager", "Releasing IP " + it->second.address);
        
        // If elastic IP, release from provider
        if (it->second.isElastic && !it->second.allocationId.empty()) {
            auto* provider = vm::CloudProvider::getProvider(it->second.provider);
            if (provider) {
                provider->releaseElasticIp(it->second.allocationId);
            }
        }
        
        it->second.status = IPStatus::RELEASED;
        it->second.releasedAt = utils::getCurrentTimestamp();
        it->second.associatedVmId = "";
        
        saveIPToDatabase(it->second);
        
        LOG_INFO("IPManager", "Released IP " + it->second.address);
        
        core::EventManager::getInstance().dispatch("ip.released", {
            {"ipId", it->second.id},
            {"address", it->second.address}
        });
        
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to release IP: ") + e.what());
        return false;
    }
}

bool IPManager::associateIP(const std::string& ipId, const std::string& vmId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipAddresses.find(ipId);
    if (it == ipAddresses.end()) {
        // Try by address
        for (auto iter = ipAddresses.begin(); iter != ipAddresses.end(); ++iter) {
            if (iter->second.address == ipId) {
                it = iter;
                break;
            }
        }
        
        if (it == ipAddresses.end()) {
            LOG_ERROR("IPManager", "IP not found: " + ipId);
            return false;
        }
    }
    
    if (it->second.status != IPStatus::ALLOCATED && it->second.status != IPStatus::AVAILABLE) {
        LOG_ERROR("IPManager", "IP " + it->second.address + " is not available");
        return false;
    }
    
    try {
        LOG_INFO("IPManager", "Associating IP " + it->second.address + " with VM " + vmId);
        
        // Associate through provider if elastic
        if (it->second.isElastic && !it->second.allocationId.empty()) {
            auto* provider = vm::CloudProvider::getProvider(it->second.provider);
            if (provider) {
                provider->associateElasticIp(it->second.allocationId, vmId);
            }
        }
        
        it->second.status = IPStatus::ASSOCIATED;
        it->second.associatedVmId = vmId;
        it->second.associatedAt = utils::getCurrentTimestamp();
        
        vmIPs[vmId].push_back(it->second.id);
        
        saveIPToDatabase(it->second);
        
        LOG_INFO("IPManager", "Associated IP " + it->second.address + " with VM " + vmId);
        
        core::EventManager::getInstance().dispatch("ip.associated", {
            {"ipId", it->second.id},
            {"address", it->second.address},
            {"vmId", vmId}
        });
        
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to associate IP: ") + e.what());
        return false;
    }
}

bool IPManager::disassociateIP(const std::string& ipId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipAddresses.find(ipId);
    if (it == ipAddresses.end()) {
        for (auto iter = ipAddresses.begin(); iter != ipAddresses.end(); ++iter) {
            if (iter->second.address == ipId) {
                it = iter;
                break;
            }
        }
        
        if (it == ipAddresses.end()) {
            LOG_ERROR("IPManager", "IP not found: " + ipId);
            return false;
        }
    }
    
    if (it->second.status != IPStatus::ASSOCIATED) {
        LOG_ERROR("IPManager", "IP " + it->second.address + " is not associated");
        return false;
    }
    
    try {
        std::string vmId = it->second.associatedVmId;
        
        LOG_INFO("IPManager", "Disassociating IP " + it->second.address + " from VM " + vmId);
        
        // Disassociate through provider if elastic
        if (it->second.isElastic && !it->second.allocationId.empty()) {
            auto* provider = vm::CloudProvider::getProvider(it->second.provider);
            if (provider) {
                provider->disassociateElasticIp(it->second.allocationId);
            }
        }
        
        it->second.status = IPStatus::ALLOCATED;
        it->second.associatedVmId = "";
        
        // Remove from VM mapping
        auto vmIt = vmIPs.find(vmId);
        if (vmIt != vmIPs.end()) {
            vmIt->second.erase(
                std::remove(vmIt->second.begin(), vmIt->second.end(), it->second.id),
                vmIt->second.end()
            );
        }
        
        saveIPToDatabase(it->second);
        
        LOG_INFO("IPManager", "Disassociated IP " + it->second.address);
        
        core::EventManager::getInstance().dispatch("ip.disassociated", {
            {"ipId", it->second.id},
            {"address", it->second.address},
            {"vmId", vmId}
        });
        
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to disassociate IP: ") + e.what());
        return false;
    }
}

bool IPManager::reserveIP(const std::string& ipId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipAddresses.find(ipId);
    if (it == ipAddresses.end()) {
        for (auto iter = ipAddresses.begin(); iter != ipAddresses.end(); ++iter) {
            if (iter->second.address == ipId) {
                it = iter;
                break;
            }
        }
        
        if (it == ipAddresses.end()) {
            LOG_ERROR("IPManager", "IP not found: " + ipId);
            return false;
        }
    }
    
    if (it->second.status != IPStatus::AVAILABLE && it->second.status != IPStatus::ALLOCATED) {
        LOG_ERROR("IPManager", "IP " + it->second.address + " cannot be reserved");
        return false;
    }
    
    it->second.status = IPStatus::RESERVED;
    saveIPToDatabase(it->second);
    
    LOG_INFO("IPManager", "Reserved IP " + it->second.address);
    return true;
}

std::optional<IPAddress> IPManager::getIPInfo(const std::string& ipId) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipAddresses.find(ipId);
    if (it != ipAddresses.end()) {
        return it->second;
    }
    
    // Try by address
    for (const auto& [id, ip] : ipAddresses) {
        if (ip.address == ipId) {
            return ip;
        }
    }
    
    return std::nullopt;
}

std::vector<IPAddress> IPManager::listIPs() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<IPAddress> result;
    result.reserve(ipAddresses.size());
    
    for (const auto& [id, ip] : ipAddresses) {
        result.push_back(ip);
    }
    
    return result;
}

std::vector<IPAddress> IPManager::listIPsByStatus(IPStatus status) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<IPAddress> result;
    
    for (const auto& [id, ip] : ipAddresses) {
        if (ip.status == status) {
            result.push_back(ip);
        }
    }
    
    return result;
}

std::vector<IPAddress> IPManager::listIPsByProvider(const std::string& provider) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<IPAddress> result;
    
    for (const auto& [id, ip] : ipAddresses) {
        if (ip.provider == provider) {
            result.push_back(ip);
        }
    }
    
    return result;
}

std::vector<IPAddress> IPManager::listIPsByVM(const std::string& vmId) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<IPAddress> result;
    
    auto it = vmIPs.find(vmId);
    if (it != vmIPs.end()) {
        for (const auto& ipId : it->second) {
            auto ipIt = ipAddresses.find(ipId);
            if (ipIt != ipAddresses.end()) {
                result.push_back(ipIt->second);
            }
        }
    }
    
    return result;
}

std::vector<IPAddress> IPManager::listAvailableIPs() const {
    return listIPsByStatus(IPStatus::AVAILABLE);
}

std::string IPManager::createIPPool(const std::string& name,
                                    const std::string& cidr,
                                    const std::string& provider,
                                    const std::string& region) {
    std::lock_guard<std::mutex> lock(mutex);
    
    try {
        IPBlock pool;
        pool.id = "pool-" + utils::generateId(8);
        pool.name = name;
        pool.cidr = cidr;
        pool.provider = provider;
        pool.region = region;
        pool.type = detectIPType(cidr.substr(0, cidr.find('/')));
        
        // Calculate pool size
        std::string network, netmask, broadcast;
        int totalHosts;
        
        if (!parseCIDR(cidr, network, netmask, broadcast, totalHosts)) {
            LOG_ERROR("IPManager", "Invalid CIDR: " + cidr);
            return "";
        }
        
        pool.totalAddresses = totalHosts;
        pool.availableAddresses = totalHosts;
        pool.allocatedAddresses = 0;
        pool.reservedAddresses = 0;
        pool.createdAt = utils::getCurrentTimestamp();
        
        ipPools[pool.id] = pool;
        poolIPs[pool.id] = std::vector<std::string>();
        
        savePoolToDatabase(pool);
        
        LOG_INFO("IPManager", "Created IP pool " + name + " (" + cidr + ")");
        
        core::EventManager::getInstance().dispatch("ip.pool_created", {
            {"poolId", pool.id},
            {"name", name},
            {"cidr", cidr}
        });
        
        return pool.id;
        
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to create IP pool: ") + e.what());
        return "";
    }
}

std::optional<IPBlock> IPManager::getIPPool(const std::string& poolId) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipPools.find(poolId);
    if (it != ipPools.end()) {
        return it->second;
    }
    
    return std::nullopt;
}

std::vector<IPBlock> IPManager::listIPPools() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::vector<IPBlock> result;
    result.reserve(ipPools.size());
    
    for (const auto& [id, pool] : ipPools) {
        result.push_back(pool);
    }
    
    return result;
}

bool IPManager::deleteIPPool(const std::string& poolId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipPools.find(poolId);
    if (it == ipPools.end()) {
        LOG_ERROR("IPManager", "Pool not found: " + poolId);
        return false;
    }
    
    if (it->second.allocatedAddresses > 0) {
        LOG_ERROR("IPManager", "Pool " + poolId + " still has allocated IPs");
        return false;
    }
    
    ipPools.erase(it);
    poolIPs.erase(poolId);
    
    LOG_INFO("IPManager", "Deleted IP pool " + poolId);
    return true;
}

bool IPManager::addExcludedRange(const std::string& poolId, const std::string& range) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipPools.find(poolId);
    if (it == ipPools.end()) {
        LOG_ERROR("IPManager", "Pool not found: " + poolId);
        return false;
    }
    
    it->second.excludedRanges.push_back(range);
    savePoolToDatabase(it->second);
    
    LOG_INFO("IPManager", "Added excluded range " + range + " to pool " + poolId);
    return true;
}

IPUsageStats IPManager::getUsageStats(const std::string& period) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    IPUsageStats stats;
    stats.period = period;
    stats.totalAllocated = 0;
    stats.totalAssociated = 0;
    stats.totalReleased = 0;
    stats.totalCost = 0.0;
    stats.peakUsage = 0;
    stats.averageUtilization = 0.0;
    
    // Calculate from current data
    for (const auto& [id, ip] : ipAddresses) {
        if (ip.status == IPStatus::ALLOCATED || ip.status == IPStatus::ASSOCIATED) {
            stats.totalAllocated++;
            
            if (ip.status == IPStatus::ASSOCIATED) {
                stats.totalAssociated++;
            }
            
            // Calculate cost
            if (!ip.allocatedAt.empty()) {
                // Simple cost calculation
                stats.totalCost += ip.costPerHour * 24 * 30; // Monthly
            }
        }
        
        if (ip.status == IPStatus::RELEASED) {
            stats.totalReleased++;
        }
    }
    
    stats.peakUsage = stats.totalAllocated;
    stats.averageUtilization = ipPools.empty() ? 0.0 : 
        (static_cast<double>(stats.totalAllocated) / ipPools.size()) * 100.0;
    
    return stats;
}

double IPManager::getIPCost(const std::string& ipId,
                           const std::string& startDate,
                           const std::string& endDate) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipAddresses.find(ipId);
    if (it == ipAddresses.end()) {
        return 0.0;
    }
    
    // Simple cost calculation based on hours
    // Production should use proper date arithmetic
    return it->second.costPerHour * 24 * 30; // Monthly estimate
}

double IPManager::getUtilization(const std::string& poolId) const {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipPools.find(poolId);
    if (it == ipPools.end() || it->second.totalAddresses == 0) {
        return 0.0;
    }
    
    return (static_cast<double>(it->second.allocatedAddresses) / 
            it->second.totalAddresses) * 100.0;
}

std::map<std::string, double> IPManager::generateUtilizationReport() const {
    std::lock_guard<std::mutex> lock(mutex);
    
    std::map<std::string, double> report;
    
    for (const auto& [id, pool] : ipPools) {
        report[id] = getUtilization(id);
    }
    
    return report;
}

std::string IPManager::allocateElasticIP(const std::string& provider,
                                        const std::string& region) {
    std::lock_guard<std::mutex> lock(mutex);
    
    try {
        auto* cloudProvider = vm::CloudProvider::getProvider(provider);
        if (!cloudProvider) {
            LOG_ERROR("IPManager", "Provider not found: " + provider);
            return "";
        }
        
        LOG_INFO("IPManager", "Allocating elastic IP from " + provider + " in " + region);
        
        std::string allocationId = cloudProvider->allocateElasticIp(region);
        if (allocationId.empty()) {
            LOG_ERROR("IPManager", "Failed to allocate elastic IP");
            return "";
        }
        
        // Create IP record
        IPAddress ip;
        ip.id = generateIPId();
        ip.address = ""; // Will be populated by provider
        ip.type = IPType::IPv4;
        ip.status = IPStatus::ALLOCATED;
        ip.provider = provider;
        ip.region = region;
        ip.allocationId = allocationId;
        ip.isElastic = true;
        ip.costPerHour = 0.005; // Typical elastic IP cost
        ip.allocatedAt = utils::getCurrentTimestamp();
        
        ipAddresses[ip.id] = ip;
        saveIPToDatabase(ip);
        
        LOG_INFO("IPManager", "Allocated elastic IP " + ip.address);
        
        return ip.address;
        
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to allocate elastic IP: ") + e.what());
        return "";
    }
}

bool IPManager::releaseElasticIP(const std::string& ipId) {
    return releaseIP(ipId, true);
}

int IPManager::syncIPsFromProvider(const std::string& provider,
                                  const std::string& region) {
    std::lock_guard<std::mutex> lock(mutex);
    
    try {
        auto* cloudProvider = vm::CloudProvider::getProvider(provider);
        if (!cloudProvider) {
            LOG_ERROR("IPManager", "Provider not found: " + provider);
            return 0;
        }
        
        LOG_INFO("IPManager", "Syncing IPs from " + provider + " in " + region);
        
        // TODO: Implement actual sync logic based on provider API
        int synced = 0;
        
        LOG_INFO("IPManager", "Synced " + std::to_string(synced) + " IPs");
        return synced;
        
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to sync IPs: ") + e.what());
        return 0;
    }
}

bool IPManager::refreshIPStatus(const std::string& ipId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = ipAddresses.find(ipId);
    if (it == ipAddresses.end()) {
        LOG_ERROR("IPManager", "IP not found: " + ipId);
        return false;
    }
    
    try {
        auto* provider = vm::CloudProvider::getProvider(it->second.provider);
        if (!provider) {
            return false;
        }
        
        // TODO: Refresh status from provider
        LOG_INFO("IPManager", "Refreshed status for IP " + it->second.address);
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to refresh IP status: ") + e.what());
        return false;
    }
}

bool IPManager::saveIPToDatabase(const IPAddress& ip) {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = R"(
            INSERT OR REPLACE INTO ip_addresses (
                id, address, type, status, provider, region,
                allocation_id, associated_vm_id, gateway, netmask,
                cidr, is_elastic, cost_per_hour, allocated_at,
                associated_at, released_at, tags
            ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        )";
        
        // Serialize tags
        nlohmann::json tagsJson = ip.tags;
        
        db.execute(sql, std::vector<std::string>{
            ip.id, ip.address, 
            ip.type == IPType::IPv4 ? "ipv4" : "ipv6",
            ipStatusToString(ip.status),
            ip.provider, ip.region,
            ip.allocationId, ip.associatedVmId,
            ip.gateway, ip.netmask,
            ip.cidr, std::to_string(ip.isElastic ? 1 : 0),
            std::to_string(ip.costPerHour), ip.allocatedAt,
            ip.associatedAt, ip.releasedAt,
            tagsJson.dump()
        });
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to save IP: ") + e.what());
        return false;
    }
}

bool IPManager::loadIPsFromDatabase() {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = "SELECT * FROM ip_addresses ORDER BY allocated_at DESC";
        auto results = db.query(sql);
        
        for (auto& row : results) {
            IPAddress ip;
            ip.id = row["id"];
            ip.address = row["address"];
            ip.type = row["type"] == "ipv6" ? IPType::IPv6 : IPType::IPv4;
            ip.status = stringToIPStatus(row["status"]);
            ip.provider = row["provider"];
            ip.region = row["region"];
            ip.allocationId = row["allocation_id"];
            ip.associatedVmId = row["associated_vm_id"];
            ip.gateway = row["gateway"];
            ip.netmask = row["netmask"];
            ip.cidr = row["cidr"];
            ip.isElastic = row["is_elastic"] == "1";
            ip.costPerHour = std::stod(row["cost_per_hour"]);
            ip.allocatedAt = row["allocated_at"];
            ip.associatedAt = row["associated_at"];
            ip.releasedAt = row["released_at"];
            
            // Parse tags
            std::string tagsStr = row["tags"];
            if (!tagsStr.empty()) {
                nlohmann::json tagsJson = nlohmann::json::parse(tagsStr);
                for (auto& [key, value] : tagsJson.items()) {
                    ip.tags[key] = value.get<std::string>();
                }
            }
            
            ipAddresses[ip.id] = ip;
        }
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to load IPs: ") + e.what());
        return false;
    }
}

bool IPManager::savePoolToDatabase(const IPBlock& pool) {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = R"(
            INSERT OR REPLACE INTO ip_pools (
                id, name, cidr, type, provider, region,
                total_addresses, available_addresses,
                allocated_addresses, reserved_addresses,
                excluded_ranges, tags, created_at
            ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        )";
        
        nlohmann::json excludedJson = pool.excludedRanges;
        nlohmann::json tagsJson = pool.tags;
        
        db.execute(sql, std::vector<std::string>{
            pool.id, pool.name, pool.cidr,
            pool.type == IPType::IPv4 ? "ipv4" : "ipv6",
            pool.provider, pool.region,
            std::to_string(pool.totalAddresses), std::to_string(pool.availableAddresses),
            std::to_string(pool.allocatedAddresses), std::to_string(pool.reservedAddresses),
            excludedJson.dump(), tagsJson.dump(),
            pool.createdAt
        });
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to save pool: ") + e.what());
        return false;
    }
}

bool IPManager::loadPoolsFromDatabase() {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = "SELECT * FROM ip_pools ORDER BY created_at DESC";
        auto results = db.query(sql);
        
        for (auto& row : results) {
            IPBlock pool;
            pool.id = row["id"];
            pool.name = row["name"];
            pool.cidr = row["cidr"];
            pool.type = row["type"] == "ipv6" ? IPType::IPv6 : IPType::IPv4;
            pool.provider = row["provider"];
            pool.region = row["region"];
            pool.totalAddresses = std::stoi(row["total_addresses"]);
            pool.availableAddresses = std::stoi(row["available_addresses"]);
            pool.allocatedAddresses = std::stoi(row["allocated_addresses"]);
            pool.reservedAddresses = std::stoi(row["reserved_addresses"]);
            pool.createdAt = row["created_at"];
            
            // Parse excluded ranges
            std::string excludedStr = row["excluded_ranges"];
            if (!excludedStr.empty()) {
                nlohmann::json excludedJson = nlohmann::json::parse(excludedStr);
                for (auto& item : excludedJson) {
                    pool.excludedRanges.push_back(item.get<std::string>());
                }
            }
            
            ipPools[pool.id] = pool;
            poolIPs[pool.id] = std::vector<std::string>();
        }
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("IPManager", std::string("Failed to load pools: ") + e.what());
        return false;
    }
}

} // namespace stratos::ip
