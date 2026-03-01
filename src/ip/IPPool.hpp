#ifndef STRATOS_IP_IPPOOL_HPP
#define STRATOS_IP_IPPOOL_HPP
namespace stratos::ip {
class IPPool {
public:
    static IPPool& getInstance();
    bool initialize();
    void shutdown();
};
}
#endif
