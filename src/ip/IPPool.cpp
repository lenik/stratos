#include "IPPool.hpp"
#include "../core/Logger.hpp"

namespace stratos::ip {

IPPool& IPPool::getInstance() {
    static IPPool instance;
    return instance;
}

bool IPPool::initialize() {
    LOG_INFO("IPPool", "IP Pool manager initialized");
    return true;
}

void IPPool::shutdown() {
    LOG_INFO("IPPool", "IP Pool manager shutdown");
}

std::string IPPool::createPool(const std::string& name,
                               const std::string& cidr,
                               const std::string& provider,
                               const std::string& region) {
    return IPManager::getInstance().createIPPool(name, cidr, provider, region);
}

std::string IPPool::getNextAvailable(const std::string& poolId) {
    return IPManager::getInstance().allocateIP(poolId);
}

bool IPPool::releaseToPool(const std::string& poolId, const std::string& ipAddress) {
    // Find IP by address
    auto ipInfo = IPManager::getInstance().getIPInfo(ipAddress);
    if (!ipInfo.has_value()) {
        LOG_ERROR("IPPool", "IP not found: " + ipAddress);
        return false;
    }
    
    return IPManager::getInstance().releaseIP(ipAddress);
}

double IPPool::getUtilization(const std::string& poolId) const {
    return IPManager::getInstance().getUtilization(poolId);
}

bool IPPool::isIPInPool(const std::string& poolId, const std::string& ipAddress) const {
    auto pool = IPManager::getInstance().getIPPool(poolId);
    if (!pool.has_value()) {
        return false;
    }
    
    // Check if IP is in CIDR range
    return IPManager::isIPInCIDR(ipAddress, pool->cidr);
}

} // namespace stratos::ip
