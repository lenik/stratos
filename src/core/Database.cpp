#include "Database.hpp"

#include "Logger.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace stratos::core {

Database& Database::getInstance() {
    static Database instance;
    return instance;
}

Database::~Database() {
    close();
}

bool Database::initialize(const std::string& dbPath) {
    std::lock_guard<std::mutex> lock(dbMutex);
    
    if (initialized) {
        return true;
    }
    
    // Create directory if needed
    std::filesystem::path path(dbPath);
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }
    
    // Open database
    int rc = sqlite3_open(dbPath.c_str(), &db);
    if (rc != SQLITE_OK) {
        setLastError(sqlite3_errmsg(db));
        sqlite3_close(db);
        db = nullptr;
        return false;
    }
    
    // Enable foreign keys
    char* errMsg = nullptr;
    rc = sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        setLastError(errMsg);
        sqlite3_free(errMsg);
    }
    
    // Initialize schema
    if (!initializeSchema()) {
        return false;
    }
    
    initialized = true;
    LOG_INFO("Database", "Database initialized: " + dbPath);
    
    return true;
}

void Database::close() {
    std::lock_guard<std::mutex> lock(dbMutex);
    
    if (db) {
        sqlite3_close(db);
        db = nullptr;
        initialized = false;
    }
}

bool Database::execute(const std::string& sql, const std::vector<std::string>& params) {
    std::lock_guard<std::mutex> lock(dbMutex);
    
    if (!db) {
        setLastError("Database not initialized");
        return false;
    }
    
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        setLastError(sqlite3_errmsg(db));
        return false;
    }
    
    // Bind parameters
    for (size_t i = 0; i < params.size(); i++) {
        sqlite3_bind_text(stmt, i + 1, params[i].c_str(), -1, SQLITE_TRANSIENT);
    }
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE && rc != SQLITE_ROW) {
        setLastError(sqlite3_errmsg(db));
        return false;
    }
    
    return true;
}

Result Database::query(const std::string& sql, const std::vector<std::string>& params) {
    std::lock_guard<std::mutex> lock(dbMutex);
    
    Result result;
    
    if (!db) {
        setLastError("Database not initialized");
        return result;
    }
    
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        setLastError(sqlite3_errmsg(db));
        return result;
    }
    
    // Bind parameters
    for (size_t i = 0; i < params.size(); i++) {
        sqlite3_bind_text(stmt, i + 1, params[i].c_str(), -1, SQLITE_TRANSIENT);
    }
    
    // Get column names
    int colCount = sqlite3_column_count(stmt);
    std::vector<std::string> columns(colCount);
    for (int i = 0; i < colCount; i++) {
        columns[i] = sqlite3_column_name(stmt, i);
    }
    
    // Fetch rows
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        Row row;
        for (int i = 0; i < colCount; i++) {
            const char* value = reinterpret_cast<const char*>(sqlite3_column_text(stmt, i));
            row[columns[i]] = value ? value : "";
        }
        result.push_back(row);
    }
    
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE) {
        setLastError(sqlite3_errmsg(db));
        result.clear();
    }
    
    return result;
}

std::optional<std::string> Database::queryValue(const std::string& sql,
                                                const std::vector<std::string>& params) {
    Result result = query(sql, params);
    
    if (result.empty() || result[0].empty()) {
        return std::nullopt;
    }
    
    return result[0].begin()->second;
}

std::optional<Row> Database::queryRow(const std::string& sql,
                                     const std::vector<std::string>& params) {
    Result result = query(sql, params);
    
    if (result.empty()) {
        return std::nullopt;
    }
    
    return result[0];
}

int64_t Database::insert(const std::string& table,
                        const std::map<std::string, std::string>& data) {
    std::ostringstream columns;
    std::ostringstream values;
    std::vector<std::string> params;
    
    bool first = true;
    for (const auto& [key, value] : data) {
        if (!first) {
            columns << ", ";
            values << ", ";
        }
        columns << key;
        values << "?";
        params.push_back(value);
        first = false;
    }
    
    std::string sql = "INSERT INTO " + table + " (" + columns.str() + 
                     ") VALUES (" + values.str() + ")";
    
    if (!execute(sql, params)) {
        return -1;
    }
    
    return sqlite3_last_insert_rowid(db);
}

