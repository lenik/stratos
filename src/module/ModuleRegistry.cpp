#include "stratos/module/ModuleRegistry.hpp"
namespace stratos::module {
ModuleRegistry& ModuleRegistry::getInstance() { static ModuleRegistry i; return i; }
bool ModuleRegistry::initialize() { return true; }
void ModuleRegistry::shutdown() {}
}
