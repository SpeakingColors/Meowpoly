#!/bin/sh
# Builds the engine and window for the web page with Emscripten: /tmp/purr.wasm
cd "$(dirname "$0")/.." && emcc -std=c++17 -O3 -ffast-math -fno-finite-math-only -msimd128 -fno-exceptions -fno-rtti -w wasm/bridge.cpp -o "${1:-/tmp/purr.wasm}" --no-entry -s STANDALONE_WASM=1 -s ERROR_ON_UNDEFINED_SYMBOLS=0 -s INITIAL_MEMORY=100663296 -s ALLOW_MEMORY_GROWTH=1 -s TOTAL_STACK=2097152
