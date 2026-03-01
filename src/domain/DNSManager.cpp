#include "DNSManager.hpp"
#include "../core/Logger.hpp"
#include "../utils/Utils.hpp"

#include <algorithm>
#include <regex>

namespace stratos::domain {

DNSManager& DNSManager::getInstance() {
    static DNSManager instance;
    return instance;
}

bool DNSManager::initialize() {
    LOG_INFO("DNSManager", "Initializing DNS Manager...");
    loadRecordsFromDatabase();
    LOG_INFO("DNSManager", "DNS Manager initialized");
    return true;
}

void DNSManager::shutdown() {
    std::lock_guard<std::mutex> lock(mutex);
    dnsCache.clear();
    LOG_INFO("DNSManager", "DNS Manager shutdown");
}

std::vector<DNSRecord> DNSManager::getRecords(const std::string& domain) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = dnsCache.find(domain);
    if (it != dnsCache.end()) {
        return it->second;
    }
    
    return {};
}

std::optional<DNSRecord> DNSManager::getRecord(const std::string& recordId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    for (const auto& [domain, records] : dnsCache) {
        for (const auto& record : records) {
            if (record.id == recordId) {
                return record;
            }
        }
    }
    
    return std::nullopt;
}

bool DNSManager::addRecord(const DNSRecord& record) {
    std::lock_guard<std::mutex> lock(mutex);
    
    if (!validateRecord(record)) {
        LOG_ERROR("DNSManager", "Invalid DNS record");
        return false;
    }
    
    dnsCache[record.domain].push_back(record);
    saveRecordToDatabase(record);
    
    LOG_INFO("DNSManager", "Added DNS record: " + record.type + " " + 
            record.name + " -> " + record.value);
    
    core::EventManager::getInstance().dispatch("dns.record_added", {
        {"domain", record.domain},
        {"type", record.type},
        {"name", record.name}
    });
    
    return true;
}

bool DNSManager::updateRecord(const DNSRecord& record) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = dnsCache.find(record.domain);
    if (it == dnsCache.end()) {
        return false;
    }
    
    for (auto& existing : it->second) {
        if (existing.id == record.id) {
            existing = record;
            saveRecordToDatabase(record);
            return true;
        }
    }
    
    return false;
}

bool DNSManager::deleteRecord(const std::string& recordId) {
    std::lock_guard<std::mutex> lock(mutex);
    
    for (auto& [domain, records] : dnsCache) {
        auto it = std::find_if(records.begin(), records.end(),
            [&recordId](const DNSRecord& r) { return r.id == recordId; });
        
        if (it != records.end()) {
            std::string domainName = domain;
            std::string recordType = it->type;
            records.erase(it);
            
            LOG_INFO("DNSManager", "Deleted DNS record: " + recordId);
            
            core::EventManager::getInstance().dispatch("dns.record_deleted", {
                {"domain", domainName},
                {"type", recordType},
                {"record_id", recordId}
            });
            
            return true;
        }
    }
    
    return false;
}

bool DNSManager::validateRecord(const DNSRecord& record) {
    // Validate record type
    static const std::vector<std::string> validTypes = {
        "A", "AAAA", "CNAME", "MX", "TXT", "NS", "SOA", "PTR", "SRV"
    };
    
    if (std::find(validTypes.begin(), validTypes.end(), record.type) == validTypes.end()) {
        LOG_ERROR("DNSManager", "Invalid record type: " + record.type);
        return false;
    }
    
    // Validate TTL (300-86400 seconds)
    if (record.ttl < 300 || record.ttl > 86400) {
        LOG_ERROR("DNSManager", "Invalid TTL: " + std::to_string(record.ttl));
        return false;
    }
    
    // Validate value based on type
    if (record.type == "A") {
        std::regex ipv4Regex(R"(^(\d{1,3}\.){3}\d{1,3}$)");
        if (!std::regex_match(record.value, ipv4Regex)) {
            LOG_ERROR("DNSManager", "Invalid IPv4 address: " + record.value);
            return false;
        }
    } else if (record.type == "AAAA") {
        // Simple IPv6 validation
        if (record.value.find(':') == std::string::npos) {
            LOG_ERROR("DNSManager", "Invalid IPv6 address");
            return false;
        }
    } else if (record.type == "MX" || record.type == "CNAME") {
        if (record.value.empty()) {
            LOG_ERROR("DNSManager", "Record value cannot be empty");
            return false;
        }
    }
    
    return true;
}

