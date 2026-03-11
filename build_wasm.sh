#!/usr/bin/env bash
# Build the C++ simulation core to WebAssembly via Emscripten.
# Prerequisites: emcc on PATH, Eigen 3.4 headers.
#
# Usage:
#   EIGEN_DIR=/path/to/eigen ./build_wasm.sh
#
set -eE

# sudo apt-get install libeigen3-dev
EIGEN_DIR=/usr/include/eigen3
OUT_DIR="static/wasm"

if ! command -v emcc &>/dev/null; then
  echo "ERROR: emcc not found. Source the Emscripten SDK first:"
  echo "  source ./cpp/components/emsdk/emsdk_env.sh"
  exit 1
fi

if [ ! -d "$EIGEN_DIR" ]; then
  echo "ERROR: Eigen headers not found at $EIGEN_DIR"
  echo "  Set EIGEN_DIR env var or install with: apt-get install libeigen3-dev"
  exit 1
fi

mkdir -p "$OUT_DIR"

echo "Building WASM from cpp/simulation.cpp..."

emcc cpp/simulation.cpp \
  -I"$EIGEN_DIR" \
  -O3 \
  --bind \
  -s WASM=1 \
  -s MODULARIZE=1 \
  -s EXPORT_NAME='SimFactory' \
  -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap"]' \
  -s ALLOW_MEMORY_GROWTH=1 \
  -s ENVIRONMENT='web' \
  -std=c++20 \
  -fno-exceptions \
  -o "$OUT_DIR/simulation.js"

echo "Done: $OUT_DIR/simulation.js + $OUT_DIR/simulation.wasm"
