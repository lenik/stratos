# Stratos Quick Start Guide

Get up and running with Stratos in 5 minutes!

## Prerequisites

### System Requirements
- Linux (Debian 11+, Ubuntu 20.04+)
- GCC 9+ or Clang 10+
- CMake 3.16+
- 1GB RAM minimum
- 1GB disk space

### Install Dependencies

```bash
# Debian/Ubuntu
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    libssl-dev \
    libsqlite3-dev \
    libcurl4-openssl-dev \
    nlohmann-json3-dev \
    git
```

## Build Stratos

### 1. Clone Repository (if needed)
```bash
git clone https://github.com/stratos/stratos.git
cd stratos
```

### 2. Build
```bash
# Quick build (Release mode)
./build.sh

# Or debug build
./build.sh --debug

# Or clean build
./build.sh --clean
```

### 3. Verify Build
```bash
ls -la build/bin/
# Should show: stratos-core  stratos-cli
```

## Run Stratos

### Option 1: Run from Build Directory
```bash
# Start the server
./build/bin/stratos-core

# In another terminal, use CLI
./build/bin/stratos-cli version
./build/bin/stratos-cli status
./build/bin/stratos-cli --help
```

### Option 2: Install System-Wide
```bash
# Install
sudo ./install.sh --prefix /opt/strato

# Start service
sudo systemctl start stratos

# Enable on boot
sudo systemctl enable stratos

# Check status
sudo systemctl status stratos

# Use CLI
stratos-cli version
stratos-cli status
```

## Test the Installation

### 1. Test CLI
```bash
stratos-cli version
# Output: Stratos CLI v1.0.0

stratos-cli status
# Output: System status information

stratos-cli help
# Output: Available commands
```

### 2. Test Web Server
```bash
# Health check
curl http://localhost:8080/api/v1/health

# Status
curl http://localhost:8080/api/v1/status

# List domains (placeholder)
curl http://localhost:8080/api/v1/domains
```

### 3. Test HTTPS
```bash
# Note: Self-signed certificate, use -k
curl -k https://localhost:8443/api/v1/health
```

## Common Commands

### CLI Commands
```bash
# Version
stratos-cli version

# Status
stratos-cli status

# Help
stratos-cli help
stratos-cli help <command>

# Configuration
stratos-cli config validate
stratos-cli config get core.listen_port
stratos-cli config set core.log_level DEBUG

# Backup
stratos-cli backup create
stratos-cli backup list
stratos-cli backup restore <backup-id>

# Modules
stratos-cli module list
stratos-cli module install nginx
stratos-cli module start nginx
stratos-cli module stop nginx
stratos-cli module health

# Domains
stratos-cli domain list
stratos-cli domain register example.com

# VMs
stratos-cli vm list
stratos-cli vm create --provider aws --type t2.micro

# Health
stratos-cli health check
```

### API Endpoints
```bash
# Health check
curl http://localhost:8080/api/v1/health

# System status
curl http://localhost:8080/api/v1/status

# List domains
curl http://localhost:8080/api/v1/domains

# Create domain
curl -X POST http://localhost:8080/api/v1/domains \
  -H "Content-Type: application/json" \
  -d '{"name": "example.com"}'

# List certificates
curl http://localhost:8080/api/v1/certificates

# List VMs
curl http://localhost:8080/api/v1/vms

# List modules
curl http://localhost:8080/api/v1/modules
```

## Configuration

### Main Config File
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
```

### Change Log Level
```bash
# Edit config
sudo nano /opt/strato/etc/stratos.conf

# Or use CLI
stratos-cli config set core.log_level DEBUG

# Restart service
sudo systemctl restart stratos
```

## Logs and Monitoring

### View Logs
```bash
# Main log
sudo tail -f /opt/strato/var/log/stratos.log

# Or use journalctl if using systemd
sudo journalctl -u stratos -f
```

### Check Health
```bash
# CLI health check
stratos-cli health check

# API health check
curl http://localhost:8080/api/v1/health
```

## Troubleshooting

### Build Fails
```bash
# Missing dependencies
sudo apt-get install -y build-essential cmake libssl-dev libsqlite3-dev libcurl4-openssl-dev

# Clean and rebuild
./build.sh --clean
./build.sh
```

### Port Already in Use
```bash
# Check what's using the port
sudo lsof -i :8080
sudo lsof -i :8443

# Change port in config
stratos-cli config set core.listen_port 9080
```

### Service Won't Start
```bash
# Check logs
sudo journalctl -u stratos -n 50

# Check config
stratos-cli config validate

# Test manual start
sudo -u strato /opt/strato/bin/stratos-core
```

### Permission Denied
```bash
# Fix permissions
sudo chown -R strato:strato /opt/strato
sudo chmod 755 /opt/strato/bin/*
```

## Next Steps

### 1. Read the Documentation
- [README.md](README.md) - Project overview
- [TECHNICAL_SPECIFICATION.md](TECHNICAL_SPECIFICATION.md) - Technical details
- [MODULE_SPECIFICATION.md](MODULE_SPECIFICATION.md) - Module development
- [PROJECT_STRUCTURE.md](PROJECT_STRUCTURE.md) - Project layout

### 2. Install Modules
```bash
# Install nginx module
stratos-cli module install nginx

# Configure nginx
stratos-cli module configure nginx

# Start nginx
stratos-cli module start nginx
```

### 3. Manage Domains
```bash
# Register domain
stratos-cli domain register example.com

# Setup SSL
stratos-cli certificate request example.com
```

### 4. Deploy VMs
```bash
# Create VM
stratos-cli vm create --provider aws --type t2.micro

# Start VM
stratos-cli vm start i-12345678
```

## Development

### Format Code
```bash
cmake --build . --target format
```

### Run Tests
```bash
cd build
ctest --verbose
```

### Generate Docs
```bash
cmake --build . --target docs
```

## Getting Help

- **Documentation**: See `docs/` directory
- **Issues**: GitHub Issues
- **Community**: Discord/Slack (links in README)

## Uninstall

```bash
# Stop service
sudo systemctl stop stratos
sudo systemctl disable stratos

# Remove files
sudo rm -rf /opt/strato
sudo rm /etc/systemd/system/stratos.service
sudo rm /usr/local/bin/stratos-cli

# Reload systemd
sudo systemctl daemon-reload
```

---

**That's it! You're now running Stratos! 🚀**

For more information, see the full documentation in the `docs/` directory.
