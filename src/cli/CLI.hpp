#ifndef STRATOS_CLI_CLI_HPP
#define STRATOS_CLI_CLI_HPP

#include <string>
#include <map>
#include <functional>
#include <vector>

namespace stratos::cli {

/**
 * @brief Command handler function type
 */
using CommandHandler = std::function<void(const std::vector<std::string>&)>;

/**
 * @brief Command metadata
 */
struct Command {
    std::string description;
    CommandHandler handler;
};

/**
 * @brief CLI interface for Stratos
 */
class CLI {
public:
    /**
     * @brief Register a command
     * @param name Command name
     * @param description Command description
     * @param handler Command handler function
     */
    void registerCommand(const std::string& name,
                        const std::string& description,
                        CommandHandler handler);
    
    /**
     * @brief Execute CLI command
     * @param argc Argument count
     * @param argv Argument vector
     * @return Exit code
     */
    int execute(int argc, char* argv[]);
    
private:
    std::map<std::string, Command> commands;
    
    /**
     * @brief Print help message
     */
    void printHelp() const;
};

} // namespace stratos::cli

#endif // STRATOS_CLI_CLI_HPP
