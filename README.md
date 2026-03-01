# Stratos Server Management Platform

**Stratos** is a comprehensive server management platform with domain management, VM orchestration, certificate automation, and a pluggable module system. Now featuring a native **wxWidgets GUI application**!

## Quick Links

- **[QUICKSTART.md](QUICKSTART.md)** - Get started in 5 minutes
- **[GUI_GUIDE.md](GUI_GUIDE.md)** - GUI application guide (NEW!)
- **[TECHNICAL_SPECIFICATION.md](TECHNICAL_SPECIFICATION.md)** - Technical architecture
- **[TODO.md](TODO.md)** - Development roadmap

## Features

### 🖥️ Native GUI Application
- Modern ribbon-based interface
- Dashboard with real-time statistics
- Domain, VM, module, and certificate management
- Built with wxWidgets 3.0+

### 🌐 Web Interface
- Embedded HTTP/HTTPS server (CivetWeb)
- RESTful API
- Browser-based management

### 🔧 CLI Tool
- Command-line interface
- Scripting support
- All management features

### 🧩 Pluggable Modules
- Nginx, Apache, BIND, PowerDNS
- PostgreSQL, MySQL
- Easy module development

## Building with Meson

### Install Dependencies

```bash
# Debian/Ubuntu
sudo apt-get install -y \
    libwxgtk3.0-gtk3-dev \
    libcurl4-openssl-dev \
    nlohmann-json3-dev \
    libssl-dev \
    libsqlite3-dev \
    meson ninja-build
```

### Build

```bash
# Quick build
./build-meson.sh

# Debug build
./build-meson.sh --debug

# Build and install
./build-meson.sh --install
```

### Run

```bash
# GUI application
./builddir/stratos-gui

# Headless server
./builddir/stratos-core

# CLI tool
./builddir/stratos-cli
```

## Documentation Index

### 1. [Technical Specification](TECHNICAL_SPECIFICATION.md)

Complete technical overview of the Stratos system including:

- **System Architecture**: High-level component design and interactions
- **Core Engine**: System requirements, directory structure, configuration
- **Domain Management**: Registrar integration, DNS, certificate automation
- **VM Management**: Multi-cloud VM orchestration (AWS, GCP, Aliyun)
- **IP Management**: IP address allocation and management
- **Module System**: Pluggable architecture overview
- **Web Interface**: CivetWeb embedded server, REST API
- **Security**: Authentication, authorization, security measures
- **Database Schema**: SQLite schema for state management

**Key Sections:**
- Architecture diagrams
- Component specifications
- API endpoint documentation
- Security considerations
- Performance and scalability

### 2. [Module Specification](MODULE_SPECIFICATION.md)

Detailed specification for Stratos modules:

- **Module Architecture**: Structure, manifest format, interface definitions
- **Built-in Modules**: nginx, apache, BIND, PowerDNS, PostgreSQL, MySQL
- **Module Scripts**: Installation, deployment, lifecycle management
- **Configuration**: Schema validation, UI setup
- **Integration**: Domain, SSL, and VM integration examples
- **Module Lifecycle**: Installation, configuration, deployment flows

**Key Sections:**
- Module manifest JSON schema
- C++ module interface (IStratosModule)
- Script specifications and exit codes
- Configuration schemas for each builtin module
- Integration examples with code

### 3. [Module Testing Specification](MODULE_TESTING_SPECIFICATION.md)

Comprehensive testing framework for modules:

- **Test Environment**: Docker sandbox (strato-sandbox:bullseye)
- **Test Framework**: Python/pytest-based testing
- **Unit Tests**: Configuration validation, script testing
- **Integration Tests**: HTTP, SSL, reverse proxy testing
- **End-to-End Tests**: Deployment, backup/restore, health checks
- **CI/CD Integration**: Automated testing workflows
- **Coverage Requirements**: Minimum coverage standards

**Key Sections:**
- Docker sandbox configuration
- Test base classes and utilities
- Example test suites for nginx module
- Test execution and reporting
- Continuous integration setup

### 4. [Deployment Migration Guide](DEPLOYMENT_MIGRATION_GUIDE.md)

Complete guide for deploying and migrating Stratos:

