#ifndef STRATOS_MODULE_SCRI PTRUNNER_HPP
#define STRATOS_MODULE_SCRI PTRUNNER_HPP

#include <string>
#include <vector>
#include <map>

namespace stratos::module {

/**
 * @brief Script execution result
 */
struct ScriptResult {
    int exitCode;
    std::string output;
    std::string error;
    int executionTimeMs;
    bool timedOut;
};

/**
 * @brief Script Runner for executing module scripts
 */
class ScriptRunner {
public:
    static ScriptRunner& getInstance();
    
    bool initialize();
    void shutdown();
    
    /**
     * @brief Execute a script
     * @param path Path to script
     * @param args Script arguments
     * @param timeout Timeout in seconds
     * @return Script result
     */
    ScriptResult execute(const std::string& path,
                        const std::vector<std::string>& args = {},
                        int timeout = 300);
    
    /**
     * @brief Execute a script with environment variables
     * @param path Path to script
     * @param env Environment variables
     * @param args Script arguments
     * @param timeout Timeout in seconds
     * @return Script result
     */
    ScriptResult executeWithEnv(const std::string& path,
                               const std::map<std::string, std::string>& env,
                               const std::vector<std::string>& args = {},
                               int timeout = 300);
    
    /**
     * @brief Check if script exists and is executable
     * @param path Path to script
     * @return true if executable
     */
    bool isExecutable(const std::string& path) const;
    
private:
    ScriptRunner() = default;
    ~ScriptRunner() = default;
};

} // namespace stratos::module

#endif
