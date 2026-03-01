# Stratos Module Specification

## 1. Overview

Stratos modules are pluggable components that extend the core system with specific service capabilities. Each module is a self-contained unit that can be installed, configured, and managed independently through the Stratos interface.

## 2. Module Architecture

### 2.1 Module Structure

```
modules/
└── nginx/
    ├── manifest.json           # Module metadata
    ├── libnginx-module.so      # Compiled module library
    ├── scripts/
    │   ├── install.sh          # Installation script
    │   ├── uninstall.sh        # Removal script
    │   ├── deploy.sh           # Deployment script
    │   ├── reload.sh           # Reload configuration
    │   ├── restart.sh          # Full restart
    │   ├── start.sh            # Start service
    │   ├── stop.sh             # Stop service
    │   ├── pause.sh            # Pause service
    │   ├── resume.sh           # Resume service
    │   ├── health-check.sh     # Health check script
    │   ├── backup.sh           # Backup data
    │   ├── restore.sh          # Restore from backup
    │   ├── web-access.sh       # Configure web access
    │   ├── firewall.sh         # Firewall configuration
    │   └── metrics.sh          # Collect metrics
    ├── ui/
    │   ├── setup.html          # Setup/configuration UI
    │   ├── dashboard.html      # Module dashboard
    │   ├── charts.js           # Real-time charting
    │   └── styles.css          # Module styles
    ├── config/
    │   ├── defaults.conf       # Default configuration
    │   ├── schema.json         # Configuration schema
    │   └── templates/          # Configuration templates
    └── tests/
        ├── unit/
        ├── integration/
        └── e2e/
```

### 2.2 Module Manifest

```json
{
  "name": "nginx",
  "version": "1.25.3",
  "description": "High-performance HTTP server and reverse proxy",
  "author": "Stratos Team",
  "license": "MIT",
  "homepage": "https://stratos.io/modules/nginx",
  
  "stratos_version": ">=1.0.0",
  "api_version": "v1",
  
  "category": "webserver",
  "tags": ["web", "http", "reverse-proxy", "load-balancer"],
  
  "dependencies": {
    "modules": [],
    "system": {
      "packages": ["libssl-dev", "zlib1g-dev"],
      "min_memory": "256MB",
      "min_disk": "100MB"
    }
  },
  
  "capabilities": [
    "http_server",
    "https_server",
    "reverse_proxy",
    "load_balancer",
    "static_content",
    "ssl_termination"
  ],
  
  "ports": {
    "http": 80,
    "https": 443,
    "status": 8080
  },
  
  "scripts": {
    "install": "scripts/install.sh",
    "uninstall": "scripts/uninstall.sh",
    "deploy": "scripts/deploy.sh",
    "reload": "scripts/reload.sh",
    "restart": "scripts/restart.sh",
    "start": "scripts/start.sh",
    "stop": "scripts/stop.sh",
    "pause": "scripts/pause.sh",
    "resume": "scripts/resume.sh",
    "health_check": "scripts/health-check.sh",
    "backup": "scripts/backup.sh",
    "restore": "scripts/restore.sh",
    "web_access": "scripts/web-access.sh",
    "firewall": "scripts/firewall.sh",
    "metrics": "scripts/metrics.sh"
  },
  
  "ui": {
    "setup": "ui/setup.html",
    "dashboard": "ui/dashboard.html",
    "icon": "ui/icon.svg"
  },
  
  "config": {
    "file": "config/defaults.conf",
    "schema": "config/schema.json",
    "location": "/etc/nginx/nginx.conf"
  },
  
  "health_check": {
    "endpoint": "/health",
    "interval": 30,
    "timeout": 5,
    "retries": 3
  },
  
  "metrics": {
    "enabled": true,
    "endpoint": "/metrics",
    "format": "prometheus",
    "interval": 15
  },
  
  "backup": {
    "enabled": true,
    "paths": [
      "/etc/nginx",
      "/var/www"
    ],
    "exclude": [
      "*.log",
      "cache/*"
    ]
  }
}
```

## 3. Module Interface

### 3.1 C++ Module Interface

