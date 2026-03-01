#ifndef STRATOS_MODULE_SCRI PTRUNNER_HPP
#define STRATOS_MODULE_SCRI PTRUNNER_HPP
namespace stratos::module {
class ScriptRunner {
public:
    static ScriptRunner& getInstance();
    bool initialize();
    void shutdown();
};
}
#endif