int Database::update(const std::string& table,
                    const std::map<std::string, std::string>& data,
                    const std::string& where,
                    const std::vector<std::string>& params) {
    std::ostringstream setClause;
    std::vector<std::string> allParams;
    
    bool first = true;
    for (const auto& [key, value] : data) {
        if (!first) {
            setClause << ", ";
        }
        setClause << key << " = ?";
        allParams.push_back(value);
        first = false;
    }
    
    std::string sql = "UPDATE " + table + " SET " + setClause.str() + 
                     " WHERE " + where;
    
    // Append WHERE params
    allParams.insert(allParams.end(), params.begin(), params.end());
    
    if (!execute(sql, allParams)) {
        return -1;
    }
    
    return sqlite3_changes(db);
}

int Database::deleteRows(const std::string& table,
                        const std::string& where,
                        const std::vector<std::string>& params) {
    std::string sql = "DELETE FROM " + table + " WHERE " + where;
    
    if (!execute(sql, params)) {
        return -1;
    }
    
    return sqlite3_changes(db);
}

bool Database::beginTransaction() {
    return execute("BEGIN TRANSACTION;");
}

bool Database::commitTransaction() {
    return execute("COMMIT;");
}

bool Database::rollbackTransaction() {
    return execute("ROLLBACK;");
}

bool Database::isInitialized() const {
    return initialized;
}

int Database::getSchemaVersion() {
    auto version = queryValue("PRAGMA user_version;");
    return version ? std::stoi(*version) : 0;
}

bool Database::migrate() {
    int currentVersion = getSchemaVersion();
    
    // Migration scripts
    std::vector<std::pair<int, std::string>> migrations = {
        {1, R"(
            CREATE TABLE IF NOT EXISTS schema_version (
                version INTEGER PRIMARY KEY,
                applied_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            );
        )"},
        {2, R"(
            CREATE TABLE IF NOT EXISTS domains (
                id INTEGER PRIMARY KEY,
                name VARCHAR(255) UNIQUE NOT NULL,
                registrar VARCHAR(50),
                registrant_id INTEGER,
                registration_date DATE,
                expiration_date DATE,
                auto_renew BOOLEAN DEFAULT true,
                status VARCHAR(20),
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            );
        )"},
        {3, R"(
            CREATE TABLE IF NOT EXISTS certificates (
                id INTEGER PRIMARY KEY,
                domain_id INTEGER REFERENCES domains(id),
                cert_type VARCHAR(20),
                issuer VARCHAR(100),
                cert_path TEXT,
                key_path TEXT,
                chain_path TEXT,
                issued_date DATE,
                expiration_date DATE,
                auto_renew BOOLEAN DEFAULT true,
                status VARCHAR(20)
            );
        )"}
    };
    
    bool success = true;
    beginTransaction();
    
    for (const auto& [version, sql] : migrations) {
        if (version > currentVersion) {
            if (!execute(sql)) {
                success = false;
                break;
            }
            
            // Update version
            std::string updateSql = "PRAGMA user_version = " + std::to_string(version) + ";";
            if (!execute(updateSql)) {
                success = false;
                break;
            }
        }
    }
    
    if (success) {
        commitTransaction();
    } else {
        rollbackTransaction();
    }
    
    return success;
}

bool Database::backup(const std::string& backupPath) {
    std::lock_guard<std::mutex> lock(dbMutex);
    
    if (!db) {
        setLastError("Database not initialized");
        return false;
    }
    
    sqlite3* backupDB;
    int rc = sqlite3_open(backupPath.c_str(), &backupDB);
    if (rc != SQLITE_OK) {
        setLastError(sqlite3_errmsg(backupDB));
        sqlite3_close(backupDB);
        return false;
    }
    
    sqlite3_backup* backup = sqlite3_backup_init(backupDB, "main", db, "main");
    if (!backup) {
        setLastError(sqlite3_errmsg(backupDB));
        sqlite3_close(backupDB);
        return false;
    }
    
    rc = sqlite3_backup_step(backup, -1);
    sqlite3_backup_finish(backup);
    sqlite3_close(backupDB);
    
    if (rc != SQLITE_DONE) {
        setLastError("Backup failed");
        std::filesystem::remove(backupPath);
        return false;
    }
    
    return true;
}

bool Database::restore(const std::string& backupPath) {
    // Close current database
    close();
    
    // Copy backup file
    std::filesystem::path dbPathObj("/opt/strato/var/stratos.db");
    try {
        std::filesystem::copy_file(backupPath, dbPathObj, 
                                  std::filesystem::copy_options::overwrite_existing);
    } catch (const std::exception& e) {
        setLastError(std::string("Restore failed: ") + e.what());
        return false;
    }
    
    // Reinitialize
    return initialize(dbPathObj.string());
}