```cpp
// Module interface definition
class IStratosModule {
public:
    virtual ~IStratosModule() = default;
    
    // Lifecycle
    virtual bool initialize(const ModuleConfig& config) = 0;
    virtual bool shutdown() = 0;
    
    // State management
    virtual ModuleState getState() const = 0;
    virtual bool start() = 0;
    virtual bool stop() = 0;
    virtual bool pause() = 0;
    virtual bool resume() = 0;
    virtual bool restart() = 0;
    virtual bool reload() = 0;
    
    // Health & monitoring
    virtual HealthStatus healthCheck() = 0;
    virtual ModuleMetrics getMetrics() = 0;
    
    // Configuration
    virtual bool configure(const nlohmann::json& config) = 0;
    virtual nlohmann::json getConfig() const = 0;
    virtual nlohmann::json getSchema() const = 0;
    
    // Backup & restore
    virtual BackupResult backup(const std::string& path) = 0;
    virtual bool restore(const std::string& path) = 0;
    
    // Information
    virtual ModuleInfo getInfo() const = 0;
    virtual std::string getName() const = 0;
    virtual std::string getVersion() const = 0;
};
```

### 3.2 Module Information Structure

```cpp
struct ModuleInfo {
    std::string name;
    std::string version;
    std::string description;
    std::string author;
    std::string license;
    std::vector<std::string> capabilities;
    std::vector<PortMapping> ports;
    ModuleState state;
    std::chrono::system_clock::time_point installedAt;
    std::chrono::system_clock::time_point startedAt;
    nlohmann::json metadata;
};

struct PortMapping {
    std::string name;
    int port;
    std::string protocol; // "tcp" or "udp"
    bool enabled;
};

enum class ModuleState {
    UNINSTALLED,
    INSTALLED,
    CONFIGURING,
    STARTING,
    RUNNING,
    PAUSED,
    STOPPING,
    STOPPED,
    ERROR
};

struct HealthStatus {
    bool healthy;
    std::string status;
    std::string message;
    std::chrono::milliseconds responseTime;
    std::chrono::system_clock::time_point lastCheck;
    int consecutiveFailures;
};

struct ModuleMetrics {
    std::chrono::milliseconds uptime;
    uint64_t requests;
    uint64_t errors;
    double cpuUsage;
    double memoryUsage;
    std::map<std::string, double> customMetrics;
};
```

## 4. Built-in Modules

### 4.1 Nginx Module

```json
{
  "name": "nginx",
  "version": "1.25.3",
  "description": "High-performance HTTP server and reverse proxy",
  "category": "webserver",
  
  "config_schema": {
    "type": "object",
    "properties": {
      "worker_processes": {
        "type": "integer",
        "default": "auto",
        "description": "Number of worker processes"
      },
      "worker_connections": {
        "type": "integer",
        "default": 1024,
        "description": "Max connections per worker"
      },
      "keepalive_timeout": {
        "type": "integer",
        "default": 65,
        "description": "Keep-alive timeout in seconds"
      },
      "gzip": {
        "type": "boolean",
        "default": true,
        "description": "Enable gzip compression"
      },
      "ssl_protocols": {
        "type": "array",
        "items": {"type": "string"},
        "default": ["TLSv1.2", "TLSv1.3"],
        "description": "Enabled SSL protocols"
      },
      "server_blocks": {
        "type": "array",
        "items": {
          "type": "object",
          "properties": {
            "listen": {"type": "integer"},
            "server_name": {"type": "string"},
            "root": {"type": "string"},
            "ssl": {"type": "boolean"},
            "ssl_certificate": {"type": "string"},
            "ssl_certificate_key": {"type": "string"}
          }
        }
      }
    }
  }
}
```

### 4.2 Apache Module

