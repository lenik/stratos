#ifndef STRATOS_IP_IPMANAGER_HPP
#define STRATOS_IP_IPMANAGER_HPP

#include "../core/Database.hpp"
#include "../core/EventManager.hpp"
#include "../utils/Utils.hpp"

#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace stratos::ip {

/**
 * @brief IP address types
 */
enum class IPType {
    IPv4 = 0,
    IPv6 = 1
};

/**
 * @brief IP address status
 */
enum class IPStatus {
    AVAILABLE = 0,
    ALLOCATED = 1,
    ASSOCIATED = 2,
    RESERVED = 3,
    RELEASED = 4
};

/**
 * @brief Convert IP status to string
 * @param status IP status
 * @return String representation
 */
std::string ipStatusToString(IPStatus status);

/**
 * @brief Parse IP status from string
 * @param str String representation
 * @return IP status
 */
IPStatus stringToIPStatus(const std::string& str);

/**
 * @brief IP address information
 */
struct IPAddress {
    std::string id;
    std::string address;
    IPType type;
    IPStatus status;
    std::string provider;      // aws, gcp, aliyun, local
    std::string region;
    std::string allocationId;  // Provider's allocation ID
    std::string associatedVmId;
    std::string associatedInstanceId;
    std::string gateway;
    std::string netmask;
    std::string cidr;
    bool isElastic;           // Elastic/Floating IP
    double costPerHour;
    std::string allocatedAt;
    std::string associatedAt;
    std::string releasedAt;
    std::map<std::string, std::string> tags;
};

/**
 * @brief IP pool information
 */
struct IPBlock {
    std::string id;
    std::string name;
    std::string cidr;
    IPType type;
    std::string provider;
    std::string region;
    int totalAddresses;
    int availableAddresses;
    int allocatedAddresses;
    int reservedAddresses;
    std::string parentPoolId;
    std::vector<std::string> excludedRanges;
    std::map<std::string, std::string> tags;
    std::string createdAt;
};

/**
 * @brief IP usage statistics
 */
struct IPUsageStats {
    std::string period;          // YYYY-MM
    int totalAllocated;
    int totalAssociated;
    int totalReleased;
    double totalCost;
    int peakUsage;
    std::string peakDate;
    double averageUtilization;
};

/**
 * @brief IP Manager for Stratos
 * 
 * Handles IP address allocation, association, and tracking
 */
class IPManager {
public:
    /**
     * @brief Get the singleton instance
     * @return IPManager instance
     */
    static IPManager& getInstance();
    
    /**
     * @brief Initialize IP manager
     * @return true if successful
     */
    bool initialize();
    
    /**
     * @brief Shutdown IP manager
     */
    void shutdown();
    
    // IP Allocation
    
    /**
     * @brief Allocate an IP address
     * @param poolId IP pool ID (optional)
     * @param provider Provider name
     * @param region Region
     * @param type IP type (IPv4 or IPv6)
     * @return Allocated IP address
     */
    std::string allocateIP(const std::string& poolId = "",
                          const std::string& provider = "",
                          const std::string& region = "",
                          IPType type = IPType::IPv4);
    
    /**
     * @brief Allocate a specific IP address
     * @param address IP address to allocate
     * @param poolId IP pool ID
     * @return true if successful
     */
    bool allocateSpecificIP(const std::string& address,
                           const std::string& poolId = "");
    
    /**
     * @brief Release an IP address
     * @param ipId IP ID or address
     * @param force Force release
     * @return true if successful
     */
    bool releaseIP(const std::string& ipId, bool force = false);
    
    /**
     * @brief Associate IP with a VM
     * @param ipId IP ID or address
     * @param vmId VM ID
     * @return true if successful
     */
    bool associateIP(const std::string& ipId, const std::string& vmId);
    
    /**
     * @brief Disassociate IP from a VM
     * @param ipId IP ID or address
     * @return true if successful
     */
    bool disassociateIP(const std::string& ipId);
    
    /**
     * @brief Reserve an IP address
     * @param ipId IP ID or address
     * @return true if successful
     */
    bool reserveIP(const std::string& ipId);
    
    // IP Information
    
    /**
     * @brief Get IP information
     * @param ipId IP ID or address
     * @return IP information if exists
     */
    std::optional<IPAddress> getIPInfo(const std::string& ipId) const;
    
    /**
     * @brief List all IP addresses
     * @return Vector of IP addresses
     */
    std::vector<IPAddress> listIPs() const;
    
    /**
     * @brief List IPs by status
     * @param status IP status
     * @return Vector of IP addresses
     */
    std::vector<IPAddress> listIPsByStatus(IPStatus status) const;
    
    /**
     * @brief List IPs by provider
     * @param provider Provider name
     * @return Vector of IP addresses
     */
    std::vector<IPAddress> listIPsByProvider(const std::string& provider) const;
    
    /**
     * @brief List IPs by VM
     * @param vmId VM ID
     * @return Vector of IP addresses
     */
    std::vector<IPAddress> listIPsByVM(const std::string& vmId) const;
    
    /**
     * @brief List available IPs
     * @return Vector of available IP addresses
     */
    std::vector<IPAddress> listAvailableIPs() const;
    
