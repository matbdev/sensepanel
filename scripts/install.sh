#!/usr/bin/env bash
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
prefix=${SENSEPANEL_PREFIX:-"$HOME/.local"}

case "${1:-}" in
    --help|-h)
        echo "Uso: $0 [--update]"
        echo "Instala a cópia atual para seu usuário. --update instala a main do origin."
        exit 0 ;;
    --update)
        [[ $# == 1 ]] || { echo "Use somente --update." >&2; exit 2; }
        origin=$(git -C "$repo" remote get-url origin)
        work=$(mktemp -d)
        trap 'rm -rf -- "$work"' EXIT
        git clone --quiet --depth 1 --branch main --single-branch -- "$origin" "$work/src"
        bash "$work/src/scripts/install.sh"
        exit 0 ;;
    "") ;;
    *) echo "Uso: $0 [--update]" >&2; exit 2 ;;
esac

cd "$repo"
cmake --preset release
cmake --build --preset release --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
ctest --preset release --output-on-failure
cmake --install build/release --prefix "$prefix"

# COSMIC's application menu can have a different PATH from the user's shell.
# Quote the Exec argument, then escape literal backslashes for the desktop file.
exe="$prefix/bin/sensepanel"
quoted=${exe//\\/\\\\}
quoted=${quoted//\"/\\\"}
quoted=${quoted//\$/\\$}
quoted=${quoted//\`/\\\`}
quoted=${quoted//%/%%}
desktop-file-edit --set-key=Exec --set-value="\"${quoted//\\/\\\\}\"" \
    "$prefix/share/applications/io.github.sensepanel.SensePanel.desktop"
printf 'SensePanel instalado. Feche a instância anterior e abra %s\n' "$exe"