```json
{
  "name": "apache",
  "version": "2.4.57",
  "description": "Apache HTTP Server",
  "category": "webserver",
  
  "config_schema": {
    "type": "object",
    "properties": {
      "listen_ports": {
        "type": "array",
        "items": {"type": "integer"},
        "default": [80, 443]
      },
      "server_admin": {
        "type": "string",
        "default": "admin@localhost"
      },
      "document_root": {
        "type": "string",
        "default": "/var/www/html"
      },
      "mpm": {
        "type": "string",
        "enum": ["prefork", "worker", "event"],
        "default": "event"
      },
      "modules": {
        "type": "array",
        "items": {"type": "string"},
        "default": ["mod_ssl", "mod_rewrite", "mod_proxy"]
      }
    }
  }
}
```

### 4.3 BIND DNS Module

```json
{
  "name": "bind",
  "version": "9.18.19",
  "description": "Berkeley Internet Name Domain DNS server",
  "category": "dns",
  
  "config_schema": {
    "type": "object",
    "properties": {
      "listen_addresses": {
        "type": "array",
        "items": {"type": "string"},
        "default": ["any"]
      },
      "listen_port": {
        "type": "integer",
        "default": 53
      },
      "forwarders": {
        "type": "array",
        "items": {"type": "string"},
        "default": ["8.8.8.8", "8.8.4.4"]
      },
      "allow_recursion": {
        "type": "array",
        "items": {"type": "string"},
        "default": ["localhost", "localnets"]
      },
      "zones": {
        "type": "array",
        "items": {
          "type": "object",
          "properties": {
            "name": {"type": "string"},
            "type": {"type": "string", "enum": ["master", "slave", "forward"]},
            "file": {"type": "string"},
            "masters": {"type": "array", "items": {"type": "string"}}
          }
        }
      }
    }
  }
}
```

### 4.4 PowerDNS Module

```json
{
  "name": "powerdns",
  "version": "4.8.2",
  "description": "PowerDNS authoritative nameserver",
  "category": "dns",
  
  "config_schema": {
    "type": "object",
    "properties": {
      "launch": {
        "type": "string",
        "default": "gmysql",
        "description": "Backend to launch"
      },
      "gmysql_host": {
        "type": "string",
        "default": "localhost"
      },
      "gmysql_port": {
        "type": "integer",
        "default": 3306
      },
      "gmysql_dbname": {
        "type": "string",
        "default": "powerdns"
      },
      "gmysql_user": {
        "type": "string",
        "default": "powerdns"
      },
      "api_enabled": {
        "type": "boolean",
        "default": true
      },
      "api_key": {
        "type": "string",
        "description": "API key for REST API"
      }
    }
  }
}
```

### 4.5 PostgreSQL Module

```json
{
  "name": "postgresql",
  "version": "16.1",
  "description": "PostgreSQL database server",
  "category": "database",
  
  "config_schema": {
    "type": "object",
    "properties": {
      "port": {
        "type": "integer",
        "default": 5432
      },
      "max_connections": {
        "type": "integer",
        "default": 100
      },
      "shared_buffers": {
        "type": "string",
        "default": "128MB"
      },
      "work_mem": {
        "type": "string",
        "default": "4MB"
      },
      "maintenance_work_mem": {
        "type": "string",
        "default": "64MB"
      },
      "wal_level": {
        "type": "string",
        "enum": ["minimal", "replica", "logical"],
        "default": "replica"
      },
      "listen_addresses": {
        "type": "string",
        "default": "localhost"
      },
      "ssl": {
        "type": "boolean",
        "default": true
      }
    }
  }
}
```

### 4.6 MySQL Module

```json
{
  "name": "mysql",
  "version": "8.2.0",
  "description": "MySQL database server",
  "category": "database",
  
  "config_schema": {
    "type": "object",
    "properties": {
      "port": {
        "type": "integer",
        "default": 3306
      },
      "bind_address": {
        "type": "string",
        "default": "127.0.0.1"
      },
      "max_connections": {
        "type": "integer",
        "default": 151
      },
      "innodb_buffer_pool_size": {
        "type": "string",
        "default": "128M"
      },
      "innodb_log_file_size": {
        "type": "string",
        "default": "64M"
      },
      "character_set_server": {
        "type": "string",
        "default": "utf8mb4"
      },
      "collation_server": {
        "type": "string",
        "default": "utf8mb4_unicode_ci"
      },
      "default_authentication_plugin": {
        "type": "string",
        "default": "caching_sha2_password"
      }
    }
  }
}
```

