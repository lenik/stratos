#ifndef STRATOS_DOMAIN_CERTIFICATEMANAGER_HPP
#define STRATOS_DOMAIN_CERTIFICATEMANAGER_HPP
namespace stratos::domain {
class CertificateManager {
public:
    static CertificateManager& getInstance();
    bool initialize();
    void shutdown();
};
}
#endif
