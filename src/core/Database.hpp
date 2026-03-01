#ifndef STRATOS_CORE_DATABASE_HPP
#define STRATOS_CORE_DATABASE_HPP

#include <nlohmann/json.hpp>

#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include <sqlite3.h>

namespace stratos::core {

/**
 * @brief Database query result row
 */
using Row = std::map<std::string, std::string>;

/**
 * @brief Database query result
 */
using Result = std::vector<Row>;

/**
 * @brief SQLite database wrapper for Stratos
 * 
 * Provides thread-safe database operations with connection pooling
 */
class Database {
public:
    /**
     * @brief Get the singleton instance
     * @return Database instance
     */
    static Database& getInstance();
    
    /**
     * @brief Initialize database
     * @param dbPath Path to database file
     * @return true if successful
     */
    bool initialize(const std::string& dbPath = "/opt/strato/var/stratos.db");
    
    /**
     * @brief Close database connection
     */
    void close();
    
    /**
     * @brief Execute a query without results
     * @param sql SQL query
     * @param params Query parameters
     * @return true if successful
     */
    bool execute(const std::string& sql, 
                const std::vector<std::string>& params = {});
    
    /**
     * @brief Execute a query and return results
     * @param sql SQL query
     * @param params Query parameters
     * @return Query results
     */
    Result query(const std::string& sql,
                const std::vector<std::string>& params = {});
    
    /**
     * @brief Execute a query and return single value
     * @param sql SQL query
     * @param params Query parameters
     * @return First value of first row, or nullopt
     */
    std::optional<std::string> queryValue(const std::string& sql,
                                         const std::vector<std::string>& params = {});
    
    /**
     * @brief Execute a query and return single row
     * @param sql SQL query
     * @param params Query parameters
     * @return First row, or nullopt
     */
    std::optional<Row> queryRow(const std::string& sql,
                               const std::vector<std::string>& params = {});
    
    /**
     * @brief Insert a row and return last insert ID
     * @param table Table name
     * @param data Column-value pairs
     * @return Last insert ID, or -1 on error
     */
    int64_t insert(const std::string& table,
                  const std::map<std::string, std::string>& data);
    
    /**
     * @brief Update rows
     * @param table Table name
     * @param data Column-value pairs to update
     * @param where WHERE clause (without "WHERE" keyword)
     * @param params WHERE clause parameters
     * @return Number of rows affected
     */
    int update(const std::string& table,
              const std::map<std::string, std::string>& data,
              const std::string& where,
              const std::vector<std::string>& params = {});
    
    /**
     * @brief Delete rows
     * @param table Table name
     * @param where WHERE clause (without "WHERE" keyword)
     * @param params WHERE clause parameters
     * @return Number of rows affected
     */
    int deleteRows(const std::string& table,
                  const std::string& where,
                  const std::vector<std::string>& params = {});
    
    /**
     * @brief Begin transaction
     * @return true if successful
     */
    bool beginTransaction();
    
    /**
     * @brief Commit transaction
     * @return true if successful
     */
    bool commitTransaction();
    
    /**
     * @brief Rollback transaction
     * @return true if successful
     */
    bool rollbackTransaction();
    
    /**
     * @brief Check if database is initialized
     * @return true if initialized
     */
    bool isInitialized() const;
    
    /**
     * @brief Get database schema version
     * @return Schema version
     */
    int getSchemaVersion();
    
    /**
     * @brief Run database migrations
     * @return true if successful
     */
    bool migrate();
    
    /**
     * @brief Backup database
     * @param backupPath Path to backup file
     * @return true if successful
     */
    bool backup(const std::string& backupPath);
    
    /**
     * @brief Restore database from backup
     * @param backupPath Path to backup file
     * @return true if successful
     */
    bool restore(const std::string& backupPath);
    
    /**
     * @brief Check database integrity
     * @return true if database is healthy
     */
    bool checkIntegrity();
    
    /**
     * @brief Get last error message
     * @return Error message
     */
    std::string getLastError() const;
    
private:
    Database() = default;
    ~Database();
    
    // Non-copyable
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    
    sqlite3* db = nullptr;
    mutable std::mutex dbMutex;
    bool initialized = false;
    std::string lastError;
    
    /**
     * @brief Initialize database schema
     * @return true if successful
     */
    bool initializeSchema();
    
    /**
     * @brief Set last error
     * @param error Error message
     */
    void setLastError(const std::string& error);
};

// Convenience macros
#define DB_EXECUTE(sql, params) \
    stratos::core::Database::getInstance().execute(sql, params)

#define DB_QUERY(sql, params) \
    stratos::core::Database::getInstance().query(sql, params)

#define DB_INSERT(table, data) \
    stratos::core::Database::getInstance().insert(table, data)

#define DB_UPDATE(table, data, where, params) \
    stratos::core::Database::getInstance().update(table, data, where, params)

} // namespace stratos::core

#endif // STRATOS_CORE_DATABASE_HPP
