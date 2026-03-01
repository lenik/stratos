#ifndef STRATOS_IP_IPMANAGER_HPP
#define STRATOS_IP_IPMANAGER_HPP
namespace stratos::ip {
class IPManager {
public:
    static IPManager& getInstance();
    bool initialize();
    void shutdown();
};
}
#endif
