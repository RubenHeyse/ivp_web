#!/usr/bin/env bash
# start.sh — Fix better-sqlite3, install deps, and start the dev server.
set -eE

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "==> Checking system dependencies..."
MISSING=()
for pkg in python3 make g++; do
  command -v "$pkg" &>/dev/null || MISSING+=("$pkg")
done

if [ ${#MISSING[@]} -gt 0 ]; then
  echo "Installing missing system packages: ${MISSING[*]}"
  sudo apt-get update -qq
  sudo apt-get install -y --no-install-recommends python3 make g++ \
    libsqlite3-dev 2>/dev/null || true
fi

echo "==> Installing/updating Node packages..."
pnpm install

echo "==> Rebuilding better-sqlite3 native addon for Node $(node --version)..."
# prebuild-install downloads a prebuilt binary (wrong Node version); skip it
# and compile from source with node-gyp instead.
SQLITE3_DIR="$(find node_modules/.pnpm -maxdepth 3 -type d -name "better-sqlite3" 2>/dev/null | head -1)"
if [ -z "$SQLITE3_DIR" ]; then
  echo "ERROR: could not locate better-sqlite3 in node_modules/.pnpm"
  exit 1
fi
echo "    found: $SQLITE3_DIR"
rm -rf "$SQLITE3_DIR/build"

# Ensure node-gyp is available
if ! command -v node-gyp &>/dev/null; then
  echo "Installing node-gyp globally..."
  pnpm install -g node-gyp
fi

(cd "$SQLITE3_DIR" && node-gyp rebuild --release)

echo "==> Starting dev server..."
pnpm dev
