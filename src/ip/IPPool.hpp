#ifndef STRATOS_IP_IPPOOL_HPP
#define STRATOS_IP_IPPOOL_HPP

#include "IPManager.hpp"
#include <string>
#include <vector>

namespace stratos::ip {

/**
 * @brief IP Pool helper class for managing IP address ranges
 */
class IPPool {
public:
    /**
     * @brief Get the singleton instance
     * @return IPPool instance
     */
    static IPPool& getInstance();
    
    /**
     * @brief Initialize IP pool manager
     * @return true if successful
     */
    bool initialize();
    
    /**
     * @brief Shutdown IP pool manager
     */
    void shutdown();
    
    /**
     * @brief Create a new IP pool from CIDR
     * @param name Pool name
     * @param cidr CIDR notation
     * @param provider Provider name
     * @param region Region
     * @return Pool ID
     */
    std::string createPool(const std::string& name,
                          const std::string& cidr,
                          const std::string& provider,
                          const std::string& region);
    
    /**
     * @brief Get next available IP from pool
     * @param poolId Pool ID
     * @return IP address or empty string
     */
    std::string getNextAvailable(const std::string& poolId);
    
    /**
     * @brief Release IP back to pool
     * @param poolId Pool ID
     * @param ipAddress IP address to release
     * @return true if successful
     */
    bool releaseToPool(const std::string& poolId, const std::string& ipAddress);
    
    /**
     * @brief Get pool utilization
     * @param poolId Pool ID
     * @return Utilization percentage (0-100)
     */
    double getUtilization(const std::string& poolId) const;
    
    /**
     * @brief Check if IP is in pool
     * @param poolId Pool ID
     * @param ipAddress IP address
     * @return true if IP is in pool
     */
    bool isIPInPool(const std::string& poolId, const std::string& ipAddress) const;
    
private:
    IPPool() = default;
    ~IPPool() = default;
    
    IPPool(const IPPool&) = delete;
    IPPool& operator=(const IPPool&) = delete;
};

} // namespace stratos::ip

#endif // STRATOS_IP_IPPOOL_HPP
