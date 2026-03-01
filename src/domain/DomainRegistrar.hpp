#ifndef STRATOS_DOMAIN_DOMAINREGISTRAR_HPP
#define STRATOS_DOMAIN_DOMAINREGISTRAR_HPP

#include <string>
#include <vector>
#include <map>
#include <memory>

namespace stratos::domain {

/**
 * @brief Domain information structure
 */
struct DomainInfo {
    std::string name;
    std::string registrar;
    std::string registrantId;
    std::string registrationDate;
    std::string expirationDate;
    bool autoRenew;
    std::string status;
    std::vector<std::string> nameservers;
    std::map<std::string, std::string> contacts;
};

/**
 * @brief DNS Record structure
 */
struct DNSRecord {
    std::string id;
    std::string domain;
    std::string type;  // A, AAAA, CNAME, MX, TXT, NS, SOA
    std::string name;
    std::string value;
    int ttl;
    int priority;
};

/**
 * @brief Domain Registrar interface
 */
class DomainRegistrar {
public:
    virtual ~DomainRegistrar();
    
    /**
     * @brief Get registrar name
     */
    virtual std::string getName() const = 0;
    
    /**
     * @brief Initialize registrar with credentials
     */
    virtual bool initialize(const std::map<std::string, std::string>& config) = 0;
    
    /**
     * @brief Test API connection
     */
    virtual bool testConnection() = 0;
    
    /**
     * @brief List all domains
     */
    virtual std::vector<DomainInfo> listDomains() = 0;
    
    /**
     * @brief Get domain details
     */
    virtual DomainInfo getDomain(const std::string& domainName) = 0;
    
    /**
     * @brief Register a new domain
     */
    virtual bool registerDomain(const std::string& domainName, int years = 1) = 0;
    
    /**
     * @brief Renew a domain
     */
    virtual bool renewDomain(const std::string& domainName, int years = 1) = 0;
    
    /**
     * @brief Delete a domain
     */
    virtual bool deleteDomain(const std::string& domainName) = 0;
    
    /**
     * @brief Get DNS records for a domain
     */
    virtual std::vector<DNSRecord> getDNSRecords(const std::string& domainName) = 0;
    
    /**
     * @brief Add a DNS record
     */
    virtual bool addDNSRecord(const DNSRecord& record) = 0;
    
    /**
     * @brief Update a DNS record
     */
    virtual bool updateDNSRecord(const DNSRecord& record) = 0;
    
    /**
     * @brief Delete a DNS record
     */
    virtual bool deleteDNSRecord(const std::string& recordId) = 0;
    
    /**
     * @brief Update nameservers
     */
    virtual bool updateNameservers(const std::string& domainName, 
                                   const std::vector<std::string>& nameservers) = 0;
    
    /**
     * @brief Get domain lock status
     */
    virtual bool isLocked(const std::string& domainName) = 0;
    
    /**
     * @brief Lock/unlock domain
     */
    virtual bool setLock(const std::string& domainName, bool locked) = 0;
};

/**
 * @brief Namecheap registrar adapter
 */
class NamecheapAdapter : public DomainRegistrar {
public:
    std::string getName() const override { return "namecheap"; }
    bool initialize(const std::map<std::string, std::string>& config) override;
    bool testConnection() override;
    std::vector<DomainInfo> listDomains() override;
    DomainInfo getDomain(const std::string& domainName) override;
    bool registerDomain(const std::string& domainName, int years) override;
    bool renewDomain(const std::string& domainName, int years) override;
    bool deleteDomain(const std::string& domainName) override;
    std::vector<DNSRecord> getDNSRecords(const std::string& domainName) override;
    bool addDNSRecord(const DNSRecord& record) override;
    bool updateDNSRecord(const DNSRecord& record) override;
    bool deleteDNSRecord(const std::string& recordId) override;
    bool updateNameservers(const std::string& domainName, 
                          const std::vector<std::string>& nameservers) override;
    bool isLocked(const std::string& domainName) override;
    bool setLock(const std::string& domainName, bool locked) override;
    
private:
    std::string apiKey;
    std::string username;
    std::string clientIp;
    bool initialized = false;
    
    std::string makeApiCall(const std::string& command,
                           const std::map<std::string, std::string>& params) const;
};

/**
 * @brief GoDaddy registrar adapter
 */
class GoDaddyAdapter : public DomainRegistrar {
public:
    std::string getName() const override { return "godaddy"; }
    bool initialize(const std::map<std::string, std::string>& config) override;
    bool testConnection() override;
    std::vector<DomainInfo> listDomains() override;
    DomainInfo getDomain(const std::string& domainName) override;
    bool registerDomain(const std::string& domainName, int years) override;
    bool renewDomain(const std::string& domainName, int years) override;
    bool deleteDomain(const std::string& domainName) override;
    std::vector<DNSRecord> getDNSRecords(const std::string& domainName) override;
    bool addDNSRecord(const DNSRecord& record) override;
    bool updateDNSRecord(const DNSRecord& record) override;
    bool deleteDNSRecord(const std::string& recordId) override;
    bool updateNameservers(const std::string& domainName,
                          const std::vector<std::string>& nameservers) override;
    bool isLocked(const std::string& domainName) override;
    bool setLock(const std::string& domainName, bool locked) override;
    
private:
    std::string apiKey;
    std::string apiSecret;
    bool initialized = false;
    
    std::string makeApiCall(const std::string& endpoint,
                           const std::string& method = "GET",
                           const std::string& body = "") const;
};

/**
 * @brief Registrar factory
 */
class RegistrarFactory {
public:
    static std::unique_ptr<DomainRegistrar> createRegistrar(const std::string& name);
    static std::vector<std::string> getAvailableRegistrars();
};

} // namespace stratos::domain

#endif // STRATOS_DOMAIN_DOMAINREGISTRAR_HPP
