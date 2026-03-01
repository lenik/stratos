# Stratos Project Structure

## Directory Layout

```
stratos/
├── README.md                          # Project overview
├── TODO.md                            # Comprehensive task tracking
├── PROJECT_STRUCTURE.md               # This file
├── CMakeLists.txt                     # Main CMake build configuration
├── build.sh                           # Build script
├── install.sh                         # Installation script
│
├── docs/                              # Documentation
│   ├── TECHNICAL_SPECIFICATION.md     # Technical specs
│   ├── MODULE_SPECIFICATION.md        # Module specs
│   ├── MODULE_TESTING_SPECIFICATION.md # Testing specs
│   ├── DEPLOYMENT_MIGRATION_GUIDE.md  # Migration guide
│   └── api/                           # API documentation
│
├── include/stratos/                   # Header files
│   ├── core/                          # Core components
│   │   ├── Configuration.hpp          # Configuration manager
│   │   ├── Logger.hpp                 # Logging system
│   │   ├── Database.hpp               # Database wrapper
│   │   ├── EventManager.hpp           # Event system
│   │   ├── ServiceManager.hpp         # Service management
│   │   └── ProcessManager.hpp         # Process management
│   ├── web/                           # Web components
│   │   ├── WebServer.hpp              # Embedded web server
│   │   ├── RestApi.hpp                # REST API
│   │   └── WebSocket.hpp              # WebSocket support
│   ├── domain/                        # Domain management
│   │   ├── DomainManager.hpp          # Domain manager
│   │   ├── DomainRegistrar.hpp        # Registrar interface
│   │   ├── DNSManager.hpp             # DNS management
│   │   └── CertificateManager.hpp     # Certificate management
│   ├── vm/                            # VM management
│   │   ├── VMManager.hpp              # VM manager
│   │   ├── CloudProvider.hpp          # Cloud provider interface
│   │   └── VMState.hpp                # VM state machine
│   ├── ip/                            # IP management
│   │   ├── IPManager.hpp              # IP manager
│   │   └── IPPool.hpp                 # IP pool management
│   ├── module/                        # Module system
│   │   ├── ModuleManager.hpp          # Module manager
│   │   ├── ModuleInterface.hpp        # Module interface
│   │   ├── ModuleRegistry.hpp         # Module registry
│   │   └── ScriptRunner.hpp           # Script execution
│   ├── security/                      # Security
│   │   ├── AuthManager.hpp            # Authentication
│   │   └── CertificateManager.hpp     # Certificate handling
│   ├── cli/                           # CLI tool
│   │   └── CLI.hpp                    # CLI interface
│   └── utils/                         # Utilities
│       └── Utils.hpp                  # Utility functions
│
├── src/                               # Source files
│   ├── main.cpp                       # Main entry point
│   ├── core/                          # Core implementations
│   │   ├── Configuration.cpp
│   │   ├── Logger.cpp
│   │   ├── Database.cpp
│   │   ├── EventManager.cpp
│   │   ├── ServiceManager.cpp
│   │   └── ProcessManager.cpp
│   ├── web/                           # Web implementations
│   │   ├── WebServer.cpp
│   │   ├── RestApi.cpp
│   │   └── WebSocket.cpp
│   ├── domain/                        # Domain implementations
│   │   ├── DomainManager.cpp
│   │   ├── DomainRegistrar.cpp
│   │   ├── DNSManager.cpp
│   │   ├── CertificateManager.cpp
│   │   ├── ExpirationMonitor.cpp
│   │   └── registrars/                # Registrar adapters
│   │       ├── NamecheapAdapter.cpp
│   │       └── GoDaddyAdapter.cpp
│   ├── vm/                            # VM implementations
│   │   ├── VMManager.cpp
│   │   ├── CloudProvider.cpp
│   │   ├── VMState.cpp
│   │   └── providers/                 # Cloud providers
│   │       ├── AWSProvider.cpp
│   │       ├── GCPProvider.cpp
│   │       └── AliyunProvider.cpp
│   ├── ip/                            # IP implementations
│   │   ├── IPManager.cpp
│   │   └── IPPool.cpp
│   ├── module/                        # Module implementations
│   │   ├── ModuleManager.cpp
│   │   ├── ModuleInterface.cpp
│   │   ├── ModuleRegistry.cpp
│   │   └── ScriptRunner.cpp
│   ├── security/                      # Security implementations
│   │   ├── AuthManager.cpp
│   │   └── CertificateManager.cpp
│   └── cli/                           # CLI implementations
│       ├── main.cpp                   # CLI entry point
│       ├── CLI.cpp
│       └── commands/                  # CLI commands
│           ├── VersionCommand.cpp
│           ├── StatusCommand.cpp
│           ├── ConfigCommand.cpp
│           ├── BackupCommand.cpp
│           ├── DomainCommand.cpp
│           ├── CertificateCommand.cpp
│           ├── VMCommand.cpp
│           ├── IPCommand.cpp
│           ├── ModuleCommand.cpp
│           └── HealthCommand.cpp
│
├── modules/                           # Pluggable modules
│   ├── nginx/                         # Nginx module
│   │   ├── manifest.json              # Module manifest
│   │   ├── src/                       # Module source
│   │   │   └── NginxModule.cpp
│   │   ├── scripts/                   # Lifecycle scripts
│   │   │   ├── install.sh
│   │   │   ├── uninstall.sh
│   │   │   ├── deploy.sh
│   │   │   ├── start.sh
│   │   │   ├── stop.sh
│   │   │   ├── restart.sh
│   │   │   ├── reload.sh
│   │   │   ├── pause.sh
│   │   │   ├── resume.sh
│   │   │   ├── health-check.sh
│   │   │   ├── backup.sh
│   │   │   ├── restore.sh
│   │   │   ├── web-access.sh
│   │   │   ├── firewall.sh
│   │   │   └── metrics.sh
│   │   ├── ui/                        # Web UI
│   │   │   ├── setup.html
│   │   │   ├── dashboard.html
│   │   │   ├── charts.js
│   │   │   └── styles.css
│   │   ├── config/                    # Configuration
│   │   │   ├── defaults.conf
│   │   │   ├── schema.json
│   │   │   └── templates/
│   │   └── tests/                     # Tests
│   │       ├── unit/
│   │       ├── integration/
│   │       └── e2e/
│   ├── apache/                        # Apache module
│   ├── bind/                          # BIND DNS module
│   ├── powerdns/                      # PowerDNS module
│   ├── postgresql/                    # PostgreSQL module
│   └── mysql/                         # MySQL module
│
├── tests/                             # Test suites
│   ├── unit/                          # Unit tests
│   ├── integration/                   # Integration tests
│   ├── e2e/                           # End-to-end tests
│   ├── fixtures/                      # Test fixtures
│   └── CMakeLists.txt                 # Test CMake config
│
├── tools/                             # Development tools
│   ├── convert-sqlite-to-pg.py        # Database migration
│   ├── generate-certificates.sh       # Certificate generation
│   └── module-scaffold.py             # Module generator
│
├── docker/                            # Docker files
│   ├── Dockerfile                     # Development environment
│   ├── docker-compose.yml             # Docker Compose
│   └── sandbox/                       # Test sandbox
│       └── Dockerfile
│
├── deployments/                       # Deployment configurations
│   ├── systemd/                       # Systemd service files
│   │   └── stratos.service
│   ├── kubernetes/                    # Kubernetes manifests
│   │   ├── deployment.yaml
│   │   ├── service.yaml
│   │   └── configmap.yaml
│   ├── ansible/                       # Ansible playbooks
│   │   └── install.yml
│   └── terraform/                     # Terraform configs
│       └── main.tf
│
├── extern/                            # External dependencies
│   └── civetweb/                      # CivetWeb web server
│
└── examples/                          # Example configurations
    ├── domain-registration.json
    ├── vm-deployment.json
    └── module-config.json
```