std::vector<std::string> DNSManager::checkPropagation(const std::string& domain,
                                                     const std::string& recordType) {
    std::vector<std::string> results;
    
    LOG_INFO("DNSManager", "Checking DNS propagation for " + domain);
    
    // In production, this would query multiple DNS servers worldwide
    // For now, return mock results
    results.push_back("8.8.8.8: Propagated");
    results.push_back("1.1.1.1: Propagated");
    results.push_back("208.67.222.222: Pending");
    
    return results;
}

std::string DNSManager::resolve(const std::string& domain, const std::string& type) {
    (void)type;
    
    // In production, this would perform actual DNS resolution
    // For now, return mock data
    return "192.168.1.1";
}

bool DNSManager::importZone(const std::string& domain, const std::string& zoneFile) {
    LOG_INFO("DNSManager", "Importing zone file for " + domain);
    (void)zoneFile;
    // TODO: Parse zone file format
    return true;
}

std::string DNSManager::exportZone(const std::string& domain) {
    LOG_INFO("DNSManager", "Exporting zone for " + domain);
    
    std::string zoneFile = "; Zone file for " + domain + "\n";
    zoneFile += "$TTL 3600\n";
    zoneFile += domain + ". IN SOA ns1." + domain + ". admin." + domain + ". (\n";
    zoneFile += "  2024010101 ; Serial\n";
    zoneFile += "  3600       ; Refresh\n";
    zoneFile += "  1800       ; Retry\n";
    zoneFile += "  604800     ; Expire\n";
    zoneFile += "  86400      ; Minimum TTL\n";
    zoneFile += ")\n";
    
    auto records = getRecords(domain);
    for (const auto& record : records) {
        zoneFile += record.name + " " + std::to_string(record.ttl) + 
                   " IN " + record.type + " " + record.value + "\n";
    }
    
    return zoneFile;
}

bool DNSManager::saveRecordToDatabase(const DNSRecord& record) {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = R"(
            INSERT OR REPLACE INTO dns_records (
                domain_id, type, name, value, ttl, priority
            ) VALUES (?, ?, ?, ?, ?, ?)
        )";
        
        // Get domain ID first (simplified)
        db.execute(sql, std::vector<std::string>{
            "1", // domain_id - would lookup actual ID
            record.type,
            record.name,
            record.value,
            std::to_string(record.ttl),
            std::to_string(record.priority)
        });
        
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("DNSManager", std::string("Failed to save DNS record: ") + e.what());
        return false;
    }
}

bool DNSManager::loadRecordsFromDatabase() {
    try {
        auto& db = core::Database::getInstance();
        
        std::string sql = "SELECT * FROM dns_records";
        auto results = db.query(sql);
        
        for (auto& row : results) {
            DNSRecord record;
            record.id = row["id"];
            record.domain = "example.com"; // Would get from domain_id
            record.type = row["type"];
            record.name = row["name"];
            record.value = row["value"];
            record.ttl = std::stoi(row["ttl"]);
            record.priority = std::stoi(row["priority"]);
            
            dnsCache[record.domain].push_back(record);
        }
        
        LOG_INFO("DNSManager", "Loaded " + std::to_string(results.size()) + " DNS records");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("DNSManager", std::string("Failed to load DNS records: ") + e.what());
        return false;
    }
}

} // namespace stratos::domain
