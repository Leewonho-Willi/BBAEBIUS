#!/usr/bin/env bash
# Set up the portable game development tools. Unreal Editor is installed separately.
set -euo pipefail
cd "$(dirname "$0")/.."
bash Scripts/setup.sh
bash Scripts/test.sh
if ! command -v zig >/dev/null || [[ $(zig version) != 0.13.0 ]]; then
    if [[ ! -x Saved/tools/ziglang/zig ]]; then
        python3 -m pip install --disable-pip-version-check --no-cache-dir --target Saved/tools 'ziglang==0.13.0'
    fi
    test "$(Saved/tools/ziglang/zig version)" = 0.13.0
fi
