#!/bin/bash

# Script de test du Load Balancing pour DRS
# Ce script compile et teste le système de load balancing

set -e

echo "=========================================="
echo "DRS Load Balancing Build & Test Script"
echo "=========================================="

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Build directory
BUILD_DIR="build"
mkdir -p $BUILD_DIR

echo -e "${YELLOW}[1/4] Creating build files...${NC}"
cd $BUILD_DIR

# CMake build
echo -e "${YELLOW}[2/4] Running CMake...${NC}"
cmake ..

echo -e "${YELLOW}[3/4] Compiling...${NC}"
make clean
make

echo -e "${YELLOW}[4/4] Build successful!${NC}"

# Copy config file
if [ ! -f "config.json" ]; then
    echo "Copying config.json..."
    cp ../drs-backend/build/config.json .
fi

echo ""
echo -e "${GREEN}========== Build Complete ==========${NC}"
echo ""
echo "Available executables:"
echo "  - ./drs_server           : Normal DRS server"
echo "  - ./drs_server --with-lb : DRS server with load balancing demo"
echo ""
echo "To run load balancing demo:"
echo "  cd $BUILD_DIR"
echo "  ./drs_server --with-lb"
echo ""
