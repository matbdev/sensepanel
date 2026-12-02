#!/usr/bin/env bash
set -euo pipefail
repo=matbdev/sensepanel
description="Native Linux desktop utility for DualSense and DualSense Edge. Customize lighting, adaptive triggers, haptics, audio and battery alerts with Qt 6."
topics="linux,dualsense,dualsense-edge,ps5,controller,qt6,qml,cpp,bluetooth,hid,cosmic,pop-os,arch-linux,battery-monitoring,dualsensectl"
args=(repo edit "$repo" --description "$description" --add-topic "$topics" --enable-issues=true --enable-projects=true --enable-wiki=false --enable-squash-merge=true --enable-merge-commit=false --enable-rebase-merge=false --delete-branch-on-merge=true)
case "${1:-}" in
    "") printf 'Dry run: gh '; printf '%q ' "${args[@]}"; printf '\nUse --apply to change repository settings. Visibility is unchanged.\n' ;;
    --apply)
        command -v gh >/dev/null || { echo "Install GitHub CLI first." >&2; exit 1; }
        gh auth status
        gh "${args[@]}"
        gh repo view "$repo" --json description,repositoryTopics,visibility
        ;;
    *) echo "Usage: $0 [--apply]" >&2; exit 2 ;;
esac
