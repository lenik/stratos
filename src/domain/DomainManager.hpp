#ifndef STRATOS_DOMAIN_DOMAINMANAGER_HPP
#define STRATOS_DOMAIN_DOMAINMANAGER_HPP

#include <string>
#include <vector>

namespace stratos::domain {

struct DomainInfo {
    std::string name;
    std::string registrar;
};

class DomainManager {
public:
    static DomainManager& getInstance();
    bool initialize();
    void shutdown();
    std::vector<DomainInfo> listDomains();
    DomainInfo getDomain(const std::string& name);
    bool registerDomain(const std::string& name, const std::string& registrar);
    bool renewDomain(const std::string& name, int years);
    bool deleteDomain(const std::string& name);
};

} // namespace stratos::domain

#endif
