#include "stratos/module/ModuleManager.hpp"
namespace stratos::module {
ModuleManager& ModuleManager::getInstance() { static ModuleManager i; return i; }
bool ModuleManager::initialize() { return true; }
void ModuleManager::shutdown() {}
}