## 5. Module Scripts Specification

### 5.1 Script Interface

All module scripts follow a standard interface:

```bash
#!/bin/bash
# Script: install.sh
# Usage: ./install.sh [OPTIONS]

set -e

# Required functions
module_name=""
module_version=""
config_dir=""
data_dir=""
log_dir=""

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        --name)
            module_name="$2"
            shift 2
            ;;
        --version)
            module_version="$2"
            shift 2
            ;;
        --config-dir)
            config_dir="$2"
            shift 2
            ;;
        --data-dir)
            data_dir="$2"
            shift 2
            ;;
        --log-dir)
            log_dir="$2"
            shift 2
            ;;
        *)
            echo "Unknown option: $1"
            exit 1
            ;;
    esac
done

# Main logic
main() {
    echo "Installing $module_name v$module_version"
    
    # Implementation here
    return 0
}

main "$@"
```

### 5.2 Script Exit Codes

| Code | Meaning |
|------|---------|
| 0 | Success |
| 1 | General error |
| 2 | Configuration error |
| 3 | Dependency missing |
| 4 | Permission denied |
| 5 | Service already running |
| 6 | Service not running |
| 7 | Health check failed |
| 8 | Backup failed |
| 9 | Restore failed |

### 5.3 Script Output Format

Scripts output JSON for programmatic consumption:

```bash
# Success
echo '{"status": "success", "message": "Installation complete", "data": {...}}'

# Error
echo '{"status": "error", "message": "Failed to install", "error_code": "DEP_MISSING"}' >&2
exit 3
```

## 6. Module Lifecycle

### 6.1 Installation Flow

```mermaid
sequenceDiagram
    participant U as User
    participant SM as Strato Module Manager
    participant MS as Module Script
    participant FS as File System
    participant DB as Database
    
    U->>SM: Install module
    SM->>SM: Validate manifest
    SM->>SM: Check dependencies
    SM->>SM: Download module
    SM->>FS: Extract files
    SM->>MS: Run install.sh
    MS->>FS: Create directories
    MS->>FS: Copy binaries
    MS->>FS: Set permissions
    MS-->>SM: Installation complete
    SM->>DB: Register module
    SM->>SM: Load module
    SM-->>U: Module installed
```

### 6.2 Configuration Flow

```mermaid
sequenceDiagram
    participant U as User
    participant SM as Strato Module Manager
    participant M as Module
    participant FS as File System
    
    U->>SM: Request setup UI
    SM->>M: Get configuration schema
    M-->>SM: Return schema.json
    SM-->>U: Render setup form
    
    U->>SM: Submit configuration
    SM->>SM: Validate configuration
    SM->>M: Apply configuration
    M->>FS: Write config files
    M->>M: Reload configuration
    M-->>SM: Configuration applied
    SM-->>U: Success
```

### 6.3 Deployment Flow

```mermaid
sequenceDiagram
    participant U as User
    participant SM as Strato Module Manager
    participant M as Module
    participant VM as VM Instance
    participant D as Domain
    
    U->>SM: Deploy module
    SM->>SM: Validate target (VM/Domain)
    SM->>M: Run deploy.sh
    M->>VM: Check prerequisites
    M->>D: Configure DNS (if needed)
    M->>M: Configure firewall
    M->>M: Start service
    M->>M: Health check
    M-->>SM: Deployment complete
    SM-->>U: Module deployed
```

## 7. Module Integration Examples

### 7.1 Nginx + Domain + SSL Integration

