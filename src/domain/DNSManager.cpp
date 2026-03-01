#include "stratos/domain/DNSManager.hpp"
namespace stratos::domain {
DNSManager& DNSManager::getInstance() { static DNSManager i; return i; }
bool DNSManager::initialize() { return true; }
void DNSManager::shutdown() {}
}
