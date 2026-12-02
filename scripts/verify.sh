#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
cmake --preset release
cmake --build --preset release --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
ctest --preset release --output-on-failure
desktop-file-validate packaging/io.github.sensepanel.SensePanel.desktop
printf 'Build, tests and desktop entry validation completed.\n'
