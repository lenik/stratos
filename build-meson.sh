#!/bin/bash
# Stratos Meson Build Script

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Default values
BUILD_TYPE="release"
BUILD_DIR="build"
CLEAN=false
INSTALL=false
PREFIX="/opt/strato"

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        --debug)
            BUILD_TYPE="debug"
            shift
            ;;
        --clean)
            CLEAN=true
            shift
            ;;
        --install)
            INSTALL=true
            shift
            ;;
        --prefix)
            PREFIX="$2"
            shift 2
            ;;
        --help)
            echo "Usage: $0 [OPTIONS]"
            echo ""
            echo "Options:"
            echo "  --debug       Build in debug mode"
            echo "  --clean       Clean build directory"
            echo "  --install     Install after build"
            echo "  --prefix DIR  Installation prefix (default: /opt/strato)"
            echo "  --help        Show this help"
            exit 0
            ;;
        *)
            echo "Unknown option: $1"
            exit 1
            ;;
    esac
done

echo "==================================="
echo "Stratos Meson Build System"
echo "==================================="
echo "Build type: $BUILD_TYPE"
echo "Install: $INSTALL"
echo "Prefix: $PREFIX"
echo ""

# Check dependencies
echo "Checking dependencies..."
command -v meson >/dev/null 2>&1 || { echo "Meson is required but not installed."; exit 1; }
command -v ninja >/dev/null 2>&1 || { echo "Ninja is required but not installed."; exit 1; }

# Clean if requested
if [ "$CLEAN" = true ]; then
    echo "Cleaning build directory..."
    rm -rf "$BUILD_DIR"
fi

# Setup build directory
echo "Configuring..."
if [ -d "$BUILD_DIR" ]; then
    meson setup "$BUILD_DIR" \
        --buildtype="$BUILD_TYPE" \
        --prefix="$PREFIX" \
        --wipe
else
    meson setup "$BUILD_DIR" \
        --buildtype="$BUILD_TYPE" \
        --prefix="$PREFIX"
fi

# Build
echo ""
echo "Building..."
ninja -C "$BUILD_DIR"

# Install if requested
if [ "$INSTALL" = true ]; then
    echo ""
    echo "Installing to $PREFIX..."
    sudo meson install -C "$BUILD_DIR"
fi

echo ""
echo "Build complete!"
echo ""
echo "Binaries are in: $SCRIPT_DIR/$BUILD_DIR/"
echo ""
echo "To run tests:"
echo "  meson test -C $BUILD_DIR"
echo ""
echo "To run GUI:"
echo "  ./$BUILD_DIR/stratos-gui"
