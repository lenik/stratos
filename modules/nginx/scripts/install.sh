#!/bin/bash
# Nginx Module Installation Script

set -e

# Parse arguments
MODULE_NAME=""
MODULE_VERSION=""
CONFIG_DIR="/etc/nginx"
DATA_DIR="/var/www"
LOG_DIR="/var/log/nginx"

while [[ $# -gt 0 ]]; do
    case $1 in
        --name)
            MODULE_NAME="$2"
            shift 2
            ;;
        --version)
            MODULE_VERSION="$2"
            shift 2
            ;;
        --config-dir)
            CONFIG_DIR="$2"
            shift 2
            ;;
        --data-dir)
            DATA_DIR="$2"
            shift 2
            ;;
        --log-dir)
            LOG_DIR="$2"
            shift 2
            ;;
        *)
            echo "Unknown option: $1"
            exit 1
            ;;
    esac
done

echo "Installing $MODULE_NAME v$MODULE_VERSION"

# Check if running as root
if [ "$EUID" -ne 0 ]; then
    echo "Error: This script must be run as root"
    exit 1
fi

# Install system packages
echo "Installing system packages..."
apt-get update
apt-get install -y nginx

# Create directories
echo "Creating directories..."
mkdir -p "$CONFIG_DIR"
mkdir -p "$DATA_DIR"
mkdir -p "$LOG_DIR"
mkdir -p /etc/stratos/modules/nginx

# Set permissions
chown -R www-data:www-data "$DATA_DIR"
chown -R www-data:www-data "$LOG_DIR"

# Install configuration
echo "Installing configuration..."
cp -r "$(dirname "$0")/../config/"* "$CONFIG_DIR/" || true

# Create default web root
if [ ! -f "$DATA_DIR/index.html" ]; then
    cat > "$DATA_DIR/index.html" << 'EOF'
<!DOCTYPE html>
<html>
<head>
    <title>Welcome to Stratos</title>
</head>
<body>
    <h1>Welcome to Stratos</h1>
    <p>Nginx module installed successfully!</p>
</body>
</html>
EOF
fi

# Test configuration
echo "Testing nginx configuration..."
nginx -t

# Output result
echo '{"status": "success", "message": "Nginx installed successfully"}'

exit 0
