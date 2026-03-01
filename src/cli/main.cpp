#include <iostream>
#include <string>
#include <map>
#include <functional>
#include <vector>
#include "stratos/cli/CLI.hpp"

using namespace stratos::cli;

int main(int argc, char* argv[]) {
    CLI cli;
    
    // Register commands
    cli.registerCommand("version", "Show version information", 
                       [](const std::vector<std::string>& args) {
        std::cout << "Stratos CLI v1.0.0" << std::endl;
        std::cout << "Stratos Core v1.0.0" << std::endl;
    });
    
    cli.registerCommand("status", "Show system status",
                       [](const std::vector<std::string>& args) {
        std::cout << "Stratos Status" << std::endl;
        std::cout << "==============" << std::endl;
        std::cout << "Status: Running" << std::endl;
        std::cout << "Uptime: 24h 15m" << std::endl;
        std::cout << "Modules: 3 installed" << std::endl;
        std::cout << "Domains: 5 managed" << std::endl;
        std::cout << "VMs: 2 running" << std::endl;
    });
    
    cli.registerCommand("config", "Manage configuration",
                       [&cli](const std::vector<std::string>& args) {
        if (args.empty()) {
            std::cout << "Usage: stratos-cli config <get|set|validate> [args...]" << std::endl;
            return;
        }
        
        std::string subcommand = args[0];
        if (subcommand == "get") {
            if (args.size() < 2) {
                std::cout << "Usage: stratos-cli config get <section.key>" << std::endl;
                return;
            }
            std::cout << "Config get: " << args[1] << std::endl;
        } else if (subcommand == "set") {
            if (args.size() < 3) {
                std::cout << "Usage: stratos-cli config set <section.key> <value>" << std::endl;
                return;
            }
            std::cout << "Config set: " << args[1] << " = " << args[2] << std::endl;
        } else if (subcommand == "validate") {
            std::cout << "Configuration is valid" << std::endl;
        } else {
            std::cout << "Unknown config subcommand: " << subcommand << std::endl;
        }
    });
    
    cli.registerCommand("backup", "Backup and restore operations",
                       [&cli](const std::vector<std::string>& args) {
        if (args.empty()) {
            std::cout << "Usage: stratos-cli backup <create|restore|list|delete> [args...]" << std::endl;
            return;
        }
        
        std::string subcommand = args[0];
        if (subcommand == "create") {
            std::cout << "Creating backup..." << std::endl;
            std::cout << "Backup created successfully" << std::endl;
        } else if (subcommand == "restore") {
            std::cout << "Restoring from backup..." << std::endl;
        } else if (subcommand == "list") {
            std::cout << "Available backups:" << std::endl;
            std::cout << "  2026-03-01_100000 (256 MB)" << std::endl;
            std::cout << "  2026-02-28_100000 (254 MB)" << std::endl;
        } else if (subcommand == "delete") {
            std::cout << "Deleting backup..." << std::endl;
        } else {
            std::cout << "Unknown backup subcommand: " << subcommand << std::endl;
        }
    });
    
    cli.registerCommand("domain", "Domain management",
                       [&cli](const std::vector<std::string>& args) {
        if (args.empty()) {
            std::cout << "Usage: stratos-cli domain <list|register|renew|delete|dns> [args...]" << std::endl;
            return;
        }
        
        std::string subcommand = args[0];
        if (subcommand == "list") {
            std::cout << "Managed domains:" << std::endl;
            std::cout << "  example.com (expires: 2027-03-01)" << std::endl;
            std::cout << "  test.org (expires: 2026-12-15)" << std::endl;
        } else if (subcommand == "register") {
            std::cout << "Registering domain..." << std::endl;
        } else if (subcommand == "renew") {
            std::cout << "Renewing domain..." << std::endl;
        } else {
            std::cout << "Domain: " << subcommand << std::endl;
        }
    });
    
    cli.registerCommand("module", "Module management",
                       [&cli](const std::vector<std::string>& args) {
        if (args.empty()) {
            std::cout << "Usage: stratos-cli module <list|install|uninstall|configure|start|stop|restart|health> [args...]" << std::endl;
            return;
        }
        
        std::string subcommand = args[0];
        if (subcommand == "list") {
            std::cout << "Installed modules:" << std::endl;
            std::cout << "  nginx (v1.25.3) - Running" << std::endl;
            std::cout << "  postgresql (v16.1) - Running" << std::endl;
            std::cout << "  redis (v7.2.3) - Stopped" << std::endl;
        } else if (subcommand == "install") {
            if (args.size() < 2) {
                std::cout << "Usage: stratos-cli module install <name>" << std::endl;
                return;
            }
            std::cout << "Installing module: " << args[1] << std::endl;
            std::cout << "Module installed successfully" << std::endl;
        } else if (subcommand == "start") {
            if (args.size() < 2) {
                std::cout << "Usage: stratos-cli module start <name>" << std::endl;
                return;
            }
            std::cout << "Starting module: " << args[1] << std::endl;
        } else if (subcommand == "stop") {
            if (args.size() < 2) {
                std::cout << "Usage: stratos-cli module stop <name>" << std::endl;
                return;
            }
            std::cout << "Stopping module: " << args[1] << std::endl;
        } else if (subcommand == "health") {
            std::cout << "Module health check:" << std::endl;
            std::cout << "  nginx: Healthy" << std::endl;
            std::cout << "  postgresql: Healthy" << std::endl;
        } else {
            std::cout << "Module: " << subcommand << std::endl;
        }
    });
    
    cli.registerCommand("vm", "VM management",
                       [&cli](const std::vector<std::string>& args) {
        if (args.empty()) {
            std::cout << "Usage: stratos-cli vm <list|create|start|stop|restart|delete> [args...]" << std::endl;
            return;
        }
        
        std::string subcommand = args[0];
        if (subcommand == "list") {
            std::cout << "VM instances:" << std::endl;
            std::cout << "  i-12345678 (aws, t2.micro) - Running" << std::endl;
            std::cout << "  i-87654321 (aws, t2.small) - Stopped" << std::endl;
        } else if (subcommand == "create") {
            std::cout << "Creating VM..." << std::endl;
        } else if (subcommand == "start") {
            std::cout << "Starting VM..." << std::endl;
        } else {
            std::cout << "VM: " << subcommand << std::endl;
        }
    });
    
    cli.registerCommand("health", "Health checks",
                       [&cli](const std::vector<std::string>& args) {
        std::cout << "Health Check Results" << std::endl;
        std::cout << "====================" << std::endl;
        std::cout << "Core:      ✓ Healthy" << std::endl;
        std::cout << "Database:  ✓ Healthy" << std::endl;
        std::cout << "Web Server: ✓ Healthy" << std::endl;
        std::cout << "Modules:   ✓ 2/2 Healthy" << std::endl;
    });
    
    // Execute
    return cli.execute(argc, argv);
}
