#!/bin/sh
set -eu
cd "$(dirname "$0")"
if ! command -v x86_64-w64-mingw32-g++ >/dev/null 2>&1; then
    echo "Install the MinGW cross compiler: sudo apt-get install -y g++-mingw-w64-x86-64"
    exit 1
fi
cmake -S . -B build/win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-x64.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/win
echo "Built: build/win/ObjectLabel.asi"