## Build System

### CMake Configuration

The project uses CMake 3.16+ with the following structure:

- **Main CMakeLists.txt**: Root configuration
- **tests/CMakeLists.txt**: Test configuration
- **Modules**: Built as shared libraries (.so)

### Build Targets

| Target | Type | Description |
|--------|------|-------------|
| stratos-core | Executable | Main server binary |
| stratos-cli | Executable | Command-line interface |
| stratos_core | Static Library | Core functionality |
| stratos_web | Static Library | Web server |
| stratos_domain | Static Library | Domain management |
| stratos_vm | Static Library | VM management |
| stratos_ip | Static Library | IP management |
| stratos_module | Static Library | Module system |
| module_nginx | Shared Library | Nginx module |
| module_apache | Shared Library | Apache module |
| module_postgresql | Shared Library | PostgreSQL module |

### Build Commands

```bash
# Build (Release mode)
./build.sh

# Build (Debug mode)
./build.sh --debug

# Clean build
./build.sh --clean

# Build and install
./build.sh --install --prefix /opt/strato
```

## Installation

### System Requirements

- **OS**: Linux (Debian 11+, Ubuntu 20.04+)
- **Compiler**: GCC 9+ or Clang 10+
- **CMake**: 3.16+
- **Dependencies**: OpenSSL, SQLite3, libcurl, nlohmann-json

