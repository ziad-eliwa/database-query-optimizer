#!/bin/bash

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

echo "=== Query Optimizer Build Script ==="
echo ""

if [ ! -f "CMakeLists.txt" ]; then
    echo "Error: CMakeLists.txt not found in current directory"
    exit 1
fi

echo "Cleaning old build directory..."
rm -rf "${BUILD_DIR}"

echo "Creating build directory..."
mkdir -p "${BUILD_DIR}"

echo "Running CMake configuration..."
cmake -B build -DCMAKE_BUILD_TYPE=Release

echo ""
echo "Building project..."
cmake --build build -j$(nproc)

echo ""
echo "=== Build successful! ==="
echo ""
echo "Run with:"
echo "  ./build/query-optimizer --query \"SELECT * FROM A, B, C WHERE A.id = B.id AND B.id = C.id\""
