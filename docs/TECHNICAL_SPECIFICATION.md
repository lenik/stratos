# Stratos Technical Specification

## 1. Executive Summary

Stratos is a comprehensive server management platform designed to manage multiple domains, virtual machines, IP addresses, and pluggable service modules through a unified interface. Built in C++ with an embedded web interface, it provides automated certificate management, multi-cloud VM orchestration, and modular service deployment.

## 2. System Architecture

### 2.1 High-Level Architecture

```mermaid
graph TB
    subgraph Core [Stratos Core]
        A[Embedded Web Server<br/>CivetWeb]
        B[Core Engine<br/>C++17]
        C[Module Manager]
        D[Certificate Manager<br/>libacme++/UACME]
    end
    
    subgraph Domain [Domain Management]
        E[Domain Registry]
        F[DNS Manager]
        G[Cert Automation]
    end
    
    subgraph VM [VM Management]
        H[VM Orchestrator]
        I[Cloud Adapters]
    end
    
    subgraph IP [IP Management]
        J[IP Pool Manager]
        K[Cloud IP Adapters]
    end
    
    subgraph Modules [Pluggable Modules]
        L[Nginx Module]
        M[Apache Module]
        N[Database Modules]
        O[DNS Modules]
    end
    
    subgraph External [External Services]
        P[Namecheap/GoDaddy]
        Q[AWS/GCP/Aliyun]
        R[Certificate Authorities]
    end
    
    A --> B
    B --> C
    B --> D
    C --> L
    C --> M
    C --> N
    C --> O
    B --> E
    B --> H
    B --> J
    E --> F
    E --> G
    H --> I
    J --> K
    E --> P
    I --> Q
    G --> R
```

### 2.2 Component Overview

| Component | Technology | Purpose |
|-----------|------------|---------|
| Core Engine | C++17 | Main application logic, event loop, configuration |
| Web Interface | CivetWeb + HTML5/JS | Embedded HTTP/HTTPS server, REST API, UI |
| Module System | Dynamic Libraries (.so/.dll) | Pluggable service modules |
| Certificate Manager | libacme++/UACME | ACME protocol, Let's Encrypt integration |
| Domain Manager | REST APIs | Domain registration, DNS, renewal |
| VM Manager | Cloud SDKs | Multi-cloud VM lifecycle |
| IP Manager | Cloud APIs | IP address allocation and management |

## 3. Core Engine

### 3.1 System Requirements

- **Operating System**: Linux (Debian 11+, Ubuntu 20.04+), FreeBSD
- **Compiler**: GCC 9+ or Clang 10+ with C++17 support
- **Memory**: Minimum 512MB, Recommended 2GB+
- **Storage**: 500MB base + module storage
- **Network**: IPv4/IPv6, outbound HTTPS for API calls

### 3.2 Directory Structure

```
/opt/strato/
├── bin/                    # Executables
│   ├── stratos-core        # Main binary
│   └── stratos-cli         # Command-line interface
├── lib/                    # Shared libraries
│   └── modules/            # Pluggable modules
├── etc/                    # Configuration
│   ├── stratos.conf        # Main configuration
│   ├── modules/            # Module configurations
│   ├── domains/            # Domain configurations
│   └── certs/              # Certificate storage
├── var/                    # Runtime data
│   ├── log/                # Log files
│   ├── run/                # PID files, sockets
│   ├── cache/              # Temporary cache
│   └── backup/             # Module backups
└── share/                  # Static assets
    └── web/                # Web UI files
```

### 3.3 Configuration File Format

```ini
# /opt/strato/etc/stratos.conf

[core]
listen_port = 8080
listen_port_ssl = 8443
admin_email = admin@example.com
data_dir = /opt/strato/var
log_level = info

[web]
document_root = /opt/strato/share/web
enable_ssl = true
ssl_cert = /opt/strato/etc/certs/stratos.crt
ssl_key = /opt/strato/etc/certs/stratos.key

[domain]
auto_renew_days = 30
default_registrar = namecheap
dns_propagation_check = true

[vm]
default_provider = aws
health_check_interval = 60

[modules]
module_dir = /opt/strato/lib/modules
sandbox_image = strato-sandbox:bullseye
```

### 3.4 Database Schema

Stratos uses SQLite for local state management:

```sql
-- Domains table
CREATE TABLE domains (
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

-- Domain DNS records
CREATE TABLE dns_records (
    id INTEGER PRIMARY KEY,
    domain_id INTEGER REFERENCES domains(id),
    type VARCHAR(10),
    name VARCHAR(255),
    value TEXT,
    ttl INTEGER,
    priority INTEGER,
    UNIQUE(domain_id, type, name, value)
);

-- Certificates table
CREATE TABLE certificates (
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

-- VM instances table
CREATE TABLE vm_instances (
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
);

-- IP addresses table
CREATE TABLE ip_addresses (
    id INTEGER PRIMARY KEY,
    provider VARCHAR(50),
    ip_address VARCHAR(45),
    allocation_id VARCHAR(100),
    associated_instance_id INTEGER REFERENCES vm_instances(id),
    region VARCHAR(50),
    status VARCHAR(20)
);

-- Modules table
CREATE TABLE modules (
    id INTEGER PRIMARY KEY,
    name VARCHAR(100) UNIQUE NOT NULL,
    version VARCHAR(20),
    enabled BOOLEAN DEFAULT false,
    config JSON,
    installed_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Module instances
CREATE TABLE module_instances (
    id INTEGER PRIMARY KEY,
    module_id INTEGER REFERENCES modules(id),
    name VARCHAR(100),
    vm_instance_id INTEGER REFERENCES vm_instances(id),
    domain_id INTEGER REFERENCES domains(id),
    status VARCHAR(20),
    config JSON,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
```

## 4. Domain Management System

### 4.1 Architecture

```mermaid
graph LR
    A[Domain Manager] --> B[Registrar Adapters]
    B --> C[Namecheap API]
    B --> D[GoDaddy API]
    B --> E[Custom Registrar]
    
    A --> F[DNS Manager]
    F --> G[Bind Module]
    F --> H[PowerDNS Module]
    F --> I[Cloud DNS]
    
    A --> J[Certificate Manager]
    J --> K[ACME Client]
    K --> L[Let's Encrypt]
    K --> M[ZeroSSL]
```

### 4.2 Registrar Integration

#### 4.2.1 Namecheap Integration

```cpp
class NamecheapAdapter : public DomainRegistrar {
public:
    NamecheapAdapter(const Config& config);
    
    std::vector<Domain> listDomains() override;
    Domain registerDomain(const DomainRegistration& req) override;
    bool renewDomain(const std::string& domain, int years) override;
    bool updateNameservers(const std::string& domain, 
                          const std::vector<std::string>& ns) override;
    std::vector<DnsRecord> getDnsRecords(const std::string& domain) override;
    bool updateDnsRecords(const std::string& domain,
                         const std::vector<DnsRecord>& records) override;
    DomainInfo getDomainInfo(const std::string& domain) override;
    
private:
    std::string apiEndpoint;
    std::string apiKey;
    std::string username;
    std::string clientIp;
    
    std::string buildRequest(const std::string& command,
                            const std::map<std::string, std::string>& params);
    pugi::xml_document sendRequest(const std::string& requestData);
};
```

#### 4.2.2 GoDaddy Integration

```cpp
class GoDaddyAdapter : public DomainRegistrar {
public:
    GoDaddyAdapter(const Config& config);
    
    std::vector<Domain> listDomains() override;
    Domain registerDomain(const DomainRegistration& req) override;
    bool renewDomain(const std::string& domain, int years) override;
    std::vector<DnsRecord> getDnsRecords(const std::string& domain) override;
    bool updateDnsRecords(const std::string& domain,
                         const std::vector<DnsRecord>& records) override;
    
private:
    std::string apiEndpoint;
    std::string apiKey;
    std::string apiSecret;
    
    nlohmann::json sendRequest(const std::string& method,
                               const std::string& endpoint,
                               const nlohmann::json& body = nullptr);
};
```

### 4.3 Certificate Management

#### 4.3.1 ACME Integration

```cpp
class CertificateManager {
public:
    CertificateManager(const Config& config);
    
    Certificate requestCertificate(const std::string& domain,
                                   const std::string& email,
                                   CertType type = CertType::DV);
    Certificate renewCertificate(const std::string& certId);
    bool revokeCertificate(const std::string& certId);
    std::vector<Certificate> listCertificates();
    CertificateInfo getCertificateInfo(const std::string& certId);
    void setupAutoRenewal(const std::string& certId, int daysBefore = 30);
    
private:
    std::unique_ptr<AcmeClient> acmeClient;
    std::string storagePath;
    
    bool validateDomainControl(const std::string& domain,
                               const std::string& challengeType);
    bool deployCertificate(const Certificate& cert,
                          const std::string& targetService);
};
```

#### 4.3.2 Certificate Lifecycle

