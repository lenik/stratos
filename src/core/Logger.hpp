#ifndef STRATOS_CORE_LOGGER_HPP
#define STRATOS_CORE_LOGGER_HPP

#include <string>
#include <fstream>
#include <mutex>
#include <queue>
#include <thread>
#include <atomic>
#include <chrono>
#include <condition_variable>

namespace stratos::core {

/**
 * @brief Log levels
 */
enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARNING = 2,
    ERROR = 3,
    CRITICAL = 4
};

/**
 * @brief Convert log level to string
 * @param level Log level
 * @return String representation
 */
std::string logLevelToString(LogLevel level);

/**
 * @brief Parse log level from string
 * @param str String representation
 * @return Log level
 */
LogLevel stringToLogLevel(const std::string& str);

/**
 * @brief Logger class for Stratos
 * 
 * Thread-safe, asynchronous logging with file rotation
 */
class Logger {
public:
    /**
     * @brief Get the singleton instance
     * @return Logger instance
     */
    static Logger& getInstance();
    
    /**
     * @brief Initialize logger
     * @param logFile Path to log file
     * @param level Minimum log level
     * @param rotateSize Size in bytes before rotation (0 = no rotation)
     * @param rotateCount Number of rotated files to keep
     * @return true if successful
     */
    bool initialize(const std::string& logFile = "/opt/strato/var/log/stratos.log",
                   LogLevel level = LogLevel::INFO,
                   size_t rotateSize = 10 * 1024 * 1024, // 10MB
                   int rotateCount = 5);
    
    /**
     * @brief Shutdown logger
     */
    void shutdown();
    
    /**
     * @brief Set log level
     * @param level Minimum log level
     */
    void setLogLevel(LogLevel level);
    
    /**
     * @brief Get current log level
     * @return Current log level
     */
    LogLevel getLogLevel() const;
    
    /**
     * @brief Log a message
     * @param level Log level
     * @param component Component name
     * @param message Message to log
     * @param file Source file
     * @param line Line number
     */
    void log(LogLevel level,
            const std::string& component,
            const std::string& message,
            const char* file = nullptr,
            int line = 0);
    
    /**
     * @brief Rotate log files
     */
    void rotateLogs();
    
    /**
     * @brief Flush log buffer
     */
    void flush();
    
    // Convenience methods
    void debug(const std::string& component, const std::string& message,
              const char* file = nullptr, int line = 0);
    void info(const std::string& component, const std::string& message,
             const char* file = nullptr, int line = 0);
    void warning(const std::string& component, const std::string& message,
                const char* file = nullptr, int line = 0);
    void error(const std::string& component, const std::string& message,
              const char* file = nullptr, int line = 0);
    void critical(const std::string& component, const std::string& message,
                 const char* file = nullptr, int line = 0);
    
private:
    Logger() = default;
    ~Logger();
    
    // Non-copyable
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    std::string logFile;
    std::ofstream logStream;
    LogLevel currentLevel;
    size_t maxLogSize;
    int maxRotatedFiles;
    
    mutable std::mutex logMutex;
    std::atomic<bool> running;
    
    // Async logging
    struct LogEntry {
        std::chrono::system_clock::time_point timestamp;
        LogLevel level;
        std::string component;
        std::string message;
        std::string file;
        int line;
    };
    
    std::queue<LogEntry> logQueue;
    std::mutex queueMutex;
    std::condition_variable queueCV;
    std::thread writerThread;
    
    /**
     * @brief Writer thread function
     */
    void writerLoop();
    
    /**
     * @brief Format log entry
     * @param entry Log entry
     * @return Formatted log line
     */
    std::string formatEntry(const LogEntry& entry);
    
    /**
     * @brief Check if rotation is needed
     * @return true if rotation needed
     */
    bool needsRotation() const;
    
    /**
     * @brief Get current timestamp string
     * @return Timestamp string
     */
    static std::string getTimestamp();
};

// Convenience macros
#define LOG_DEBUG(component, message) \
    stratos::core::Logger::getInstance().debug(component, message, __FILE__, __LINE__)

#define LOG_INFO(component, message) \
    stratos::core::Logger::getInstance().info(component, message, __FILE__, __LINE__)

#define LOG_WARNING(component, message) \
    stratos::core::Logger::getInstance().warning(component, message, __FILE__, __LINE__)

#define LOG_ERROR(component, message) \
    stratos::core::Logger::getInstance().error(component, message, __FILE__, __LINE__)

#define LOG_CRITICAL(component, message) \
    stratos::core::Logger::getInstance().critical(component, message, __FILE__, __LINE__)

} // namespace stratos::core

#endif // STRATOS_CORE_LOGGER_HPP
