#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p Saved Play
if [[ -x Saved/tools/ziglang/zig ]]; then export PATH="$PWD/Saved/tools/ziglang:$PATH"; fi
export ZIG_GLOBAL_CACHE_DIR="$PWD/Saved/zig-cache" ZIG_LOCAL_CACHE_DIR="$PWD/Saved/zig-local"
zig cc -nostdlib++ -lc -target wasm32-wasi -mexec-model=reactor -std=c++17 -O3 -s -fno-exceptions Preview/bridge.cpp -o Saved/Duel.wasm
python3 - <<'PY'
from pathlib import Path
import base64
source = Path("Preview/index.html").read_text()
Path("Play/BBAEBIUS.html").write_text(source.replace("__WASM__",base64.b64encode(Path("Saved/Duel.wasm").read_bytes()).decode()))
PY