bool Database::checkIntegrity() {
    Result result = query("PRAGMA integrity_check;");
    
    if (result.empty() || result[0].begin()->second != "ok") {
        setLastError("Database integrity check failed");
        return false;
    }
    
    return true;
}

std::string Database::getLastError() const {
    return lastError;
}

bool Database::initializeSchema() {
    const char* schema[] = {
        // Domains table
        R"(CREATE TABLE IF NOT EXISTS domains (
            id INTEGER PRIMARY KEY,
            name VARCHAR(255) UNIQUE NOT NULL,
            registrar VARCHAR(50),
            registrant_id INTEGER,
            registration_date DATE,
            expiration_date DATE,
            auto_renew BOOLEAN DEFAULT true,
            status VARCHAR(20),
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        ))",
        
        // DNS records table
        R"(CREATE TABLE IF NOT EXISTS dns_records (
            id INTEGER PRIMARY KEY,
            domain_id INTEGER REFERENCES domains(id),
            type VARCHAR(10),
            name VARCHAR(255),
            value TEXT,
            ttl INTEGER,
            priority INTEGER,
            UNIQUE(domain_id, type, name, value)
        ))",
        
        // Certificates table
        R"(CREATE TABLE IF NOT EXISTS certificates (
            id INTEGER PRIMARY KEY,
            domain_id INTEGER REFERENCES domains(id),
            cert_type VARCHAR(20),
            issuer VARCHAR(100),
            cert_path TEXT,
            key_path TEXT,
            chain_path TEXT,
            issued_date DATE,
            expiration_date DATE,
            auto_renew BOOLEAN DEFAULT true,
            status VARCHAR(20)
        ))",
        
        // VMs table - comprehensive VM configuration
        R"(CREATE TABLE IF NOT EXISTS vms (
            id VARCHAR(50) PRIMARY KEY,
            name VARCHAR(255) NOT NULL,
            description TEXT,
            provider VARCHAR(50) NOT NULL,
            region VARCHAR(50),
            zone VARCHAR(50),
            instance_type VARCHAR(50),
            image_id VARCHAR(100),
            ssh_key_id VARCHAR(100),
            cpu_count INTEGER DEFAULT 1,
            memory_gb INTEGER DEFAULT 1,
            disk_gb INTEGER DEFAULT 10,
            disk_type VARCHAR(20) DEFAULT 'ssd',
            network_id VARCHAR(100),
            security_group_id VARCHAR(100),
            tags JSON,
            user_data TEXT,
            auto_backup BOOLEAN DEFAULT false,
            backup_retention_days INTEGER DEFAULT 7,
            monitoring BOOLEAN DEFAULT true,
            state VARCHAR(20) DEFAULT 'pending',
            provider_instance_id VARCHAR(100),
            public_ip VARCHAR(50),
            private_ip VARCHAR(50),
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        ))",
        
        // VM snapshots table
        R"(CREATE TABLE IF NOT EXISTS vm_snapshots (
            id VARCHAR(50) PRIMARY KEY,
            vm_id VARCHAR(50) REFERENCES vms(id),
            name VARCHAR(255) NOT NULL,
            description TEXT,
            snapshot_id VARCHAR(100) NOT NULL,
            state VARCHAR(20) DEFAULT 'pending',
            size_gb INTEGER DEFAULT 0,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            expires_at TIMESTAMP
        ))",
        
        // VM backups table
        R"(CREATE TABLE IF NOT EXISTS vm_backups (
            id VARCHAR(50) PRIMARY KEY,
            vm_id VARCHAR(50) REFERENCES vms(id),
            snapshot_id VARCHAR(100) NOT NULL,
            type VARCHAR(20) DEFAULT 'manual',
            state VARCHAR(20) DEFAULT 'pending',
            size_gb INTEGER DEFAULT 0,
            storage_location TEXT,
            started_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            completed_at TIMESTAMP,
            error_message TEXT
        ))",
        
        // VM metrics table
        R"(CREATE TABLE IF NOT EXISTS vm_metrics (
            id INTEGER PRIMARY KEY,
            vm_id VARCHAR(50) REFERENCES vms(id),
            timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            cpu_usage REAL,
            memory_usage REAL,
            disk_usage REAL,
            network_in REAL,
            network_out REAL,
            iops_read REAL,
            iops_write REAL
        ))",
        
        // Old VM instances table (for backward compatibility)
        R"(CREATE TABLE IF NOT EXISTS vm_instances (
            id INTEGER PRIMARY KEY,
            provider VARCHAR(50),
            instance_id VARCHAR(100),
            region VARCHAR(50),
            instance_type VARCHAR(50),
            status VARCHAR(20),
            private_ip VARCHAR(50),
            public_ip VARCHAR(50),
            metadata JSON,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        ))",
        
        // IP addresses table
        R"(CREATE TABLE IF NOT EXISTS ip_addresses (
            id VARCHAR(50) PRIMARY KEY,
            address VARCHAR(45) NOT NULL,
            type VARCHAR(10),
            status VARCHAR(20),
            provider VARCHAR(50),
            region VARCHAR(50),
            allocation_id VARCHAR(100),
            associated_vm_id VARCHAR(50),
            gateway VARCHAR(45),
            netmask VARCHAR(45),
            cidr VARCHAR(50),
            is_elastic BOOLEAN DEFAULT false,
            cost_per_hour REAL DEFAULT 0.0,
            allocated_at TIMESTAMP,
            associated_at TIMESTAMP,
            released_at TIMESTAMP,
            tags JSON
        ))",
        
        // IP pools table
        R"(CREATE TABLE IF NOT EXISTS ip_pools (
            id VARCHAR(50) PRIMARY KEY,
            name VARCHAR(255) NOT NULL,
            cidr VARCHAR(50) NOT NULL,
            type VARCHAR(10),
            provider VARCHAR(50),
            region VARCHAR(50),
            total_addresses INTEGER DEFAULT 0,
            available_addresses INTEGER DEFAULT 0,
            allocated_addresses INTEGER DEFAULT 0,
            reserved_addresses INTEGER DEFAULT 0,
            excluded_ranges JSON,
            tags JSON,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        ))",
        
        // Modules table
        R"(CREATE TABLE IF NOT EXISTS modules (
            id INTEGER PRIMARY KEY,
            name VARCHAR(100) UNIQUE NOT NULL,
            version VARCHAR(20),
            enabled BOOLEAN DEFAULT false,
            config JSON,
            installed_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        ))",
        
        // Module instances table
        R"(CREATE TABLE IF NOT EXISTS module_instances (
            id INTEGER PRIMARY KEY,
            module_id INTEGER REFERENCES modules(id),
            name VARCHAR(100),
            vm_instance_id INTEGER REFERENCES vm_instances(id),
            domain_id INTEGER REFERENCES domains(id),
            status VARCHAR(20),
            config JSON,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        ))",
        
        // Users table
        R"(CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY,
            username VARCHAR(100) UNIQUE NOT NULL,
            password_hash VARCHAR(255) NOT NULL,
            email VARCHAR(255),
            roles JSON,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
        ))",
        
        // Create indexes
        "CREATE INDEX IF NOT EXISTS idx_domains_name ON domains(name)",
        "CREATE INDEX IF NOT EXISTS idx_domains_expiration ON domains(expiration_date)",
        "CREATE INDEX IF NOT EXISTS idx_certificates_domain ON certificates(domain_id)",
        "CREATE INDEX IF NOT EXISTS idx_certificates_expiration ON certificates(expiration_date)",
        "CREATE INDEX IF NOT EXISTS idx_vms_provider ON vms(provider)",
        "CREATE INDEX IF NOT EXISTS idx_vms_state ON vms(state)",
        "CREATE INDEX IF NOT EXISTS idx_vms_name ON vms(name)",
        "CREATE INDEX IF NOT EXISTS idx_vm_snapshots_vm_id ON vm_snapshots(vm_id)",
        "CREATE INDEX IF NOT EXISTS idx_vm_backups_vm_id ON vm_backups(vm_id)",
        "CREATE INDEX IF NOT EXISTS idx_vm_metrics_vm_id ON vm_metrics(vm_id)",
        "CREATE INDEX IF NOT EXISTS idx_vm_instances_provider ON vm_instances(provider)",
        "CREATE INDEX IF NOT EXISTS idx_vm_instances_status ON vm_instances(status)",
        nullptr
    };
    
    for (int i = 0; schema[i] != nullptr; i++) {
        if (!execute(schema[i])) {
            setLastError(std::string("Schema initialization failed: ") + getLastError());
            return false;
        }
    }
    
    return true;
}

void Database::setLastError(const std::string& error) {
    lastError = error;
    Logger::getInstance().error("Database", error);
}

} // namespace stratos::core
