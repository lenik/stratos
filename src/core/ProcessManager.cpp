#include "stratos/core/ProcessManager.hpp"
#include "stratos/core/Logger.hpp"
#include <cstdlib>
#include <sys/wait.h>
#include <unistd.h>

namespace stratos::core {

ProcessManager& ProcessManager::getInstance() {
    static ProcessManager instance;
    return instance;
}

bool ProcessManager::initialize() {
    LOG_INFO("ProcessManager", "Process manager initialized");
    return true;
}

void ProcessManager::shutdown() {
    LOG_INFO("ProcessManager", "Process manager shutdown");
}

int ProcessManager::spawn(const std::string& command, const std::vector<std::string>& args) {
    pid_t pid = fork();
    
    if (pid == 0) {
        // Child process
        std::vector<char*> argv;
        argv.push_back(const_cast<char*>(command.c_str()));
        for (const auto& arg : args) {
            argv.push_back(const_cast<char*>(arg.c_str()));
        }
        argv.push_back(nullptr);
        
        execvp(command.c_str(), argv.data());
        _exit(1);
    }
    
    return pid;
}

bool ProcessManager::wait(int pid, int timeout) {
    int status;
    waitpid(pid, &status, 0);
    return WIFEXITED(status);
}

bool ProcessManager::kill(int pid, int signal) {
    return ::kill(pid, signal) == 0;
}

} // namespace stratos::core
