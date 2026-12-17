#!/usr/bin/env bash
# Set up Git LFS and check the Unreal project’s standalone combat code. Unreal Editor is installed separately.
set -euo pipefail
cd "$(dirname "$0")/.."
bash Scripts/setup.sh
bash Scripts/test.sh
