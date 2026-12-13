#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH:/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin"
base="$PWD"
cmake -S . -B build -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ii02920_task03 --parallel

# После отмены расчёта старый CSV не должен выдаваться за результат нового опыта.
temp="$(mktemp -d "$base/build/run.XXXXXX")"
trap 'rm -rf "$temp"' EXIT
(cd "$temp" && "$base/build/src/ii02920_task03")
if [[ -f "$temp/result.csv" ]]; then
    mv "$temp/result.csv" result.csv
    python3 plot.py result.csv graph.svg
    echo "График сохранён в $base/graph.svg"
    if [[ "${1:-}" != "--no-open" && "$(uname)" == Darwin ]]; then
        open -a Safari "$base/graph.svg"
    fi
fi