### Installation Steps

```bash
# Build
./build.sh

# Install
sudo ./install.sh --prefix /opt/strato

# Start service
sudo systemctl start stratos

# Enable on boot
sudo systemctl enable stratos
```

## Configuration

### Main Configuration File

Location: `/opt/strato/etc/stratos.conf`

```ini
[core]
listen_port = 8080
listen_port_ssl = 8443
admin_email = admin@example.com
log_file = /opt/strato/var/log/stratos.log
log_level = INFO

[web]
document_root = /opt/strato/share/web
enable_ssl = true

[domain]
auto_renew_days = 30
default_registrar = namecheap

[modules]
module_dir = /opt/strato/lib/modules
```

## Module Development

### Creating a New Module

1. Create module directory structure:
```bash
mkdir -p modules/mymodule/{src,scripts,ui,config,tests}
```

2. Create manifest.json with module metadata

3. Implement IModule interface in C++

4. Create lifecycle scripts (install.sh, start.sh, etc.)

5. Build module:
```bash
cmake --build . --target module_mymodule
```

### Module Lifecycle Scripts

All modules must implement these scripts:

- `install.sh` - Install module dependencies
- `uninstall.sh` - Remove module
- `start.sh` - Start module service
- `stop.sh` - Stop module service
- `restart.sh` - Restart service
- `reload.sh` - Reload configuration
- `health-check.sh` - Health check
- `backup.sh` - Create backup
- `restore.sh` - Restore from backup

## Testing

### Running Tests

```bash
# Unit tests
cd build && ctest -R unit

# Integration tests
ctest -R integration

# All tests
ctest --verbose
```

### Test Coverage

```bash
# Generate coverage report
cmake --build . --target coverage
```

## Development Workflow

### Code Style

```bash
# Format code
cmake --build . --target format

# Or manually
clang-format -i src/**/*.cpp include/**/*.hpp
```

### Git Workflow

1. Create feature branch
2. Make changes
3. Format code
4. Run tests
5. Create pull request

## Deployment

### Docker Development

```bash
# Build development image
docker build -t stratos-dev -f docker/Dockerfile .

# Run container
docker run -it --rm stratos-dev
```

### Production Deployment

See `DEPLOYMENT_MIGRATION_GUIDE.md` for detailed deployment instructions.

## Monitoring

### Log Files

- Main log: `/opt/strato/var/log/stratos.log`
- Module logs: `/opt/strato/var/log/modules/*.log`
- Access log: `/opt/strato/var/log/access.log`

### Health Check

```bash
# CLI health check
stratos-cli health check

# API health check
curl https://localhost:8443/api/v1/health
```

## Troubleshooting

### Common Issues

1. **Build fails**: Check dependencies are installed
2. **Module won't load**: Check permissions and dependencies
3. **Port conflict**: Change port in configuration
4. **Database errors**: Check file permissions

### Getting Help

- Documentation: See docs/ directory
- Issues: GitHub Issues
- Community: Discord/Slack

## Contributing

See CONTRIBUTING.md for contribution guidelines.

## License

MIT License - See LICENSE file for details.
