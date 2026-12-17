#!/usr/bin/env bash
# Run in Git Bash, macOS or Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
git rev-parse --show-toplevel
git lfs version
git lfs install --local
git config --local pull.ff only
git lfs pull
for asset in Content/Example.uasset Content/Level.umap; do
    if [[ $(git check-attr filter -- "$asset") != "$asset: filter: lfs" ]]; then
        echo "Missing LFS rule for $asset" >&2
        exit 1
    fi
done
git lfs fsck --pointers HEAD
git lfs fsck --objects HEAD
echo "Git and LFS are ready. Check README.md for Unreal Editor setup."
