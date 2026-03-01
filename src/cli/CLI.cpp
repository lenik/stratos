#include "stratos/cli/CLI.hpp"
#include <iostream>
#include <algorithm>

namespace stratos::cli {

void CLI::registerCommand(const std::string& name,
                         const std::string& description,
                         CommandHandler handler) {
    commands[name] = {description, std::move(handler)};
}

int CLI::execute(int argc, char* argv[]) {
    if (argc < 2) {
        printHelp();
        return 1;
    }
    
    std::string command = argv[1];
    
    // Help command
    if (command == "help" || command == "--help" || command == "-h") {
        if (argc > 2) {
            std::string subcommand = argv[2];
            auto it = commands.find(subcommand);
            if (it != commands.end()) {
                std::cout << "Usage: stratos-cli " << subcommand << " [args...]" << std::endl;
                std::cout << "Description: " << it->second.description << std::endl;
            } else {
                std::cout << "Unknown command: " << subcommand << std::endl;
            }
        } else {
            printHelp();
        }
        return 0;
    }
    
    // Find command
    auto it = commands.find(command);
    if (it == commands.end()) {
        std::cerr << "Unknown command: " << command << std::endl;
        std::cerr << "Run 'stratos-cli help' for usage information" << std::endl;
        return 1;
    }
    
    // Collect arguments
    std::vector<std::string> args;
    for (int i = 2; i < argc; i++) {
        args.push_back(argv[i]);
    }
    
    // Execute command
    try {
        it->second.handler(args);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}

void CLI::printHelp() const {
    std::cout << "Stratos CLI - Server Management Platform" << std::endl;
    std::cout << "=========================================" << std::endl;
    std::cout << std::endl;
    std::cout << "Usage: stratos-cli <command> [args...]" << std::endl;
    std::cout << std::endl;
    std::cout << "Available commands:" << std::endl;
    
    // Find longest command name for formatting
    size_t maxLen = 0;
    for (const auto& [name, cmd] : commands) {
        maxLen = std::max(maxLen, name.size());
    }
    
    // Print commands
    for (const auto& [name, cmd] : commands) {
        std::cout << "  " << name;
        
        // Padding
        for (size_t i = 0; i < maxLen - name.size() + 2; i++) {
            std::cout << " ";
        }
        
        std::cout << cmd.description << std::endl;
    }
    
    std::cout << std::endl;
    std::cout << "Run 'stratos-cli help <command>' for more information" << std::endl;
}

} // namespace stratos::cli