- **Migration Scenarios**: Version upgrades, server moves, cloud migrations
- **Pre-Migration**: Checklists, backup procedures, verification
- **Version Upgrades**: Minor and major version upgrade procedures
- **Server Migration**: Same architecture and cross-platform migration
- **Cloud Migration**: AWS to GCP, multi-cloud synchronization
- **Module Migration**: Module backup/restore, version migration
- **Database Migration**: SQLite to PostgreSQL migration
- **Rollback Procedures**: Emergency rollback steps
- **Troubleshooting**: Common issues and solutions

**Key Sections:**
- Step-by-step migration scripts
- Cloud provider migration examples
- Database migration procedures
- Post-migration verification
- Troubleshooting guide

## Quick Reference

### Core Commands

```bash
# Installation
./install.sh --prefix /opt/strato

# Backup
stratos-cli backup create --all --output /path/to/backup

# Module Management
stratos-cli module install nginx
stratos-cli module configure nginx --config config.json
stratos-cli module start nginx

# Domain Management
stratos-cli domain register example.com
stratos-cli domain cert-request example.com

# VM Management
stratos-cli vm create --provider aws --type t2.micro
stratos-cli vm start vm-12345

# Health Checks
stratos-cli health check --all
```

### Directory Structure

```
/opt/strato/
├── bin/              # Executables
├── lib/              # Libraries and modules
├── etc/              # Configuration
├── var/              # Runtime data
└── share/            # Static assets
```

### Module Structure

```
modules/nginx/
├── manifest.json     # Module metadata
├── libnginx-module.so
├── scripts/          # Lifecycle scripts
├── ui/               # Web interface
├── config/           # Configuration
└── tests/            # Test suites
```

### Configuration Example

```ini
[core]
listen_port = 8080
listen_port_ssl = 8443
admin_email = admin@example.com

[domain]
auto_renew_days = 30
default_registrar = namecheap

[vm]
default_provider = aws
health_check_interval = 60

[modules]
module_dir = /opt/strato/lib/modules
sandbox_image = strato-sandbox:bullseye
```

## Architecture Overview

```
┌─────────────────────────────────────────────────────────┐
│                  Stratos Platform                        │
├─────────────────────────────────────────────────────────┤
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐     │
│  │   Domain    │  │     VM      │  │     IP      │     │
│  │  Management │  │  Management │  │  Management │     │
│  └──────┬──────┘  └──────┬──────┘  └──────┬──────┘     │
│         │                │                │             │
│         └────────────────┼────────────────┘             │
│                          │                              │
│              ┌───────────┴───────────┐                 │
│              │   Core Engine (C++)   │                 │
│              └───────────┬───────────┘                 │
│                          │                              │
│         ┌────────────────┼────────────────┐            │
│         │                │                │            │
│  ┌──────┴──────┐  ┌──────┴──────┐  ┌──────┴──────┐    │
│  │   Nginx     │  │  PostgreSQL │  │    BIND     │    │
│  │   Module    │  │   Module    │  │   Module    │    │
│  └─────────────┘  └─────────────┘  └─────────────┘    │
│                                                         │
│              ┌─────────────────────┐                   │
│              │  Embedded Web UI    │                   │
│              │    (CivetWeb)       │                   │
│              └─────────────────────┘                   │
└─────────────────────────────────────────────────────────┘
```

## Module Integration Flow

```
User Request → Web UI → Core Engine → Module Manager
                                      │
                                      ├─→ Validate Manifest
                                      ├─→ Check Dependencies
                                      ├─→ Install Module
                                      ├─→ Configure
                                      └─→ Deploy & Start
```

## Certificate Lifecycle

```
Request → Validate → Issue → Deploy → Monitor → Renew
```

## Support & Resources

- **Issue Tracker**: [GitHub Issues](https://github.com/stratos/stratos/issues)
- **Module Repository**: [Stratos Modules](https://modules.stratos.io)
- **Documentation**: [docs.stratos.io](https://docs.stratos.io)
- **Community**: [Discord](https://discord.gg/stratos)

## Version Information

| Document | Version | Last Updated |
|----------|---------|--------------|
| Technical Specification | 1.0.0 | 2026-03-01 |
| Module Specification | 1.0.0 | 2026-03-01 |
| Module Testing Specification | 1.0.0 | 2026-03-01 |
| Deployment Migration Guide | 1.0.0 | 2026-03-01 |

## Contributing

To contribute to Stratos documentation:

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Submit a pull request

For module development, see the Module Specification for detailed guidelines.

## License

Stratos is released under the MIT License. See LICENSE file for details.
