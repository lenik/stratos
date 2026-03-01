#ifndef STRATOS_DOMAIN_EXPIRATIONMONITOR_HPP
#define STRATOS_DOMAIN_EXPIRATIONMONITOR_HPP
namespace stratos::domain {
class ExpirationMonitor {
public:
    static ExpirationMonitor& getInstance();
    bool initialize();
    void shutdown();
};
}
#endif
