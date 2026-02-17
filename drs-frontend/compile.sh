#!/bin/bash
# ═══════════════════════════════════════════════════════════════
#  DRS Frontend - Compile & Launch GUI (Linux)
# ═══════════════════════════════════════════════════════════════

echo ""
echo "  ╔══════════════════════════════════════════════╗"
echo "  ║   DRS Manager GUI - Compile & Launch         ║"
echo "  ╚══════════════════════════════════════════════╝"
echo ""

# Check if javac is available
if ! command -v javac &> /dev/null; then
    echo "  [ERROR] Java compiler (javac) not found!"
    echo "  Please install JDK 11 or later"
    echo "  Download: https://adoptium.net/"
    exit 1
fi
echo "  [OK] Java compiler found"

# Check if java is available
if ! command -v java &> /dev/null; then
    echo "  [ERROR] Java Runtime (java) not found!"
    exit 1
fi
echo "  [OK] Java runtime found"
echo ""

cd "$(dirname "$0")/src" || exit 1

echo "  Compiling Java sources..."
echo ""
javac -encoding UTF-8 *.java

if [ $? -eq 0 ]; then
    echo ""
    echo "  ╔══════════════════════════════════════════════╗"
    echo "  ║         Compilation SUCCESS                  ║"
    echo "  ╚══════════════════════════════════════════════╝"
    echo ""
    echo "  To run the GUI:"
    echo "    java DRSManagerGUI"
    echo ""
else
    echo ""
    echo "  ╔══════════════════════════════════════════════╗"
    echo "  ║         Compilation FAILED                   ║"
    echo "  ╚══════════════════════════════════════════════╝"
    exit 1
fi
