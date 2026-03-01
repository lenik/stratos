#ifndef STRATOS_SECURITY_CERTIFICATEMANAGER_HPP
#define STRATOS_SECURITY_CERTIFICATEMANAGER_HPP

#include <string>

namespace stratos::security {

class CertificateManager {
public:
    static CertificateManager& getInstance();
    
    bool initialize();
    void shutdown();
    
    bool loadCertificate(const std::string& path);
    bool validateCertificate(const std::string& certPath);
    std::string getExpirationDate(const std::string& certPath);
    
private:
    CertificateManager() = default;
    ~CertificateManager() = default;
    
    CertificateManager(const CertificateManager&) = delete;
    CertificateManager& operator=(const CertificateManager&) = delete;
};

} // namespace stratos::security

#endif // STRATOS_SECURITY_CERTIFICATEMANAGER_HPP
