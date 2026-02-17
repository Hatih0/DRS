#!/bin/bash
# ═══════════════════════════════════════════════════════════════
#  DRS Backend - Compile (Linux, from build directory)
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

cd "$(dirname "$0")" || exit 1

if [ ! -d "../include" ]; then
    echo "  [ERROR] include directory not found!"
    exit 1
fi

echo "  Compiling DRS Backend..."
echo ""

g++ -std=c++17 -Wall -Wextra -I"../include" "../src/main.cpp" -o drs_server -pthread

if [ $? -eq 0 ]; then
    echo ""
    echo "  ╔══════════════════════════════════════════════╗"
    echo "  ║         Compilation SUCCESS                  ║"
    echo "  ╚══════════════════════════════════════════════╝"
    echo ""
    echo "  Executable: drs_server"
    echo "  To run: ./drs_server"
    echo ""
else
    echo ""
    echo "  ╔══════════════════════════════════════════════╗"
    echo "  ║         Compilation FAILED                   ║"
    echo "  ╚══════════════════════════════════════════════╝"
    exit 1
fi
