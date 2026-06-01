#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

echo "==> Building C++ core"
cmake -S "$ROOT" -B "$ROOT/build" -DCMAKE_BUILD_TYPE=Release -DBUILD_PYTHON_BINDINGS=ON
cmake --build "$ROOT/build" -j"$(nproc 2>/dev/null || sysctl -n hw.ncpu)"

echo "==> Installing Python API"
cd "$ROOT/python/api"
pip install -e ".[dev]"

echo "==> Building frontend"
cd "$ROOT/web"
npm ci
npm run build

echo "Build complete."
