# Implementation plan — single end-to-end execution

Execute phases in order, with continuous progress. Each phase has a gate; record blockers and continue independent tasks. Do not substitute a prototype for product. The numbering is execution order, not separate user approval points. Never use sudo or push/merge without separate authorization. Commit after coherent milestones using AGENTS.md rules.

## Phase 0 — Environment and baseline
- Read all specs, contracts, skills. Inspect existing files, git status/branches, OS/session, compiler, cmake, Qt, Ninja, SDL, CLI. Create feature branch from main as specified in AGENTS.md; avoid overwriting existing changes. For an unborn repo create feature branch before first commit; do not commit on main.
- Decide executable name `sensepanel`, application ID provisional, Qt baseline and available optional modules. Record version/dependencies; if missing, provide exact package suggestions and proceed on source/test work; no system installs without permission.
- Establish CMake presets debug/release/test (optional sanitizers), output directories and .gitignore. Capture environment in STATUS.md. Initial gate: repo branch safe, requirements mapped, dependencies known; do not fabricate a successful build.

## Phase 1 — Foundation
- Create CMake project with Qt Quick module and C++20 core library, minimal QApplication + QML launch, version metadata, resources, tests infrastructure, CTest, format/lint configuration, fake services. Build/test at least one smoke test. Organize source as ARCHITECTURE.md. Create project-owned asset/license notice; no external logos.
- Define domain DTOs and enums, validation, desired vs observed state. Add translation scaffolding, theme preference and config storage locations. No hardware writes in startup.
- Gate: debug build + smoke test or explicit environment blocker. No empty placeholder shipped as finished functionality.

## Phase 2 — CLI integration
- Implement typed command registry from JSON/DUALSENSECTL.md, exact args, target identity, validation including all cross-field rules. Exclude monitor/update; expert raw only explicit. Add tests T01/T02 first.
- Implement parsers for list, battery, info, version/help and error classifier. Support fixtures and real-source deviations; prevent ambiguity. T03/T06.
- Implement QProcess runner with timeout/size cap/errors/cancellation and no shell, plus fake executable, queue, polling, generations, discovery/backoff, capability model. T04/T05. No unverified writes treated as confirmed.
- Create device model and app controller; integrate demo isolated from real CLI. Gate: command/parse/queue/security tests, missing CLI and demo smoke; log evidence.

## Phase 3 — Shell, visual system, dashboard
- Apply qt-qml-design skill. Build token singleton, components, navigation, responsive layouts, original SVG/icon assets, focus and text states. Implement dashboard/selection, battery telemetry, connection and error states, demo toggle, preferences base. Real app defaults to real device mode; demo explicit.
- Capture visual baseline for 1180x780 and compact. Review design, avoid monotonous cards. Add QML tests. Gate P01/P02/P14 + relevant T08.

## Phase 4 — Full hardware settings
- Lighting: preview, swatches, RGB, hex, brightness, patterns, auxiliary LED, instant, manual apply + opt-in live preview, debounce/coalesce.
- Triggers: every named effect, raw-zone editors, cross-field validation, schematic charts, disable controls, separate expert numeric mode. No auto-write, warnings and clear target.
- Audio: all documented options incl source-only monoheadphone if supported, explain shared routing and USB/BT differences. Haptics: attenuation pair, optional rumble via phase 6.
- Implement desired/sent/stale/failure UI states and error recovery. Add tests for forms, exact args, disabling effect, disconnected state. Gate P03–P06/P17 except SDL optional test integrated phase 6, T01/T02/T08.

## Phase 5 — Profiles and automation
- Implement strict sparse JSON profiles and atomic storage, import/export, CRUD, presets, diff view, per-device binding and opt-in autoapply. Apply sequentially with cancellation, partial result, no rollback claim. Separate storage demo vs real. No expert commands in profiles, no implicit mic changes.
- Complete preferences settings persistence, low battery threshold state machine and opt-ins. Gate P07/P08, T07, test invalid JSON and autoapply exactly once.

## Phase 6 — Linux integration and input tester
- Async BlueZ adapter, paired-device connect/disconnect, safe pairing help and no removal, udev event or periodic refresh. Verify supported match/identity, graceful no BlueZ. Tray with availability fallback; notifications and optional XDG autostart.
- SDL input provider and test page (supported controller mapping, axes/buttons, touch/gyro feature gated, no capture in background), safe explicit rumble test. Optional build if SDL missing, visible unavailable state. Diagnostics and redacted export. Gate P09–P13, T09/T10, no hardware operations during tests.

## Phase 7 — Visual polish, accessibility and localization
- Complete all screen states and pt-BR/en-US, translator loading/fallback, responsive layout, focus, contrast, reduced motion. Ensure app screenshots are actual renders. Review 1180x780 and 850x580 in both themes, dashboard/triggers/profiles/input at minimum; review scaling.
- Refactor repeated components, improve actionable errors; no placeholder, TODO core feature or broken link. Check performance (no UI blocking with fake timeout). Gate P16 and T08; capture evidence or explicit visual environment blocker.

## Phase 8 — Release validation
- Apply release-validation skill. Run clean configure/build/CTest and package smoke; run security tests, static inspection, optional sanitizer. Build staged install + CPack .deb/.tar.gz (not privileged). Review package dependencies/licenses/desktop entry. CI workflow least privilege, no remote release/push.
- Update README with verified build/run/CLI install/udev troubleshooting, architecture usage, settings, limitations, package instructions and test command. Document manual hardware checklist; do not execute physical tests without explicit user authorization.
- Final acceptance matrix P01–P17/T01–T13: implemented / verified / blocked / not run; distinguish mock validation from physical. Update STATUS.md with evidence, package paths, sha256, known issues, branch and commits. Final report to user. No claim of universal device support.

## Cross-phase definition of done
- New code builds and passes targeted tests (or clearly blocked); no invented evidence.
- User-facing behavior implemented with meaningful failure states. Scope decisions and deviations recorded.
- No privileged changes or remote Git writes; no shell arbitrary execution; no firmware writes.
- All mandatory requirements addressed. Core functionality may not be silently deferred. Physical validation can be pending, but must be explicitly called out.
