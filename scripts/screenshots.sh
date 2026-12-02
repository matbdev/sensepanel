#!/usr/bin/env bash
set -euo pipefail
repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
cd "$repo"
out=${1:-"$repo/docs/images/captures"}
mkdir -p -- "$out"
out=$(cd -- "$out" && pwd)
exe=${SENSEPANEL_BIN:-"$repo/build/release/sensepanel"}
if [[ ! -x "$exe" ]]; then
    echo "Build the release first: bash scripts/verify.sh" >&2
    exit 1
fi
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export QT_QPA_PLATFORM=${QT_QPA_PLATFORM:-offscreen}
export QT_QUICK_BACKEND=${QT_QUICK_BACKEND:-software}
routes=(overview lighting triggers audio haptics input profiles diagnostics preferences)
for theme in dark light; do
    for route in "${routes[@]}"; do
        timeout 30 "$exe" --demo --no-tray --storage-dir "$work/settings" --theme "$theme" --window-size 1180x780 --page "$route" --capture-screenshots "$work"
        file="$work/${route}_${theme}_1180x780.png"
        test -s "$file" || { echo "Missing screenshot: $file" >&2; exit 1; }
    done
done
for theme in dark light; do
    for route in "${routes[@]}"; do
        cp -- "$work/${route}_${theme}_1180x780.png" "$out/"
    done
done
printf 'Captured 18 real demo screenshots in %s\n' "$out"
