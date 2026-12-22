#!/bin/sh
# Builds the engine and window for the web page: wasm/purr.wasm
cd "$(dirname "$0")/.." && clang++ --target=wasm32 -std=c++17 -O3 -ffast-math -fno-finite-math-only -msimd128 -nostdlib -fno-exceptions -fno-rtti -fno-threadsafe-statics -fvisibility=hidden -w -Wl,--no-entry -Wl,--export-dynamic -Wl,-z,stack-size=1048576 -Wl,--allow-undefined wasm/bridge.cpp -o "${1:-/tmp/purr.wasm}"
