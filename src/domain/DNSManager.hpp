#ifndef STRATOS_DOMAIN_DNSMANAGER_HPP
#define STRATOS_DOMAIN_DNSMANAGER_HPP
namespace stratos::domain {
class DNSManager {
public:
    static DNSManager& getInstance();
    bool initialize();
    void shutdown();
};
}
#endif
