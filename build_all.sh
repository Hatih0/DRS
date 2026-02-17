#!/bin/bash
# ═══════════════════════════════════════════════════════════════
#  DRS - Build All Components (Linux)
# ═══════════════════════════════════════════════════════════════

echo ""
echo "  ╔══════════════════════════════════════════════╗"
echo "  ║   DRS - Build All Components                 ║"
echo "  ╚══════════════════════════════════════════════╝"
echo ""

# Build backend
echo "  [1/2] Building C++ Backend..."
echo ""
cd "$(dirname "$0")/drs-backend" || exit 1
./compile.sh

if [ $? -ne 0 ]; then
    echo "  [ERROR] Backend build failed!"
    exit 1
fi

echo ""
echo "  [2/2] Building Java Frontend..."
echo ""
cd "$(dirname "$0")/drs-frontend" || exit 1
./compile.sh

if [ $? -ne 0 ]; then
    echo "  [ERROR] Frontend build failed!"
    exit 1
fi

echo ""
echo "  ╔══════════════════════════════════════════════╗"
echo "  ║         Build Complete                       ║"
echo "  ╚══════════════════════════════════════════════╝"
echo ""
echo "  To run the server: ./run_server.sh"
echo "  To run the GUI:    ./run_gui.sh"
echo ""
