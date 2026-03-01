#include "stratos/domain/ExpirationMonitor.hpp"
namespace stratos::domain {
ExpirationMonitor& ExpirationMonitor::getInstance() { static ExpirationMonitor i; return i; }
bool ExpirationMonitor::initialize() { return true; }
void ExpirationMonitor::shutdown() {}
}