```cpp
class NginxDeployment {
public:
    struct DeploymentConfig {
        std::string domainName;
        std::string webroot;
        std::string vmInstanceId;
        bool enableSSL;
        std::string sslEmail;
        bool enableRedirect;
    };
    
    bool deploy(const DeploymentConfig& config) {
        // 1. Verify domain exists and points to VM
        if (!verifyDomain(config.domainName, config.vmInstanceId)) {
            return false;
        }
        
        // 2. Install nginx module if not present
        if (!moduleManager.isInstalled("nginx")) {
            moduleManager.install("nginx");
        }
        
        // 3. Configure nginx server block
        nlohmann::json serverBlock = {
            {"listen", 80},
            {"server_name", config.domainName},
            {"root", config.webroot}
        };
        
        if (config.enableSSL) {
            // 4. Request SSL certificate
            auto cert = certManager.requestCertificate(
                config.domainName,
                config.sslEmail
            );
            
            serverBlock["listen"] = 443;
            serverBlock["ssl"] = true;
            serverBlock["ssl_certificate"] = cert.certPath;
            serverBlock["ssl_certificate_key"] = cert.keyPath;
            
            if (config.enableRedirect) {
                serverBlock["redirect_http_to_https"] = true;
            }
        }
        
        // 5. Apply nginx configuration
        moduleManager.configure("nginx", {{"server_blocks", {serverBlock}}});
        
        // 6. Reload nginx
        moduleManager.reload("nginx");
        
        // 7. Verify deployment
        return moduleManager.healthCheck("nginx").healthy;
    }
};
```

### 7.2 Module Checklist Installation

```cpp
class ModuleInstaller {
public:
    struct ModuleSelection {
        std::string name;
        nlohmann::json config;
        bool enabled;
    };
    
    bool installModules(const std::vector<ModuleSelection>& modules,
                       const std::string& vmInstanceId) {
        for (const auto& module : modules) {
            if (!module.enabled) continue;
            
            // Install module
            if (!moduleManager.install(module.name)) {
                logError("Failed to install " + module.name);
                return false;
            }
            
            // Apply custom configuration
            if (!module.config.empty()) {
                moduleManager.configure(module.name, module.config);
            }
            
            // Deploy to VM
            if (!moduleManager.deploy(module.name, vmInstanceId)) {
                logError("Failed to deploy " + module.name);
                return false;
            }
        }
        
        return true;
    }
};

// Usage example
void setupWebServer() {
    ModuleInstaller installer(moduleManager);
    
    std::vector<ModuleInstaller::ModuleSelection> modules = {
        {"nginx", {
            {"worker_processes", "auto"},
            {"gzip", true}
        }, true},
        {"postgresql", {
            {"max_connections", 200},
            {"shared_buffers", "256MB"}
        }, true},
        {"redis", {}, false}  // Not selected
    };
    
    installer.installModules(modules, "vm-12345");
}
```

## 8. Module Communication

### 8.1 Inter-Module Communication

```cpp
class ModuleBus {
public:
    void publish(const std::string& topic, const nlohmann::json& data);
    void subscribe(const std::string& topic,
                  std::function<void(const nlohmann::json&)> callback);
    void unsubscribe(const std::string& topic, const std::string& subscriberId);
    
private:
    std::map<std::string, std::vector<Subscriber>> subscribers;
    std::mutex mutex;
};

// Example: Nginx module subscribes to certificate updates
moduleBus.subscribe("certificate.renewed", [](const nlohmann::json& data) {
    std::string certPath = data["cert_path"];
    std::string keyPath = data["key_path"];
    
    // Update nginx configuration and reload
    updateNginxSslConfig(certPath, keyPath);
    reloadNginx();
});
```

## 9. Module Versioning

Stratos follows semantic versioning for modules:

- **Major version**: Breaking changes in module interface
- **Minor version**: New features, backward compatible
- **Patch version**: Bug fixes, backward compatible

Module compatibility matrix:

```json
{
  "stratos_version": "1.0.0",
  "compatible_modules": {
    "nginx": ">=1.0.0 <2.0.0",
    "apache": ">=1.0.0 <2.0.0",
    "postgresql": ">=1.0.0 <2.0.0"
  }
}
```

## 10. Module Discovery

Modules can be discovered from:

1. Local module directory
2. Stratos module repository
3. Custom module repositories

```json
{
  "repositories": [
    {
      "name": "official",
      "url": "https://modules.stratos.io/v1",
      "enabled": true
    },
    {
      "name": "community",
      "url": "https://community-modules.stratos.io",
      "enabled": true
    }
  ]
}
```
