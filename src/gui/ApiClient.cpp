#include "stratos/gui/ApiClient.hpp"
#include <curl/curl.h>
#include <sstream>

namespace stratos::gui {

// Callback for curl to write response
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* userp) {
    size_t total = size * nmemb;
    userp->append((char*)contents, total);
    return total;
}

ApiClient::ApiClient(const std::string& baseUrl)
    : baseUrl(baseUrl)
{
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

ApiClient::~ApiClient() {
    curl_global_cleanup();
}

void ApiClient::SetBaseUrl(const std::string& url) {
    baseUrl = url;
}

std::string ApiClient::GetServerUrl() const {
    return baseUrl;
}

nlohmann::json ApiClient::Get(const std::string& endpoint) {
    CURL* curl = curl_easy_init();
    std::string response;
    
    if (curl) {
        std::string url = baseUrl + endpoint;
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        
        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        
        if (res != CURLE_OK) {
            throw std::runtime_error(curl_easy_strerror(res));
        }
    }
    
    return nlohmann::json::parse(response);
}

nlohmann::json ApiClient::Post(const std::string& endpoint, const nlohmann::json& data) {
    CURL* curl = curl_easy_init();
    std::string response;
    
    if (curl) {
        std::string url = baseUrl + endpoint;
        std::string postData = data.is_null() ? "" : data.dump();
        
        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postData.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        
        CURLcode res = curl_easy_perform(curl);
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        
        if (res != CURLE_OK) {
            throw std::runtime_error(curl_easy_strerror(res));
        }
    }
    
    return nlohmann::json::parse(response);
}

nlohmann::json ApiClient::Put(const std::string& endpoint, const nlohmann::json& data) {
    // TODO: Implement PUT request
    return nlohmann::json();
}

nlohmann::json ApiClient::Delete(const std::string& endpoint) {
    // TODO: Implement DELETE request
    return nlohmann::json();
}

// Health & Status
nlohmann::json ApiClient::GetHealth() {
    return Get("/api/v1/health");
}

nlohmann::json ApiClient::GetStatus() {
    return Get("/api/v1/status");
}

// Domains
std::vector<DomainInfo> ApiClient::ListDomains() {
    auto response = Get("/api/v1/domains");
    std::vector<DomainInfo> domains;
    
    if (response.contains("data") && response["data"].contains("domains")) {
        for (const auto& d : response["data"]["domains"]) {
            DomainInfo domain;
            domain.id = d.value("id", 0);
            domain.name = d.value("name", "");
            domain.registrar = d.value("registrar", "");
            domain.registrationDate = d.value("registration_date", "");
            domain.expirationDate = d.value("expiration_date", "");
            domain.status = d.value("status", "");
            domain.autoRenew = d.value("auto_renew", false);
            domains.push_back(domain);
        }
    }
    
    return domains;
}

DomainInfo ApiClient::GetDomain(int id) {
    // TODO: Implement
    return DomainInfo();
}

bool ApiClient::RegisterDomain(const std::string& name, const std::string& registrar) {
    nlohmann::json data;
    data["name"] = name;
    data["registrar"] = registrar;
    
    auto response = Post("/api/v1/domains", data);
    return response.value("success", false);
}

bool ApiClient::RenewDomain(int id, int years) {
    // TODO: Implement
    return false;
}

bool ApiClient::DeleteDomain(int id) {
    // TODO: Implement
    return false;
}

// Certificates
std::vector<CertificateInfo> ApiClient::ListCertificates() {
    auto response = Get("/api/v1/certificates");
    std::vector<CertificateInfo> certs;
    
    if (response.contains("data") && response["data"].contains("certificates")) {
        for (const auto& c : response["data"]["certificates"]) {
            CertificateInfo cert;
            cert.id = c.value("id", 0);
            cert.domain = c.value("domain", "");
            cert.issuer = c.value("issuer", "");
            cert.issuedDate = c.value("issued_date", "");
            cert.expirationDate = c.value("expiration_date", "");
            cert.status = c.value("status", "");
            cert.autoRenew = c.value("auto_renew", false);
            certs.push_back(cert);
        }
    }
    
    return certs;
}

bool ApiClient::RequestCertificate(const std::string& domain, const std::string& email) {
    nlohmann::json data;
    data["domain"] = domain;
    data["email"] = email;
    
    auto response = Post("/api/v1/certificates", data);
    return response.value("success", false);
}

bool ApiClient::RenewCertificate(int id) {
    // TODO: Implement
    return false;
}

bool ApiClient::RevokeCertificate(int id) {
    // TODO: Implement
    return false;
}

// VMs
std::vector<VMInstanceInfo> ApiClient::ListVMs() {
    auto response = Get("/api/v1/vms");
    std::vector<VMInstanceInfo> vms;
    
    if (response.contains("data") && response["data"].contains("vms")) {
        for (const auto& v : response["data"]["vms"]) {
            VMInstanceInfo vm;
            vm.id = v.value("id", "");
            vm.provider = v.value("provider", "");
            vm.instanceType = v.value("instance_type", "");
            vm.region = v.value("region", "");
            vm.status = v.value("status", "");
            vm.publicIp = v.value("public_ip", "");
            vm.privateIp = v.value("private_ip", "");
            vms.push_back(vm);
        }
    }
    
    return vms;
}

VMInstanceInfo ApiClient::GetVM(const std::string& id) {
    // TODO: Implement
    return VMInstanceInfo();
}

bool ApiClient::CreateVM(const std::string& provider, const std::string& instanceType,
                         const std::string& region) {
    nlohmann::json data;
    data["provider"] = provider;
    data["instance_type"] = instanceType;
    data["region"] = region;
    
    auto response = Post("/api/v1/vms", data);
    return response.value("success", false);
}

bool ApiClient::StartVM(const std::string& id) {
    // TODO: Implement
    return false;
}

bool ApiClient::StopVM(const std::string& id) {
    // TODO: Implement
    return false;
}

bool ApiClient::RestartVM(const std::string& id) {
    // TODO: Implement
    return false;
}

bool ApiClient::DeleteVM(const std::string& id) {
    // TODO: Implement
    return false;
}

// Modules
std::vector<ModuleInfo> ApiClient::ListModules() {
    auto response = Get("/api/v1/modules");
    std::vector<ModuleInfo> modules;
    
    if (response.contains("data") && response["data"].contains("modules")) {
        for (const auto& m : response["data"]["modules"]) {
            ModuleInfo module;
            module.name = m.value("name", "");
            module.version = m.value("version", "");
            module.enabled = m.value("enabled", false);
            module.status = m.value("status", "");
            module.health = m.value("health", "");
            modules.push_back(module);
        }
    }
    
    return modules;
}

ModuleInfo ApiClient::GetModule(const std::string& name) {
    // TODO: Implement
    return ModuleInfo();
}

bool ApiClient::InstallModule(const std::string& name) {
    // TODO: Implement
    return false;
}

bool ApiClient::UninstallModule(const std::string& name) {
    // TODO: Implement
    return false;
}

bool ApiClient::StartModule(const std::string& name) {
    // TODO: Implement
    return false;
}

bool ApiClient::StopModule(const std::string& name) {
    // TODO: Implement
    return false;
}

bool ApiClient::RestartModule(const std::string& name) {
    // TODO: Implement
    return false;
}

bool ApiClient::ConfigureModule(const std::string& name, const nlohmann::json& config) {
    // TODO: Implement
    return false;
}

// IP Addresses
std::vector<IPAddressInfo> ApiClient::ListIPs() {
    // TODO: Implement
    return std::vector<IPAddressInfo>();
}

bool ApiClient::AllocateIP(const std::string& provider, const std::string& region) {
    // TODO: Implement
    return false;
}

bool ApiClient::AssociateIP(const std::string& allocationId, const std::string& instanceId) {
    // TODO: Implement
    return false;
}

bool ApiClient::ReleaseIP(const std::string& allocationId) {
    // TODO: Implement
    return false;
}

} // namespace stratos::gui
