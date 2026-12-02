# Delivery and release checklist

## Required outputs from coding agent
- Complete original source tree, CMakePresets, QML module and assets, translation files, tests and fixtures, CI, packaging scripts, desktop entry, app icon, README, third-party notices, updated status and acceptance matrix. Do not copy other GUI implementations.
- `build/` artifacts ignored by git; provide local executable, staged install tree and `dist/` release archives (`.deb`, `.tar.gz`) plus SHA256SUMS when environment permits. No binaries committed by default. Package is for Linux x86_64 baseline, verify distro dependency mapping.
- Build instructions example (adjust to actual preset names, verify): `cmake --preset debug`, `cmake --build --preset debug`, `ctest --preset debug --output-on-failure`; release equivalent. Headless test invocation documented with required QML plugins. `cmake --install` only to local staging path unless approved.
- CI: pull_request and push branch CI; checkout, system dependencies from runner distro, configure/build/test, headless QML smoke, package job if dependencies supported. PR builds are read-only. A successful main build publishes a release only when the push adds release notes matching its package version. Document exact baseline runner image and validate package names. Pin actions to reviewed SHA where possible; if not, note.
- Include source/version references and licenses of assets and runtime dependency obligations. Do not claim project license chosen if owner has not approved. Avoid Sony logos/trademarks as app brand; only nominative compatibility mention.

## Final report format
1. Executive summary: implemented features, scope exceptions, build status.
2. Environment: OS, Qt, CLI version or fake, session, test types.
3. Acceptance matrix with P/T IDs and actual evidence.
4. How to build, run demo, run real app, install CLI manually, package/uninstall.
5. Artifacts: paths, sizes/checksums; package install tested or not.
6. Known limitations and physical tests outstanding, especially COSMIC tray and BT/USB feature differences.
7. Git branch and concise commit list. No PR/merge unless user explicitly requests.

## Release gates
- Clean build + all automated tests pass or explicitly state blocker; no critical security issue unresolved. User can run with no hardware in demo.
- UI visual review actual screenshots if possible; no generic unfinished screens. All operations real, disabled with actionable reason where unavailable, or clearly demo.
- No automatic privileged change or network in application. No unexpected write on startup or on target switching. No false state verification.
- Package content inspected and no private config, logs, credentials, build cache, unrelated artifacts. Physical device support validated separately by user; no public release claim without evidence.


## Stable releases

Set the CMake project version and add `docs/releases/vX.Y.Z.md` in the same release PR. Review the notes, install filename and version before merging. CI on main stages the tested Ubuntu AMD64 DEB and TGZ, computes SHA256SUMS, and publishes those assets and the notes against the exact tested commit. Feature branches and PRs only build and test. Check the latest release, tag target and asset hashes after publishing.
