#!/usr/bin/env bash
set -euo pipefail
repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
cd "$repo"
captures=${1:-"$repo/docs/images/captures"}
out=${2:-"$repo/docs/images/demo.mp4"}
command -v ffmpeg >/dev/null || { echo "Install ffmpeg first." >&2; exit 1; }
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
# A slideshow of real screenshots, not a recording of live interactions.
routes=(overview lighting triggers input preferences)
i=0
for route in "${routes[@]}"; do
    i=$((i+1))
    printf -v frame '%02d' "$i"
    cp -- "$captures/${route}_dark_1180x780.png" "$work/$frame.png"
done
mkdir -p -- "$(dirname -- "$out")"
ffmpeg -nostdin -hide_banner -loglevel error -n -framerate 1/3 -i "$work/%02d.png" -vf "fps=30,format=yuv420p" -c:v libx264 -movflags +faststart "$out"
printf 'Created screenshot tour: %s (15-second slideshow)\n' "$out"
