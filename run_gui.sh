#!/bin/bash
# ═══════════════════════════════════════════════════════════════
#  DRS Manager GUI - Compile & Launch (Linux)
# ═══════════════════════════════════════════════════════════════

echo ""
echo "  ╔══════════════════════════════════════════════╗"
echo "  ║   DRS Manager GUI - Compile & Launch         ║"
echo "  ╚══════════════════════════════════════════════╝"
echo ""

cd "$(dirname "$0")/drs-frontend" || exit 1

./compile.sh

if [ $? -ne 0 ]; then
    echo "  [ERROR] Build failed!"
    exit 1
fi

echo ""
echo "  Starting DRS Manager GUI..."
echo "  Make sure the backend server is running!"
echo ""

cd src || exit 1
java DRSManagerGUI
