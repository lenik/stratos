#ifndef STRATOS_CORE_PROCESSMANAGER_HPP
#define STRATOS_CORE_PROCESSMANAGER_HPP

#include <string>
#include <vector>

namespace stratos::core {

class ProcessManager {
public:
    static ProcessManager& getInstance();
    
    bool initialize();
    void shutdown();
    
    int spawn(const std::string& command, const std::vector<std::string>& args = {});
    bool wait(int pid, int timeout = 0);
    bool kill(int pid, int signal = 15);
    
private:
    ProcessManager() = default;
    ~ProcessManager() = default;
    
    ProcessManager(const ProcessManager&) = delete;
    ProcessManager& operator=(const ProcessManager&) = delete;
};

} // namespace stratos::core

#endif // STRATOS_CORE_PROCESSMANAGER_HPP
