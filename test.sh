#!/bin/sh
set -eu
cd "$(dirname "$0")"
cmake -S . -B build/host -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="${CXX:-/usr/bin/g++}"
cmake --build build/host
ctest --test-dir build/host --output-on-failure
