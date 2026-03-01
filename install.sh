#!/bin/bash
# Stratos Installation Script

set -e

echo "==================================="
echo "Stratos Installation"
echo "==================================="
echo ""

# Check if running as root
if [ "$EUID" -ne 0 ]; then
    echo "Error: This script must be run as root"
    exit 1
fi

# Default installation directory
PREFIX="/opt/strato"

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        --prefix)
            PREFIX="$2"
            shift 2
            ;;
        *)
            echo "Unknown option: $1"
            exit 1
            ;;
    esac
done

echo "Installation prefix: $PREFIX"
echo ""

# Create directories
echo "Creating directories..."
mkdir -p "$PREFIX"/{bin,lib/modules,etc/modules,var/log,var/run,var/cache,var/backup,share/web}

# Create strato user
if ! id -u strato > /dev/null 2>&1; then
    echo "Creating strato user..."
    useradd -r -s /bin/false -d "$PREFIX" strato
fi

# Set permissions
chown -R strato:strato "$PREFIX"
chmod 755 "$PREFIX"

# Install binaries (from build directory)
if [ -d "build/bin" ]; then
    echo "Installing binaries..."
    cp build/bin/stratos-core "$PREFIX/bin/"
    cp build/bin/stratos-cli "$PREFIX/bin/"
    chmod +x "$PREFIX/bin/"*
fi

# Install libraries
if [ -d "build/lib" ]; then
    echo "Installing libraries..."
    cp build/lib/libstratos_*.a "$PREFIX/lib/" 2>/dev/null || true
    cp build/lib/*.so "$PREFIX/lib/" 2>/dev/null || true
    
    # Install modules
    if [ -d "build/lib/modules" ]; then
        cp build/lib/modules/*.so "$PREFIX/lib/modules/"
    fi
fi

# Install configuration
echo "Installing configuration..."
if [ -f "stratos.conf.example" ]; then
    cp stratos.conf.example "$PREFIX/etc/stratos.conf"
else
    cat > "$PREFIX/etc/stratos.conf" << 'EOF'
[core]
listen_port = 8080
listen_port_ssl = 8443
admin_email = admin@localhost
log_file = /opt/strato/var/log/stratos.log
log_level = INFO
database = /opt/strato/var/stratos.db
enable_ssl = true

[web]
document_root = /opt/strato/share/web
ssl_cert = /opt/strato/etc/certs/stratos.crt
ssl_key = /opt/strato/etc/certs/stratos.key

[domain]
auto_renew_days = 30
default_registrar = namecheap

[vm]
default_provider = aws
health_check_interval = 60

[modules]
module_dir = /opt/strato/lib/modules
sandbox_image = strato-sandbox:bullseye
EOF
fi

# Install systemd service
echo "Installing systemd service..."
cat > /etc/systemd/system/stratos.service << 'EOF'
[Unit]
Description=Stratos Server Management Platform
After=network.target

[Service]
Type=simple
User=strato
Group=strato
ExecStart=/opt/strato/bin/stratos-core
Restart=on-failure
RestartSec=10
LimitNOFILE=65536

[Install]
WantedBy=multi-user.target
EOF

# Reload systemd
systemctl daemon-reload

# Create symlinks
ln -sf "$PREFIX/bin/stratos-cli" /usr/local/bin/stratos-cli

echo ""
echo "Installation complete!"
echo ""
echo "Next steps:"
echo "1. Edit configuration: $PREFIX/etc/stratos.conf"
echo "2. Start Stratos: systemctl start stratos"
echo "3. Enable on boot: systemctl enable stratos"
echo "4. Check status: systemctl status stratos"
echo ""
echo "Web interface: https://localhost:8443"
echo "CLI: stratos-cli --help"