    // IP Pools
    
    /**
     * @brief Create an IP pool
     * @param name Pool name
     * @param cidr CIDR notation
     * @param provider Provider name
     * @param region Region
     * @return Pool ID if successful
     */
    std::string createIPPool(const std::string& name,
                            const std::string& cidr,
                            const std::string& provider,
                            const std::string& region);
    
    /**
     * @brief Get IP pool information
     * @param poolId Pool ID
     * @return Pool information if exists
     */
    std::optional<IPBlock> getIPPool(const std::string& poolId) const;
    
    /**
     * @brief List all IP pools
     * @return Vector of IP pools
     */
    std::vector<IPBlock> listIPPools() const;
    
    /**
     * @brief Delete an IP pool
     * @param poolId Pool ID
     * @return true if successful
     */
    bool deleteIPPool(const std::string& poolId);
    
    /**
     * @brief Add excluded range to pool
     * @param poolId Pool ID
     * @param range IP range to exclude
     * @return true if successful
     */
    bool addExcludedRange(const std::string& poolId, const std::string& range);
    
    // Usage Tracking
    
    /**
     * @brief Get IP usage statistics
     * @param period Period (YYYY-MM)
     * @return Usage statistics
     */
    IPUsageStats getUsageStats(const std::string& period) const;
    
    /**
     * @brief Get cost tracking for IP
     * @param ipId IP ID or address
     * @param startDate Start date
     * @param endDate End date
     * @return Total cost
     */
    double getIPCost(const std::string& ipId,
                    const std::string& startDate,
                    const std::string& endDate) const;
    
    /**
     * @brief Get utilization report
     * @param poolId Pool ID
     * @return Utilization percentage
     */
    double getUtilization(const std::string& poolId) const;
    
    /**
     * @brief Generate utilization report
     * @return Map of pool ID to utilization
     */
    std::map<std::string, double> generateUtilizationReport() const;
    
    // Cloud Integration
    
    /**
     * @brief Allocate elastic IP from provider
     * @param provider Provider name
     * @param region Region
     * @return Allocated IP address
     */
    std::string allocateElasticIP(const std::string& provider,
                                 const std::string& region);
    
    /**
     * @brief Release elastic IP to provider
     * @param ipId IP ID
     * @return true if successful
     */
    bool releaseElasticIP(const std::string& ipId);
    
    /**
     * @brief Sync IPs from cloud provider
     * @param provider Provider name
     * @param region Region
     * @return Number of IPs synced
     */
    int syncIPsFromProvider(const std::string& provider,
                           const std::string& region);
    
    /**
     * @brief Refresh IP status from provider
     * @param ipId IP ID
     * @return true if successful
     */
    bool refreshIPStatus(const std::string& ipId);
    
    /**
     * @brief Check if IP is in CIDR range (public static utility)
     * @param ip IP address
     * @param cidr CIDR notation
     * @return true if IP is in range
     */
    static bool isIPInCIDR(const std::string& ip, const std::string& cidr);
    
    /**
     * @brief Parse CIDR notation (public static utility)
     * @param cidr CIDR notation
     * @param network Output: network address
     * @param netmask Output: netmask
     * @param broadcast Output: broadcast address
     * @param totalHosts Output: total usable hosts
     * @return true if successful
     */
    static bool parseCIDR(const std::string& cidr,
                         std::string& network,
                         std::string& netmask,
                         std::string& broadcast,
                         int& totalHosts);
    
private:
    IPManager() = default;
    ~IPManager();
    
    // Non-copyable
    IPManager(const IPManager&) = delete;
    IPManager& operator=(const IPManager&) = delete;
    
    mutable std::mutex mutex;
    
    std::map<std::string, IPAddress> ipAddresses;
    std::map<std::string, IPBlock> ipPools;
    std::map<std::string, std::vector<std::string>> poolIPs; // poolId -> IP IDs
    std::map<std::string, std::vector<std::string>> vmIPs;                // vmId -> vector of IP IDs
    
    /**
     * @brief Generate unique IP ID
     * @return Unique IP ID
     */
    static std::string generateIPId();
    
    /**
     * @brief Validate IP address
     * @param address IP address
     * @param type Expected type
     * @return true if valid
     */
    static bool validateIPAddress(const std::string& address, IPType type = IPType::IPv4);
    
    /**
     * @brief Detect IP type
     * @param address IP address
     * @return IP type
     */
    static IPType detectIPType(const std::string& address);
    
    /**
     * @brief Save IP to database
     * @param ip IP address info
     * @return true if successful
     */
    bool saveIPToDatabase(const IPAddress& ip);
    
    /**
     * @brief Load IPs from database
     * @return true if successful
     */
    bool loadIPsFromDatabase();
    
    /**
     * @brief Save IP pool to database
     * @param pool IP pool info
     * @return true if successful
     */
    bool savePoolToDatabase(const IPBlock& pool);
    
    /**
     * @brief Load IP pools from database
     * @return true if successful
     */
    bool loadPoolsFromDatabase();
};

} // namespace stratos::ip

#endif // STRATOS_IP_IPMANAGER_HPP
