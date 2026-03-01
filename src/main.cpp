#include "stratos/core/Configuration.hpp"
#include "stratos/core/Logger.hpp"
#include "stratos/core/Database.hpp"
#include "stratos/web/WebServer.hpp"
#include <csignal>
#include <atomic>
#include <iostream>

using namespace stratos;

namespace {
    std::atomic<bool> g_running(true);
    
    void signalHandler(int signum) {
        LOG_INFO("Main", "Received signal " + std::to_string(signum) + ", shutting down...");
        g_running = false;
    }
}

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) {
    // Setup signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    signal(SIGHUP, signalHandler);
    
    std::cout << "Stratos Server Management Platform v1.0.0" << std::endl;
    std::cout << "==========================================" << std::endl;
    
    // Load configuration
    LOG_INFO("Main", "Loading configuration...");
    auto& config = core::Configuration::getInstance();
    if (!config.load()) {
        std::cerr << "Failed to load configuration" << std::endl;
        return 1;
    }
    
    if (!config.validate()) {
        std::cerr << "Invalid configuration" << std::endl;
        return 1;
    }
    
    // Initialize logger
    LOG_INFO("Main", "Initializing logger...");
    std::string logFile = config.getString("core", "log_file", "/opt/strato/var/log/stratos.log");
    std::string logLevelStr = config.getString("core", "log_level", "INFO");
    core::LogLevel logLevel = core::stringToLogLevel(logLevelStr);
    
    auto& logger = core::Logger::getInstance();
    if (!logger.initialize(logFile, logLevel)) {
        std::cerr << "Failed to initialize logger" << std::endl;
        return 1;
    }
    
    LOG_INFO("Main", "Logger initialized: " + logFile);
    
    // Initialize database
    LOG_INFO("Main", "Initializing database...");
    std::string dbPath = config.getString("core", "database", "/opt/strato/var/stratos.db");
    auto& database = core::Database::getInstance();
    if (!database.initialize(dbPath)) {
        LOG_ERROR("Main", "Failed to initialize database: " + database.getLastError());
        return 1;
    }
    
    // Run migrations
    if (!database.migrate()) {
        LOG_ERROR("Main", "Database migration failed");
        return 1;
    }
    
    LOG_INFO("Main", "Database initialized and migrated");
    
    // Initialize web server
    LOG_INFO("Main", "Initializing web server...");
    auto& webServer = web::WebServer::getInstance();
    if (!webServer.initialize()) {
        LOG_ERROR("Main", "Failed to initialize web server");
        return 1;
    }
    
    // Start web server
    LOG_INFO("Main", "Starting web server...");
    if (!webServer.start()) {
        LOG_ERROR("Main", "Failed to start web server");
        return 1;
    }
    
    int listenPort = config.getInt("core", "listen_port", 8080);
    int listenPortSSL = config.getInt("core", "listen_port_ssl", 8443);
    bool enableSSL = config.getBool("core", "enable_ssl", true);
    
    std::cout << "Web server started:" << std::endl;
    std::cout << "  HTTP:  http://localhost:" << listenPort << std::endl;
    if (enableSSL) {
        std::cout << "  HTTPS: https://localhost:" << listenPortSSL << std::endl;
    }
    std::cout << "  API:   http://localhost:" << listenPort << "/api/v1" << std::endl;
    
    LOG_INFO("Main", "Stratos is running");
    std::cout << "\nStratos is running. Press Ctrl+C to stop." << std::endl;
    
    // Main loop
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // Perform periodic tasks
        // - Health checks
        // - Certificate renewal checks
        // - Domain expiration checks
        // - Backup scheduling
    }
    
    // Shutdown
    LOG_INFO("Main", "Shutting down Stratos...");
    
    LOG_INFO("Main", "Stopping web server...");
    webServer.stop();
    
    LOG_INFO("Main", "Closing database...");
    database.close();
    
    LOG_INFO("Main", "Shutting down logger...");
    logger.shutdown();
    
    std::cout << "Stratos stopped." << std::endl;
    
    return 0;
}
