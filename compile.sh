#!/bin/bash
# ═══════════════════════════════════════════════════════════════
#  DRS Web Server - Compile & Launch (Linux)
# ═══════════════════════════════════════════════════════════════

echo ""
echo "  ╔══════════════════════════════════════════════╗"
echo "  ║   DRS Web Server - Compile & Launch          ║"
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

cd "$(dirname "$0")" || exit 1

# Check include directory
if [ ! -d "../include" ]; then
    echo "  [ERROR] include directory not found!"
    exit 1
fi

echo "  Compiling DRS Web Server..."
echo ""

g++ -std=c++17 -Wall -Wextra -I"../include" "../src/main.cpp" -o drs_webserver -pthread

if [ $? -eq 0 ]; then
    echo ""
    echo "  ╔══════════════════════════════════════════════╗"
    echo "  ║         Compilation SUCCESS                  ║"
    echo "  ╚══════════════════════════════════════════════╝"
    echo ""
    echo "  Executable: drs_webserver"
    echo ""
    echo "  To run the web server:"
    echo "    ./drs_webserver"
    echo ""
else
    echo ""
    echo "  ╔══════════════════════════════════════════════╗"
    echo "  ║         Compilation FAILED                   ║"
    echo "  ╚══════════════════════════════════════════════╝"
    exit 1
fi