```mermaid
sequenceDiagram
    participant U as User
    participant CM as Cert Manager
    participant AC as ACME Client
    participant CA as CA (Let's Encrypt)
    participant S as Service
    
    U->>CM: Request certificate
    CM->>AC: Initialize order
    AC->>CA: Create order
    CA-->>AC: Return challenges
    AC->>CM: Select challenge (HTTP-01)
    CM->>S: Deploy challenge file
    AC->>CA: Validate challenge
    CA-->>AC: Challenge valid
    AC->>CA: Finalize order
    CA-->>AC: Return certificate
    AC->>CM: Store certificate
    CM->>S: Deploy & reload
    CM->>CM: Schedule renewal
```

### 4.4 Expiration Monitoring

```cpp
class ExpirationMonitor {
public:
    ExpirationMonitor(Database& db);
    
    void startMonitoring();
    std::vector<ExpiringSoon> getExpiringDomains(int days = 30);
    std::vector<ExpiringSoon> getExpiringCerts(int days = 30);
    void sendAlerts();
    
private:
    Database& database;
    std::vector<AlertChannel> alertChannels;
    
    void checkDaily();
    void sendEmail(const std::string& recipient,
                   const std::string& subject,
                   const std::string& body);
    void sendWebhook(const nlohmann::json& payload);
};
```

## 5. VM Management System

### 5.1 Cloud Provider Abstraction

```cpp
class CloudProvider {
public:
    virtual ~CloudProvider() = default;
    
    virtual std::vector<VMInstance> listInstances() = 0;
    virtual VMInstance createInstance(const VMConfig& config) = 0;
    virtual void terminateInstance(const std::string& instanceId) = 0;
    virtual void startInstance(const std::string& instanceId) = 0;
    virtual void stopInstance(const std::string& instanceId) = 0;
    virtual void pauseInstance(const std::string& instanceId) = 0;
    virtual void resumeInstance(const std::string& instanceId) = 0;
    virtual void rebootInstance(const std::string& instanceId) = 0;
    virtual VMInstance getInstanceInfo(const std::string& instanceId) = 0;
    virtual std::vector<VMSize> listAvailableSizes() = 0;
    virtual std::vector<VMImage> listAvailableImages() = 0;
};
```

### 5.2 AWS Provider Implementation

```cpp
class AWSProvider : public CloudProvider {
public:
    AWSProvider(const AWSConfig& config);
    
    std::vector<VMInstance> listInstances() override;
    VMInstance createInstance(const VMConfig& config) override;
    void terminateInstance(const std::string& instanceId) override;
    void startInstance(const std::string& instanceId) override;
    void stopInstance(const std::string& instanceId) override;
    void pauseInstance(const std::string& instanceId) override;
    void resumeInstance(const std::string& instanceId) override;
    void rebootInstance(const std::string& instanceId) override;
    VMInstance getInstanceInfo(const std::string& instanceId) override;
    
private:
    std::string accessKeyId;
    std::string secretAccessKey;
    std::string region;
    
    Aws::EC2::EC2Client ec2Client;
    
    Aws::EC2::Model::RunInstancesRequest buildRunRequest(
        const VMConfig& config);
    VMInstance convertInstance(const Aws::EC2::Model::Instance& awsInst);
};
```

### 5.3 VM State Machine

```mermaid
stateDiagram-v2
    [*] --> Pending: Create
    Pending --> Running: Start
    Pending --> Failed: Error
    
    Running --> Stopped: Stop
    Running --> Paused: Pause
    Running --> Terminated: Terminate
    Running --> Rebooting: Reboot
    
    Stopped --> Running: Start
    Stopped --> Terminated: Terminate
    
    Paused --> Running: Resume
    Paused --> Terminated: Terminate
    
    Rebooting --> Running: Complete
    
    Terminated --> [*]
    Failed --> [*]
```

## 6. IP Address Management

### 6.1 IP Pool Management

```cpp
class IPManager {
public:
    IPManager(Database& db);
    
    std::vector<IPAddress> listAddresses();
    IPAddress allocateAddress(const std::string& provider,
                             const std::string& region);
    bool releaseAddress(const std::string& allocationId);
    bool associateAddress(const std::string& allocationId,
                         const std::string& instanceId);
    bool disassociateAddress(const std::string& associationId);
    IPAddress getAddressInfo(const std::string& allocationId);
    
private:
    Database& database;
    std::map<std::string, std::unique_ptr<CloudProvider>> providers;
};
```

## 7. Embedded Web Server

### 7.1 CivetWeb Integration

