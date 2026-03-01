#include "stratos/module/ScriptRunner.hpp"
namespace stratos::module {
ScriptRunner& ScriptRunner::getInstance() { static ScriptRunner i; return i; }
bool ScriptRunner::initialize() { return true; }
void ScriptRunner::shutdown() {}
}
