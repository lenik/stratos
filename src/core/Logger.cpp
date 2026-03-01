#include "stratos/core/Logger.hpp"
#include "stratos/core/Configuration.hpp"
#include <iostream>
#include <iomanip>
#include <sys/stat.h>
#include <unistd.h>

namespace stratos::core {

std::string logLevelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO: return "INFO";
        case LogLevel::WARNING: return "WARNING";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

LogLevel stringToLogLevel(const std::string& str) {
    if (str == "DEBUG" || str == "debug") return LogLevel::DEBUG;
    if (str == "INFO" || str == "info") return LogLevel::INFO;
    if (str == "WARNING" || str == "warning") return LogLevel::WARNING;
    if (str == "ERROR" || str == "error") return LogLevel::ERROR;
    if (str == "CRITICAL" || str == "critical") return LogLevel::CRITICAL;
    return LogLevel::INFO; // Default
}

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

Logger::~Logger() {
    shutdown();
}

bool Logger::initialize(const std::string& logFile,
                       LogLevel level,
                       size_t rotateSize,
                       int rotateCount) {
    std::lock_guard<std::mutex> lock(logMutex);
    
    this->logFile = logFile;
    this->currentLevel = level;
    this->maxLogSize = rotateSize;
    this->maxRotatedFiles = rotateCount;
    
    // Create log directory if it doesn't exist
    size_t lastSlash = logFile.find_last_of('/');
    if (lastSlash != std::string::npos) {
        std::string logDir = logFile.substr(0, lastSlash);
        mkdir(logDir.c_str(), 0755);
    }
    
    // Open log file
    logStream.open(logFile, std::ios::app);
    if (!logStream.is_open()) {
        // Fall back to stderr
        std::cerr << "Failed to open log file: " << logFile << std::endl;
        return false;
    }
    
    // Start writer thread
    running = true;
    writerThread = std::thread(&Logger::writerLoop, this);
    
    // Log initialization
    info("Logger", "Logger initialized: " + logFile);
    
    return true;
}

void Logger::shutdown() {
    running = false;
    queueCV.notify_one();
    
    if (writerThread.joinable()) {
        writerThread.join();
    }
    
    std::lock_guard<std::mutex> lock(logMutex);
    if (logStream.is_open()) {
        logStream.close();
    }
}

void Logger::setLogLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(logMutex);
    currentLevel = level;
}

LogLevel Logger::getLogLevel() const {
    return currentLevel;
}

void Logger::log(LogLevel level,
                const std::string& component,
                const std::string& message,
                const char* file,
                int line) {
    if (level < currentLevel) {
        return;
    }
    
    LogEntry entry;
    entry.timestamp = std::chrono::system_clock::now();
    entry.level = level;
    entry.component = component;
    entry.message = message;
    entry.file = file ? file : "";
    entry.line = line;
    
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        logQueue.push(entry);
    }
    
    queueCV.notify_one();
}

void Logger::rotateLogs() {
    std::lock_guard<std::mutex> lock(logMutex);
    
    if (!logStream.is_open()) {
        return;
    }
    
    logStream.close();
    
    // Rotate existing logs
    for (int i = maxRotatedFiles - 1; i >= 1; i--) {
        std::string oldName = logFile + "." + std::to_string(i);
        std::string newName = logFile + "." + std::to_string(i + 1);
        
        if (access(oldName.c_str(), F_OK) == 0) {
            rename(oldName.c_str(), newName.c_str());
        }
    }
    
    // Move current log to .1
    rename(logFile.c_str(), (logFile + ".1").c_str());
    
    // Open new log file
    logStream.open(logFile, std::ios::app);
}

void Logger::flush() {
    std::lock_guard<std::mutex> lock(logMutex);
    if (logStream.is_open()) {
        logStream.flush();
    }
}

void Logger::debug(const std::string& component, const std::string& message,
                  const char* file, int line) {
    log(LogLevel::DEBUG, component, message, file, line);
}

void Logger::info(const std::string& component, const std::string& message,
                 const char* file, int line) {
    log(LogLevel::INFO, component, message, file, line);
}

void Logger::warning(const std::string& component, const std::string& message,
                    const char* file, int line) {
    log(LogLevel::WARNING, component, message, file, line);
}

void Logger::error(const std::string& component, const std::string& message,
                  const char* file, int line) {
    log(LogLevel::ERROR, component, message, file, line);
}

void Logger::critical(const std::string& component, const std::string& message,
                     const char* file, int line) {
    log(LogLevel::CRITICAL, component, message, file, line);
}

void Logger::writerLoop() {
    while (running) {
        std::unique_lock<std::mutex> lock(queueMutex);
        
        // Wait for entries or shutdown
        queueCV.wait_for(lock, std::chrono::seconds(1), [this] {
            return !logQueue.empty() || !running;
        });
        
        // Process entries
        while (!logQueue.empty()) {
            LogEntry entry = logQueue.front();
            logQueue.pop();
            
            std::lock_guard<std::mutex> logLock(logMutex);
            
            // Check rotation
            if (needsRotation()) {
                rotateLogs();
            }
            
            // Write entry
            std::string line = formatEntry(entry);
            if (logStream.is_open()) {
                logStream << line << std::endl;
            } else {
                // Fall back to stderr
                std::cerr << line << std::endl;
            }
        }
        
        // Flush periodically
        if (logStream.is_open()) {
            logStream.flush();
        }
    }
}

std::string Logger::formatEntry(const LogEntry& entry) {
    std::ostringstream oss;
    
    // Timestamp
    auto time = std::chrono::system_clock::to_time_t(entry.timestamp);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        entry.timestamp.time_since_epoch()) % 1000;
    
    oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    oss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    
    // Level
    oss << " [" << std::setw(8) << logLevelToString(entry.level) << "]";
    
    // Component
    oss << " [" << std::setw(20) << entry.component << "]";
    
    // Message
    oss << " " << entry.message;
    
    // File/line (only for DEBUG and higher severity)
    if (entry.level >= LogLevel::DEBUG && !entry.file.empty()) {
        oss << " (" << entry.file << ":" << entry.line << ")";
    }
    
    return oss.str();
}

bool Logger::needsRotation() const {
    if (maxLogSize == 0) {
        return false;
    }
    
    struct stat st;
    if (stat(logFile.c_str(), &st) != 0) {
        return false;
    }
    
    return static_cast<size_t>(st.st_size) >= maxLogSize;
}

std::string Logger::getTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time), "%Y%m%d_%H%M%S");
    return oss.str();
}

} // namespace stratos::core
