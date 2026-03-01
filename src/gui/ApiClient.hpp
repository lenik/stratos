#ifndef STRATOS_GUI_APICLIENT_HPP
#define STRATOS_GUI_APICLIENT_HPP

#include <nlohmann/json.hpp>

#include <wx/string.h>

#include <map>
#include <string>
#include <vector>

namespace stratos::gui {

/**
 * @brief Domain information structure
 */
struct DomainInfo {
    int id;
    std::string name;
    std::string registrar;
    std::string registrationDate;
    std::string expirationDate;
    std::string status;
    bool autoRenew;
};

/**
 * @brief Certificate information structure
 */
struct CertificateInfo {
    int id;
    std::string domain;
    std::string issuer;
    std::string issuedDate;
    std::string expirationDate;
    std::string status;
    bool autoRenew;
};

/**
 * @brief VM instance information structure
 */
struct VMInstanceInfo {
    std::string id;
    std::string provider;
    std::string instanceType;
    std::string region;
    std::string status;
    std::string publicIp;
    std::string privateIp;
};

/**
 * @brief Module information structure
 */
struct ModuleInfo {
    std::string name;
    std::string version;
    bool enabled;
    std::string status;
    std::string health;
};

/**
 * @brief IP address information structure
 */
struct IPAddressInfo {
    int id;
    std::string provider;
    std::string ipAddress;
    std::string allocationId;
    std::string associatedInstance;
    std::string region;
    std::string status;
};

/**
 * @brief REST API client for GUI
 */
class ApiClient {
public:
    ApiClient(const std::string& baseUrl = "http://localhost:8080");
    ~ApiClient();
    
    // Configuration
    void SetBaseUrl(const std::string& url);
    std::string GetServerUrl() const;
    
    // Health & Status
    nlohmann::json GetHealth();
    nlohmann::json GetStatus();
    
    // Domains
    std::vector<DomainInfo> ListDomains();
    DomainInfo GetDomain(int id);
    bool RegisterDomain(const std::string& name, const std::string& registrar);
    bool RenewDomain(int id, int years);
    bool DeleteDomain(int id);
    
    // Certificates
    std::vector<CertificateInfo> ListCertificates();
    bool RequestCertificate(const std::string& domain, const std::string& email);
    bool RenewCertificate(int id);
    bool RevokeCertificate(int id);
    
    // VMs
    std::vector<VMInstanceInfo> ListVMs();
    VMInstanceInfo GetVM(const std::string& id);
    bool CreateVM(const std::string& provider, const std::string& instanceType,
                  const std::string& region);
    bool StartVM(const std::string& id);
    bool StopVM(const std::string& id);
    bool RestartVM(const std::string& id);
    bool DeleteVM(const std::string& id);
    
    // Modules
    std::vector<ModuleInfo> ListModules();
    ModuleInfo GetModule(const std::string& name);
    bool InstallModule(const std::string& name);
    bool UninstallModule(const std::string& name);
    bool StartModule(const std::string& name);
    bool StopModule(const std::string& name);
    bool RestartModule(const std::string& name);
    bool ConfigureModule(const std::string& name, const nlohmann::json& config);
    
    // IP Addresses
    std::vector<IPAddressInfo> ListIPs();
    bool AllocateIP(const std::string& provider, const std::string& region);
    bool AssociateIP(const std::string& allocationId, const std::string& instanceId);
    bool ReleaseIP(const std::string& allocationId);
    
private:
    std::string baseUrl;
    
    /**
     * @brief Make HTTP GET request
     * @param endpoint API endpoint
     * @return JSON response
     */
    nlohmann::json Get(const std::string& endpoint);
    
    /**
     * @brief Make HTTP POST request
     * @param endpoint API endpoint
     * @param data Request body
     * @return JSON response
     */
    nlohmann::json Post(const std::string& endpoint, const nlohmann::json& data = nullptr);
    
    /**
     * @brief Make HTTP PUT request
     * @param endpoint API endpoint
     * @param data Request body
     * @return JSON response
     */
    nlohmann::json Put(const std::string& endpoint, const nlohmann::json& data = nullptr);
    
    /**
     * @brief Make HTTP DELETE request
     * @param endpoint API endpoint
     * @return JSON response
     */
    nlohmann::json Delete(const std::string& endpoint);
};

} // namespace stratos::gui

#endif // STRATOS_GUI_APICLIENT_HPP
