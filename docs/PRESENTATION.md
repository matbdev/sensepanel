# Product presentation

The banner is an original SVG based on the existing local vector artwork and app icon. It contains no photographs. The existing overview screenshot is retained; do not substitute conceptual artwork for real screenshots.

## Generate visual assets

```bash
bash scripts/verify.sh
bash scripts/screenshots.sh
bash scripts/demo.sh
bash scripts/social-preview.sh
```

The capture script renders all nine routes in both themes at 1180×780, using an isolated demo configuration. It requires the compiled application, not a physical controller. Inspect the results before committing selected screenshots. The demo script produces a 15-second MP4 screenshot tour (not live interaction footage); it requires ffmpeg. The social preview script needs Inkscape and generates a 1280×640 PNG for manual upload in GitHub repository settings.

Use `bash scripts/setup-repository.sh` to preview repository metadata changes and `bash scripts/setup-repository.sh --apply` to apply them with an authenticated GitHub CLI and sufficient repository permissions. No visibility change is made. External dynamic release/download badges may not resolve for a private repository; the README uses bundled SVG badges and a stable release link. The CI badge links to the live GitHub Actions status without displaying an unverified status color.

Release creation is already handled by the existing GitHub Actions workflow when a new version and matching release notes are added. Do not duplicate it with a publishing script. No runtime functionality or package version is changed by this documentation update.
