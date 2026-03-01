#include "stratos/ip/IPManager.hpp"
namespace stratos::ip {
IPManager& IPManager::getInstance() { static IPManager i; return i; }
bool IPManager::initialize() { return true; }
void IPManager::shutdown() {}
}
