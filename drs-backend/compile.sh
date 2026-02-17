#!/bin/bash
# ═══════════════════════════════════════════════════════════════
#  DRS Backend - Compile (Linux)
# ═══════════════════════════════════════════════════════════════

echo ""
echo "  ╔══════════════════════════════════════════════╗"
echo "  ║   DRS Backend - Compile                      ║"
echo "  ╚══════════════════════════════════════════════╝"
echo ""

# Check if g++ is available
if ! command -v g++ &> /dev/null; then
    echo "  [ERROR] C++ compiler (g++) not found!"
    echo "  Please install build-essential:"
    echo "    sudo apt-get install build-essential"
    exit 1
fi
echo "  [OK] C++ compiler found"
echo ""

# Create build directory
mkdir -p build
cd build || exit 1

# Check include directory
if [ ! -d "../include" ]; then
    echo "  [ERROR] include directory not found!"
    exit 1
fi

echo "  Compiling DRS Backend..."
echo ""

g++ -std=c++17 -Wall -Wextra -I"../include" \
    "../src/DRSServer.cpp" \
    "../src/DRSLoadBalancer.cpp" \
    "../src/DRSPersistence.cpp" \
    "../src/DRSProxy.cpp" \
    "../src/DRSSocketAPI.cpp" \
    "../src/DRSWebServer.cpp" \
    "../src/DRSZoneManager.cpp" \
    "../src/main.cpp" \
    -o drs_server -pthread

if [ $? -eq 0 ]; then
    echo ""
    echo "  ╔══════════════════════════════════════════════╗"
    echo "  ║         Compilation SUCCESS                  ║"
    echo "  ╚══════════════════════════════════════════════╝"
    echo ""
    echo "  Executable: drs_server"
    echo ""
    echo "  To run the server:"
    echo "    ./drs_server"
    echo ""
else
    echo ""
    echo "  ╔══════════════════════════════════════════════╗"
    echo "  ║         Compilation FAILED                   ║"
    echo "  ╚══════════════════════════════════════════════╝"
    exit 1
fi
