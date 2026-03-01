#ifndef STRATOS_MODULE_MODULEMANAGER_HPP
#define STRATOS_MODULE_MODULEMANAGER_HPP
namespace stratos::module {
class ModuleManager {
public:
    static ModuleManager& getInstance();
    bool initialize();
    void shutdown();
};
}
#endif
