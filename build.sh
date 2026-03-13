#!/bin/bash

# Voice Changer Build Script
# This script builds the C++ core and Python bindings

set -e

echo "=== Voice Changer Build Script ==="

# Check if on Windows
if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "win32" ]]; then
    echo "Building on Windows..."

    # Create build directory
    mkdir -p build
    cd build

    # Configure with CMake
    cmake .. -G "Visual Studio 17 2022" -A x64

    # Build
    cmake --build . --config Release

    # Copy output
    cp Release/voice_engine.pyd ../python/ || \
    cp Release/voice_engine.dll ../python/ || \
    echo "Note: Manual copy may be required"

    cd ..
    echo "Build complete!"
else
    echo "This project requires Windows for WASAPI audio support."
    echo "On Windows, run these commands:"
    echo ""
    echo "  mkdir build"
    echo "  cd build"
    echo "  cmake .. -G \"Visual Studio 17 2022\" -A x64"
    echo "  cmake --build . --config Release"
    echo ""
    echo "Then copy voice_engine.pyd to the python directory."
fi
