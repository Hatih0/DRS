#!/bin/bash
# ═══════════════════════════════════════════════════════════════
#  DRS Server - Compile & Launch (Linux)
# ═══════════════════════════════════════════════════════════════

echo ""
echo "  ╔══════════════════════════════════════════════╗"
echo "  ║   DRS Server - Compile & Launch              ║"
echo "  ╚══════════════════════════════════════════════╝"
echo ""

cd "$(dirname "$0")/drs-backend" || exit 1

./compile.sh

if [ $? -ne 0 ]; then
    echo "  [ERROR] Build failed!"
    exit 1
fi

echo ""
echo "  Starting DRS Server..."
echo ""

cd build || exit 1
./drs_server
