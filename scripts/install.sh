#!/usr/bin/env bash
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
prefix=${SENSEPANEL_PREFIX:-"$HOME/.local"}

cd "$repo"
usage() {
    echo "Uso: $0 [--update | --main]"
    echo "Sem argumentos: instala esta cópia. --update: última release estável. --main: desenvolvimento."
}
if (( $# > 1 )); then usage >&2; exit 2; fi
case "${1:-}" in
    --help|-h) usage; exit 0 ;;
    --update|--main)
        origin=$(git remote get-url origin)
        ref=refs/heads/main
        if [[ $1 == --update ]]; then
            if ! command -v gh >/dev/null; then
                echo "Instale o GitHub CLI (gh) para consultar a última release estável." >&2
                exit 1
            fi
            tag=$(gh release view --repo matbdev/sensepanel --json tagName --jq .tagName)
            if [[ ! $tag =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
                echo "A release estável não tem uma tag de versão válida: $tag" >&2
                exit 1
            fi
            ref="refs/tags/$tag"
        fi
        printf 'Obtendo %s\n' "$ref"
        work=$(mktemp -d)
        trap 'rm -rf -- "$work"' EXIT
        git init --quiet "$work/src"
        git -C "$work/src" fetch --quiet --depth=1 --no-tags "$origin" "$ref"
        git -C "$work/src" checkout --quiet --detach FETCH_HEAD
        bash "$work/src/scripts/install.sh"
        exit 0 ;;
    "") ;;
    *) usage >&2; exit 2 ;;
esac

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
