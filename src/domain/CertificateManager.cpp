#include "stratos/domain/CertificateManager.hpp"
namespace stratos::domain {
CertificateManager& CertificateManager::getInstance() { static CertificateManager i; return i; }
bool CertificateManager::initialize() { return true; }
void CertificateManager::shutdown() {}
}
