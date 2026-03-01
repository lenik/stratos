#ifndef STRATOS_DOMAIN_DOMAINREGISTRAR_HPP
#define STRATOS_DOMAIN_DOMAINREGISTRAR_HPP
#include <string>
#include <vector>

namespace stratos::domain {
class DomainRegistrar {
public:
    virtual ~DomainRegistrar();
    virtual std::vector<std::string> listDomains() = 0;
};
}
#endif
