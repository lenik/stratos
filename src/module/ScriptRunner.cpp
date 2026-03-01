#include "ScriptRunner.hpp"
#include "../core/Logger.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <sstream>
#include <stdexcept>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>

namespace stratos::module {

ScriptRunner& ScriptRunner::getInstance() {
    static ScriptRunner instance;
    return instance;
}

bool ScriptRunner::initialize() {
    LOG_INFO("ScriptRunner", "Script Runner initialized");
    return true;
}

void ScriptRunner::shutdown() {
    LOG_INFO("ScriptRunner", "Script Runner shutdown");
}

bool ScriptRunner::isExecutable(const std::string& path) const {
    return access(path.c_str(), X_OK) == 0;
}

ScriptResult ScriptRunner::execute(const std::string& path,
                                   const std::vector<std::string>& args,
                                   int timeout) {
    return executeWithEnv(path, {}, args, timeout);
}

ScriptResult ScriptRunner::executeWithEnv(const std::string& path,
                                         const std::map<std::string, std::string>& env,
                                         const std::vector<std::string>& args,
                                         int timeout) {
    ScriptResult result;
    result.exitCode = -1;
    result.timedOut = false;
    
    auto startTime = std::chrono::steady_clock::now();
    
    try {
        if (!isExecutable(path)) {
            result.error = "Script not executable: " + path;
            return result;
        }
        
        // Build command
        std::string command = path;
        for (const auto& arg : args) {
            command += " " + arg;
        }
        
        // Create pipe for output
        int pipefd[2];
        if (pipe(pipefd) == -1) {
            result.error = "Failed to create pipe";
            return result;
        }
        
        // Fork process
        pid_t pid = fork();
        if (pid == -1) {
            result.error = "Fork failed";
            close(pipefd[0]);
            close(pipefd[1]);
            return result;
        }
        
        if (pid == 0) {
            // Child process
            close(pipefd[0]);
            dup2(pipefd[1], STDOUT_FILENO);
            dup2(pipefd[1], STDERR_FILENO);
            close(pipefd[1]);
            
            // Set environment variables
            for (const auto& [key, value] : env) {
                setenv(key.c_str(), value.c_str(), 1);
            }
            
            execl("/bin/sh", "sh", "-c", command.c_str(), nullptr);
            _exit(127);
        }
        
        // Parent process
        close(pipefd[1]);
        
        // Read output
        std::array<char, 256> buffer;
        ssize_t count;
        while ((count = read(pipefd[0], buffer.data(), buffer.size())) > 0) {
            result.output.append(buffer.data(), count);
        }
        close(pipefd[0]);
        
        // Wait for process with timeout
        int status;
        auto endTime = startTime + std::chrono::seconds(timeout);
        
        while (true) {
            auto now = std::chrono::steady_clock::now();
            if (now >= endTime) {
                // Timeout - kill process
                kill(pid, SIGKILL);
                waitpid(pid, &status, 0);
                result.timedOut = true;
                result.error = "Script execution timed out";
                break;
            }
            
            if (waitpid(pid, &status, WNOHANG) > 0) {
                if (WIFEXITED(status)) {
                    result.exitCode = WEXITSTATUS(status);
                } else if (WIFSIGNALED(status)) {
                    result.exitCode = -WTERMSIG(status);
                }
                break;
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        auto endTime2 = std::chrono::steady_clock::now();
        result.executionTimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            endTime2 - startTime).count();
        
        if (result.exitCode != 0 && !result.timedOut) {
            result.error = "Script exited with code " + std::to_string(result.exitCode);
        }
        
        LOG_INFO("ScriptRunner", "Executed " + path + " in " + 
                std::to_string(result.executionTimeMs) + "ms (exit code: " + 
                std::to_string(result.exitCode) + ")");
        
    } catch (const std::exception& e) {
        result.error = std::string("Script execution failed: ") + e.what();
        LOG_ERROR("ScriptRunner", result.error);
    }
    
    return result;
}

} // namespace stratos::module
