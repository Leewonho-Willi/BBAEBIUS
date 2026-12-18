#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
count=0
run_test() {
    local source=$1 name
    name=$(basename "$source" .cpp)
    shift
    echo "[test] $name"
    "${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 -UNDEBUG "$source" -o "Saved/test-$name"
    "Saved/test-$name" "$@"
    count=$((count+1))
}
for file in Source/Studio/Prologue/Entry{Test,Game}.cpp Tests/*.cpp; do
    run_test "$file"
done
run_test Source/Studio/Foley/Listen.cpp Source/Studio/Foley/Close.fol Saved/Listen.s16
echo "[pass] $count C++ suites"
if command -v python3 >/dev/null && python3 -V >/dev/null 2>&1; then
    python3 -B Tests/join_arena.py
else
    python -B Tests/join_arena.py
fi
