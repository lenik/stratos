#ifndef STRATOS_VM_VMSTATE_HPP
#define STRATOS_VM_VMSTATE_HPP
#include <string>

namespace stratos::vm {
enum class VMState { STOPPED, RUNNING, PAUSED };
std::string vmStateToString(VMState state);
}
#endif
