#ifndef STRATOS_MODULE_MODULEREGISTRY_HPP
#define STRATOS_MODULE_MODULEREGISTRY_HPP
namespace stratos::module {
class ModuleRegistry {
public:
    static ModuleRegistry& getInstance();
    bool initialize();
    void shutdown();
};
}
#endif
