#!/bin/bash
set -e
echo "=== MDRead Build Script ==="

# Set Qt path - adjust to your Qt installation
QT_DIR="${QT_DIR:-/opt/Qt/6.5.0/gcc_64}"

# Check prerequisites
command -v cmake >/dev/null 2>&1 || { echo "ERROR: cmake not found"; exit 1; }
command -v g++ >/dev/null 2>&1 || { echo "ERROR: g++ not found"; exit 1; }

# Create build directory
mkdir -p build && cd build

# Configure
echo "[1/2] Configuring..."
cmake .. -DCMAKE_PREFIX_PATH="$QT_DIR" -DCMAKE_BUILD_TYPE=Release

# Build
echo "[2/2] Building..."
cmake --build . --parallel $(nproc)

echo ""
echo "=== Build successful! ==="
echo "Binary: build/MDRead"