```cpp
class WebServer {
public:
    WebServer(const Config& config);
    
    void start();
    void stop();
    void registerHandler(const std::string& uri,
                        std::function<Response(Request)> handler);
    
private:
    struct mg_context* context;
    std::map<std::string, RequestHandler> handlers;
    
    static int requestHandler(struct mg_connection* conn, void* cbdata);
    Response handleRequest(Request& req);
    void serveStaticFiles(struct mg_connection* conn);
};
```

### 7.2 REST API Endpoints

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/v1/domains` | List all domains |
| POST | `/api/v1/domains` | Register new domain |
| GET | `/api/v1/domains/:id` | Get domain details |
| PUT | `/api/v1/domains/:id` | Update domain |
| DELETE | `/api/v1/domains/:id` | Delete domain |
| GET | `/api/v1/domains/:id/dns` | Get DNS records |
| PUT | `/api/v1/domains/:id/dns` | Update DNS records |
| POST | `/api/v1/certificates` | Request certificate |
| GET | `/api/v1/vms` | List VM instances |
| POST | `/api/v1/vms` | Create VM instance |
| POST | `/api/v1/vms/:id/start` | Start VM |
| POST | `/api/v1/vms/:id/stop` | Stop VM |
| GET | `/api/v1/ips` | List IP addresses |
| POST | `/api/v1/ips` | Allocate IP |
| GET | `/api/v1/modules` | List modules |
| POST | `/api/v1/modules/:name/install` | Install module |
| POST | `/api/v1/modules/:name/configure` | Configure module |

## 8. Security Considerations

### 8.1 Authentication & Authorization

```cpp
class AuthManager {
public:
    struct User {
        std::string id;
        std::string username;
        std::string passwordHash;
        std::string email;
        std::vector<std::string> roles;
        nlohmann::json permissions;
    };
    
    bool authenticate(const std::string& username,
                     const std::string& password);
    std::string createToken(const User& user);
    bool validateToken(const std::string& token);
    User getUserFromToken(const std::string& token);
    bool hasPermission(const User& user, const std::string& resource,
                      const std::string& action);
    
private:
    std::string jwtSecret;
    std::chrono::minutes tokenExpiry;
};
```

### 8.2 Security Measures

- HTTPS-only communication with TLS 1.3
- JWT-based authentication with short-lived tokens
- Role-based access control (RBAC)
- API rate limiting
- Input validation and sanitization
- SQL injection prevention (parameterized queries)
- Secure credential storage (encrypted at rest)
- Audit logging for all operations

## 9. Monitoring & Logging

### 9.1 Logging Architecture

```cpp
class Logger {
public:
    enum class Level { DEBUG, INFO, WARNING, ERROR, CRITICAL };
    
    void log(Level level, const std::string& component,
            const std::string& message);
    void setLogFile(const std::string& path);
    void setLogLevel(Level level);
    void rotateLogs();
    
private:
    Level currentLevel;
    std::ofstream logFile;
    std::mutex logMutex;
};
```

### 9.2 Health Checking

```cpp
class HealthChecker {
public:
    struct HealthStatus {
        std::string component;
        bool healthy;
        std::string message;
        std::chrono::milliseconds responseTime;
    };
    
    std::vector<HealthStatus> checkAll();
    HealthStatus checkComponent(const std::string& component);
    void registerCheck(const std::string& component,
                      std::function<HealthStatus()> check);
    
private:
    std::map<std::string, std::function<HealthStatus()>> checks;
};
```

## 10. Backup & Recovery

### 10.1 Backup Strategy

```cpp
class BackupManager {
public:
    BackupManager(const Config& config);
    
    BackupResult createBackup(const std::string& type);
    bool restoreBackup(const std::string& backupPath);
    std::vector<BackupInfo> listBackups();
    bool deleteBackup(const std::string& backupId);
    void scheduleBackup(const BackupSchedule& schedule);
    
private:
    std::string backupDir;
    int retentionDays;
    
    BackupResult backupDatabase();
    BackupResult backupConfigurations();
    BackupResult backupCertificates();
    BackupResult backupModuleData();
};
```

## 11. Performance Considerations

- Connection pooling for database and API calls
- Asynchronous I/O for network operations
- Caching layer for frequently accessed data
- Lazy loading for module initialization
- Background workers for long-running tasks
- Rate limiting for external API calls

## 12. Scalability

- Horizontal scaling through load balancers
- Stateless design for web tier
- Distributed cache support (Redis)
- Message queue for async operations (RabbitMQ/ZeroMQ)
- Database replication support
