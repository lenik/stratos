#ifndef STRATOS_DOMAIN_DNSMANAGER_HPP
#define STRATOS_DOMAIN_DNSMANAGER_HPP

#include "DomainRegistrar.hpp"
#include "../core/Database.hpp"
#include "../core/EventManager.hpp"

#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace stratos::domain {

/**
 * @brief DNS Manager for managing DNS records and zones
 */
class DNSManager {
public:
    static DNSManager& getInstance();
    
    bool initialize();
    void shutdown();
    
    // DNS Record Management
    std::vector<DNSRecord> getRecords(const std::string& domain);
    std::optional<DNSRecord> getRecord(const std::string& recordId);
    bool addRecord(const DNSRecord& record);
    bool updateRecord(const DNSRecord& record);
    bool deleteRecord(const std::string& recordId);
    
    // DNS Zone Management
    bool importZone(const std::string& domain, const std::string& zoneFile);
    std::string exportZone(const std::string& domain);
    
    // DNS Validation
    bool validateRecord(const DNSRecord& record);
    std::vector<std::string> checkPropagation(const std::string& domain,
                                              const std::string& recordType = "A");
    
    // DNS Query
    std::string resolve(const std::string& domain, const std::string& type = "A");
    
private:
    DNSManager() = default;
    ~DNSManager() = default;
    
    mutable std::mutex mutex;
    std::map<std::string, std::vector<DNSRecord>> dnsCache;
    
    bool saveRecordToDatabase(const DNSRecord& record);
    bool loadRecordsFromDatabase();
};

} // namespace stratos::domain

#endif // STRATOS_DOMAIN_DNSMANAGER_HPP
