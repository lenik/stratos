#include "stratos/ip/IPPool.hpp"
namespace stratos::ip {
IPPool& IPPool::getInstance() { static IPPool i; return i; }
bool IPPool::initialize() { return true; }
void IPPool::shutdown() {}
}
