# Testing and acceptance

Use Qt Test + CTest, Qt Quick Test for component interaction/layout, fake executable integration tests, demo mode and manual physical checklist. Headless default `QT_QPA_PLATFORM=offscreen` (software renderer if required); GUI visual review on real desktop where available. Keep all CI safe without device or root. Test-owned temp directory/fixture only; no access to personal profile or system Bluetooth service in default tests.

| ID | Test | Evidence |
|---|---|---|
| T01 | Command builder covers every safe catalog entry with exact argument order, target, boundaries, optional args | data-driven unit tests |
| T02 | Reject negative/overflow/fraction/unknown effect/invalid cross-range/10-zone count, invalid serial | unit tests |
| T03 | CLI output parser list USB+BT, duplicates, unknown serial, no device, CRLF, battery states, firmware keys, malformed outputs | fixture-driven tests |
| T04 | QProcess start failure, timeout, cancellation, max output, nonzero, exit zero stderr, no shell, literal args | fake executable integration |
| T05 | Queue serialization, coalescing, backoff, stale epoch/target switch, 100 connect/disconnect loops, no orphan | unit + integration |
| T06 | Read-only fallback unknown version; absent binary, permission denied; no automatic sudo or writes | fake CLI |
| T07 | Profiles schema strict, atomic save, roundtrip, duplicate ID, missing sections, import size, invalid fields; partial apply abort; autoapply exactly once per epoch | unit + integration |
| T08 | UI no device, demo, loading, error, stale, keyboard/focus, dark/light, compact widths, localization | Qt Quick Test / screenshot |
| T09 | BlueZ connect/disconnect selected paired mock, no remove/trust, tray unavailable, XDG autostart opt-in | fake platform services |
| T10 | SDL provider fake axes/buttons/touch/gyro support flags, no input log, no background capture; rumble explicit stop | fake input |
| T11 | App launch with demo, CLI missing, fake device; clean shutdown; package stage smoke | CTest |
| T12 | Security audit source/process paths, no network/privileged paths, no monitor/update exposed | inspection + tests |
| T13 | Real hardware manual checks below | owner/device validation, not CI |

## CLI fixture notes
`fixtures/cli-fixtures.json` is synthetic, matching source-derived formats. Do not treat as captured device output. Add fake executable with deterministic responses from fixtures; record args in temp file and assert. No shell in production; tests may use a test-owned executable (C++ preferred, Python script acceptable with known interpreter) with no access to hardware.

## Manual hardware checklist (do not auto-execute)
Record Pop!_OS version, COSMIC version, Qt, CLI version/path, controller model/firmware, USB/BT, Steam running or closed. For each, mark PASS/FAIL/NOT RUN and evidence.
1. Connect USB data cable; list, battery/charging, info, hot unplug; reconnect. Repeat Bluetooth; verify charging estimate only when actually charging. Test multiple if available, serial selection and ambiguity handling.
2. RGB and brightness low intensity; compare preview; lightbar on/off and player pattern 0–7, auxiliary brightness. Note any overwritten state by game.
3. Trigger effect low strength each target: feedback, weapon, bow, galloping, machine, vibration, zone raw; disable between tests. Do not test arbitrary raw numeric mode without separate opt-in. Stop on unexpected noise/resistance. Confirm disconnected state not shown as reset. Never flash firmware.
4. Audio settings with USB and BT where supported; confirm host audio limitations; no mic recording. Verify attenuation; optional low-amplitude rumble <=1 sec, stop.
5. Input tester all supported buttons, sticks, L2/R2, touchpad/gyro only if detected; close and confirm no ongoing capture. Check Steam/game coexistence; don't override active game without consent.
6. Profile create/save/apply/partial failure, explicit autoapply once on reconnect; turn off autoapply; tray icon and exit behavior; notifications once per threshold; no tray fallback.
7. Dark/light, 850x580 and 1180x780, system scaling, keyboard navigation, no motion mode, pt-BR/en-US. Inspect actual screenshots. Test Wayland default and X11 if possible (secondary).
8. Package build/install/uninstall only in staged or approved disposable environment; launcher icon, no root runtime, storage stays local.

## Gates
Every phase must compile/test as applicable. Final: clean configure/build, CTest all passing or blockers recorded, static lint/format check, optional ASan/UBSan (record if unavailable), no app-owned process orphan, actual GUI launch and screenshots if environment supports, local packages with checksums. Do not claim production-ready hardware support if T13 not performed. Record exact commands and exit statuses in STATUS.md. Never fake screenshots or test logs.
