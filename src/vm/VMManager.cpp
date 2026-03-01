#include "stratos/vm/VMManager.hpp"
namespace stratos::vm {
VMManager& VMManager::getInstance() { static VMManager i; return i; }
bool VMManager::initialize() { return true; }
void VMManager::shutdown() {}
}
