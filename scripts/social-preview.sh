#!/usr/bin/env bash
set -euo pipefail
repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
out=${1:-"$repo/docs/images/social-preview.png"}
command -v inkscape >/dev/null || { echo "Install Inkscape first." >&2; exit 1; }
mkdir -p -- "$(dirname -- "$out")"
inkscape "$repo/docs/images/sensepanel-hero.svg" --export-type=png --export-width=1280 --export-height=640 --export-filename="$out"
test -s "$out"
printf 'Upload %s in GitHub Settings > Social preview.\n' "$out"
