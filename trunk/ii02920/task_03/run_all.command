#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH:/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin"
echo "[1/4] Сборка программы и Google Test"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel --clean-first
echo "[2/4] Модульные тесты"
(cd build && ctest --output-on-failure --no-tests=error) | tee test_report.txt doc/test_report.txt

echo "[3/4] Документация Doxygen"
if command -v doxygen >/dev/null; then
    doxygen Doxyfile
elif [[ "$(uname -s)-$(uname -m)" == "Darwin-arm64" ]]; then
    # Локальная копия Doxygen 1.18 для Apple Silicon. Системная установка не нужна.
    tool="build/doxygen/doxygen-1.18.0"
    hash="db5bbc24e68f429d750e9eb75dd37d27445039473beb1e1cdaf4d89784f63d85"
    if [[ ! -x "$tool" || "$(shasum -a 256 "$tool" | cut -d' ' -f1)" != "$hash" ]]; then
        name="mlc_doxygen_bin-1.18.0-py3-none-macosx_11_0_arm64.whl"
        sha="83432eac6f56c3780f4eb2f31fc3682b85f2ee7537756a5fe867f99564b755a9"
        mkdir -p build/doxygen
        pkg="$PWD/build/doxygen/$name"
        if [[ -f "$HOME/Downloads/$name" ]]; then
            pkg="$HOME/Downloads/$name"
        elif [[ ! -f "$pkg" ]]; then
            echo "Загрузка Doxygen из PyPI в build/doxygen"
            curl -fsSL --retry 2 "https://files.pythonhosted.org/packages/f8/22/05542c0d10f0495b445827fddbef4453aaa91722f118afa7d116f9e28d00/$name" -o "$pkg.part"
            mv "$pkg.part" "$pkg"
        fi
        if [[ "$(shasum -a 256 "$pkg" | cut -d' ' -f1)" != "$sha" ]]; then
            echo "Контрольная сумма пакета Doxygen не совпала." >&2
            exit 1
        fi
        temp="$(mktemp -d "$PWD/build/doxygen/unpack.XXXXXX")"
        trap 'rm -rf "$temp"' EXIT
        (cd "$temp" && cmake -E tar xf "$pkg" mlc_doxygen_bin/bin/doxygen)
        mv "$temp/mlc_doxygen_bin/bin/doxygen" "$tool"
    fi
    "$tool" Doxyfile
else
    echo "Для генерации HTML установите Doxygen. На Mac подойдёт brew install doxygen." >&2
    exit 1
fi
test -s doc/html/index.html
echo "[4/4] Контрольные расчёты и графики для отчёта"
python3 plot.py --report
echo "Готово. Результаты тестов в test_report.txt, документация в doc/html/index.html."
echo "Для собственного расчёта откройте exec.command."
