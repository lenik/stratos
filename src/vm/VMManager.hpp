#ifndef STRATOS_VM_VMMANAGER_HPP
#define STRATOS_VM_VMMANAGER_HPP
namespace stratos::vm {
class VMManager {
public:
    static VMManager& getInstance();
    bool initialize();
    void shutdown();
};
}
#endif
