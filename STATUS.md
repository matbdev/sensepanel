# Implementation status

Estado atual: **Fases 0 a 8 concluídas** na branch `feat/sensepanel-desktop` (`main` preservada sem commits diretos). Todos os portões automatizados (Debug, Release, ASan/UBSan, Qt Quick Test, inspeção visual real por screenshots, auditoria de segurança, `desktop-file-validate`, instalação staged local e empacotamento `.deb`/`.tar.gz`) passaram com 100% de aprovação. A validação física em controle DualSense real (**T13**) permanece pendente de execução manual pelo proprietário do hardware.

| Fase | Estado | Evidência / bloqueio |
|---|---|---|
| 0 — ambiente e baseline | Done | Pop!_OS 24.04 LTS / COSMIC / Wayland auditado; branch `feat/sensepanel-desktop`; presets `debug`/`release`/`asan`; `/usr/local/bin/dualsensectl 0.7.0` validado em leitura |
| 1 — fundação | Done | CMake + Ninja + C++20 + Qt `6.4.2` + `sensepanel_core` + `sensepanel_qml`; DTOs, validadores, `XdgPaths`, `AppSettings`, ativos SVG originais e `THIRD_PARTY_NOTICES.md` |
| 2 — integração CLI | Done | `CommandBuilder`, `CliParser`, `ExecutableResolver`, `QProcessRunner`, `FakeProcessRunner`, `DualSenseClient`, `DeviceListModel`; T01–T06 aprovados (0 falhas) |
| 3 — shell visual e dashboard | Done | `Theme` singleton Graphite/Porcelain/Electric Blue, 13 componentes reutilizáveis, navegação responsiva 1180×780 / 850×580, `OverviewPage`, selo DEMO permanente |
| 4 — configurações de hardware | Done | `LightingPage`, `TriggersPage` (todos os modos tipados + editor 10 zonas + painel Expert Raw com confirmação), `AudioPage` (incluindo `monoheadphone` condicional), `HapticsPage` |
| 5 — perfis e automação | Done | `ProfileRepository` (schema v1 estrito, <= 256 KiB, `QSaveFile`), `ProfileApplier` (sequencial, cancelável, parcial), presets locais, associação por serial opt-in; T07 aprovado |
| 6 — integração Linux e input tester | Done | `BlueZClient` (D-Bus assíncrono), `UdevMonitor`, `SdlInputProvider` + `FakeInputProvider`, `TrayController` + `LowBatteryNotifier`, `AutostartManager`, `SystemThemeDetector`, `InputTesterPage`, `DiagnosticsPage`; T09/T10 aprovados |
| 7 — acabamento e acessibilidade | Done | `pt-BR`/`en-US` compilados via `qt_add_lrelease`, alto contraste, movimento reduzido, 20 screenshots reais renderizados (dark/light × 1180×780 / 850×580) e auditados; corrigidos `SenseComboBox`, `SenseSwitch`, alinhamento de `SliderSpinRow` e barras L2/R2; T08 aprovado |
| 8 — validação e entrega | Done | Release 8/8 CTest, Debug 8/8 CTest, ASan/UBSan 7/7 CTest, auditoria de segurança (T12), `desktop-file-validate`, staging install, CPack `.deb`/`.tar.gz` + `SHA256SUMS`, CI `.github/workflows/ci.yml`, `README.md` atualizado |

## Environment audit (2026-12-01)
- **OS**: Pop!_OS 24.04 LTS (`noble`), kernel `7.1.5-76070105-generic`, `x86_64`
- **Desktop / Session**: COSMIC (`cosmic-comp 0.1~1795208846~24.04~0681eaf`, `cosmic-applets 1.11.0`), `XDG_SESSION_TYPE=wayland`
- **Toolchain**: `g++ 13.3.0`, `cmake 3.28.3`, `ninja 1.11.1`, `Qt 6.4.2`, `SDL2 2.30.0`, `libudev 255.4`, `desktop-file-validate`, `cpack`, `dpkg-deb`
- **External CLI**: `/usr/local/bin/dualsensectl 0.7.0` (`--version` e `--help` validados sem tocar hardware)

## Decision log
- Executável `sensepanel`, App ID provisório `io.github.sensepanel.SensePanel`.
- Compatibilidade estrita com Qt `6.4.2`: removida propriedade `font.features` (Qt 6.7+) detectada pelo `test_qml_ui`; detecção de tema do sistema via portal XDG D-Bus (`org.freedesktop.portal.Settings`) + fallback `QPalette`.
- Propriedade QML `onAccent` renomeada para `accentText` (evitando conflito com sintaxe de signal handler QML `on<Signal>`).
- `monitor` e `update` excluídos da factory de comandos e verificados por teste estático (`test_security_and_smoke`).
- Licença do projeto mantida como provisória (recomendada MIT para o código original) em `assets/THIRD_PARTY_NOTICES.md`.

## Acceptance Matrix (P01–P17 / T01–T13)

| ID | Status | Evidência real |
|---|---|---|
| P01 | Verified (mock/fake CLI) | `CliParser::parseList`, `DeviceListModel`, `test_cli_parser`, `test_process_runner`, `test_security_and_smoke`; físico pendente (T13) |
| P02 | Verified (mock/UI) | `OverviewPage.qml`, `BatteryIndicator.qml`, `test_cli_parser`, `test_qml_ui`, screenshots `overview_*.png` |
| P03 | Verified (mock/UI) | `LightingPage.qml`, `CommandBuilder`, `test_command_builder`, screenshots `lighting_*.png` |
| P04 | Verified (mock/UI) | `TriggersPage.qml`, `TriggerChart.qml`, `CommandBuilder`, `test_command_builder`, `test_qml_ui`, screenshots `triggers_*.png` |
| P05 | Verified (mock/UI) | `AudioPage.qml`, `CommandBuilder` (incl. `monoheadphone` sob capability 0.7.0), `test_command_builder` |
| P06 | Verified (mock/UI) | `HapticsPage.qml`, `CommandBuilder::makeAttenuationRequest`, `SdlInputProvider`/`FakeInputProvider` rumble <=1s com stop, `test_platform_services` |
| P07 | Verified (automated) | `ProfileRepository`, `ProfileApplier`, `ProfilesPage.qml`, `test_profiles`, screenshots `profiles_*.png` |
| P08 | Verified (automated) | Associação local por serial + autoaplicação opt-in 1× por época sem expert/mic implícito (`test_profiles`) |
| P09 | Verified (mock/fallback) | `TrayController` + `LowBatteryNotifier` + degradação quando indisponível (`test_platform_services`); SNI COSMIC real pendente (T13) |
| P10 | Verified (automated) | `DiagnosticsPage.qml`, `AppController::buildRedactedDiagnosticsReport`, `test_security_and_smoke` |
| P11 | Verified (mock/UI) | `SdlInputProvider` (compilado com SDL2 2.30.0) + `FakeInputProvider` + `InputTesterPage.qml`, `test_platform_services`, `test_qml_ui`, screenshots `input_*.png` |
| P12 | Verified (automated) | `AppSettings`, `PreferencesPage.qml`, `AutostartManager`, `test_qml_ui`, `test_platform_services` |
| P13 | Verified (mock/D-Bus build) | `BlueZClient` (Qt D-Bus assíncrono, filtro VID/PID DualSense) + `FakeBlueZClient`, `test_platform_services`; físico pendente (T13) |
| P14 | Verified (automated/UI) | Modo Demo isolado com selo DEMO permanente, simulador de cenários e namespace próprio (`test_security_and_smoke`, `test_qml_ui`, screenshots) |
| P15 | Verified (local) | CMake presets, CTest 8/8, `desktop-file-validate`, staging install, `dist/sensepanel_1.0.0_amd64.deb`, `dist/sensepanel-1.0.0-Linux.tar.gz`, `SHA256SUMS` |
| P16 | Verified (automated/UI) | Navegação por teclado, anéis de foco, `Accessible.name`, alto contraste, movimento reduzido, `pt-BR`/`en-US`, responsivo 850×580 e 1180×780 (`test_qml_ui`, screenshots) |
| P17 | Verified (automated/UI) | Painel Expert Raw recolhido, validação 0–255, confirmação explícita, bloqueado em perfis/autoaplicação (`test_command_builder`, `test_profiles`, `TriggersPage.qml`) |
| T01 | Passed | `test_command_builder` (Debug, Release, ASan) |
| T02 | Passed | `test_command_builder` (Debug, Release, ASan) |
| T03 | Passed | `test_cli_parser` com `fixtures/cli-fixtures.json` (Debug, Release, ASan) |
| T04 | Passed | `test_process_runner` executando `fake_dualsensectl` via `QProcessRunner` (Debug, Release, ASan) |
| T05 | Passed | `test_client_queue` incl. coalescing, backoff 30s, epoch, 100 ciclos connect/disconnect (Debug, Release, ASan) |
| T06 | Passed | `test_process_runner` (unknown version read-only fallback, missing CLI, permission denied) |
| T07 | Passed | `test_profiles` (schema v1, atomic save, duplicate UUID, oversize >256 KiB, partial apply abort, auto-apply 1×/época) |
| T08 | Passed | `test_qml_ui` (Qt Quick Test offscreen) + 20 screenshots reais renderizados e auditados |
| T09 | Passed | `test_platform_services` (BlueZ mock, tray fallback, low-battery state machine, XDG autostart) |
| T10 | Passed | `test_platform_services` (FakeInputProvider axes/buttons/touch/gyro, no background capture, rumble stop) |
| T11 | Passed | `test_security_and_smoke` (demo, missing CLI, fake CLI, executável `--version`) + staging smoke `./staging/usr/bin/sensepanel --version` |
| T12 | Passed | `test_security_and_smoke::testSecuritySourceAudit` + grep estático (`QProcess::start` apenas em `QProcessRunner.cpp:145`, zero shell/sudo/network/monitor/update) |
| T13 | Not Run (Pending physical hardware) | Checklist documentado em `README.md` para validação manual em controle DualSense físico |

## Test evidence
- `2026-12-01` — `ctest --preset debug --output-on-failure` → **8/8 Passed (100%)**, 2.69 s (`QT_QPA_PLATFORM=offscreen`)
- `2026-12-01` — `ctest --preset release --output-on-failure` → **8/8 Passed (100%)**, 2.68 s (`QT_QPA_PLATFORM=offscreen`)
- `2026-12-01` — `ctest --preset asan -E test_qml_ui --output-on-failure` → **7/7 Passed (100%)**, 1.92 s (ASan + UBSan)
- `2026-12-01` — `desktop-file-validate packaging/io.github.sensepanel.SensePanel.desktop` → exit 0
- `2026-12-01` — `readelf -d staging/usr/bin/sensepanel | grep -E 'RPATH|RUNPATH'` → sem RPATH/RUNPATH inseguro
- `2026-12-01` — `./staging/usr/bin/sensepanel --version` → `SensePanel 1.0.0` (exit 0)
- `2026-12-01` — Captura real de 20 screenshots PNG (`overview`, `lighting`, `triggers`, `profiles`, `input` × `dark`/`light` × `1180x780`/`850x580`) em `screenshots/` (ignorado pelo git) e revisão visual concluída após correção de ComboBox/Switch/SliderSpinRow/ProgressBar.

## Local Release Artifacts (`dist/`)
- `dist/sensepanel_1.0.0_amd64.deb` (`739 KiB`) — SHA256: `7ec2bd78bbc1267c454d62058003a6c4e55d0435193a1f2db344e54f5ad5b49a`
- `dist/sensepanel-1.0.0-Linux.tar.gz` (`738 KiB`) — SHA256: `bf8a450ccb6f1a31aac0c2b6fd687b844caec6bed50c7080dc6b14f6fe67be27`
- `dist/SHA256SUMS` gerado e conferido; conteúdo do `.deb` e `.tar.gz` inspecionado via `dpkg-deb -I`, `dpkg-deb -c` e `tar -tzf` (sem arquivos privados, caches ou binários de terceiros). Instalação global do `.deb` não executada (requer autorização/ambiente descartável).

## Known issues and pending physical validation
- **Validação física (T13) pendente**: nenhum comando foi enviado a controle DualSense físico nesta execução automatizada. Validar manualmente conforme checklist em `README.md` (USB/BT, bateria real, direção dos 5 LEDs, `led-brightness 0–2`, efeitos de gatilho em força baixa, áudio USB/BT, SDL2 input/rumble, convivência com Steam e applet de tray no COSMIC).
- `desktop-file-validate` emitiu aviso informativo (*hint*) sobre múltiplas categorias principais (`Utility;Game;`), conforme especificado em `docs/LINUX_INTEGRATION.md`, saindo com código `0`.
- A escolha de licença que estava pendente na versão 1.0 foi concluída na versão 1.1.1 (MIT).


## 1.0.1 — controller artwork and lighting reliability

- Replaced the generic controller schematic in the live QML preview with hand-authored, scalable front-view vector artwork based on the user’s black DualSense reference; no reference image is shipped.
- Enabled explicit lighting edits to send automatically by default (debounced), including player LEDs and auxiliary brightness; manual mode remains available. Preserve batch errors, zero-valued RGB/brightness, and device identity when switching connections.
- Added a fake-CLI regression for a failed RGB write followed by successful auxiliary writes. Physical RGB/LED behavior and exact visual fidelity require validation on the user's controller; CI/build status must be checked separately.


## 1.0.2 — RGB release sequence and controller skins

- Previous 1.0.1 PR CI completed successfully (build, CTest and package staging).
- Replace firmware-default `lightbar on` with `lightbar off` before custom RGB, including profile application, based on upstream issues #12 and #49. Preserve explicit off in profiles.
- Ten selectable, persistent procedural controller appearances; all artwork remains local and vector-based. Remove redundant preview captions and simplify lighting labels.
- Regression checks cover command ordering and skin persistence. New CI and physical RGB verification remain pending at commit time.


## 1.0.3 — reliable artwork and global appearance gallery

- Replace Canvas renderer with local, hand-authored SVG shells and native QML overlays for LEDs, sticks, and input highlighting. No photographic assets.
- Shared toolbar thumbnail and visual gallery on all nine routes; Midnight Black remains the default, selection persists. Preferences opens the same gallery.
- QML regression checks the global preview and Image.Ready for all ten vector skins across all routes. CI and physical visual review pending at commit time.


## 1.0.4 — direct controls and cleaner settings

- Remove routine Apply buttons for lighting, audio volume, haptics and typed trigger effects. Explicit edits dispatch automatically with bounded debounce and target/session guards. Opening pages or selecting a target does not write. Profiles retain an explicit Use profile action; expert raw effects retain confirmation.
- Improve layout hierarchy, RGB sliders, color preview and intensity semantics. Add QML regression exercising automatic volume, attenuation and trigger writes. CI of 1.0.3 completed successfully; 1.0.4 CI and hardware tests pending at commit time.

## 1.1.0 — battery alerts, desktop layout and user installation

- Added opt-in charge and low-battery thresholds, per-controller cycle persistence and background reads for identifiable devices with alerts enabled. Verified the charge buckets against the pinned dualsensectl source. No physical cutoff backend is verified for either controller.
- Reorganized navigation, device context, overview, audio, lighting and preferences. Captured demo renders at 1180×780 and 850×580 in dark and light. No physical controller or live COSMIC notification delivery was tested.
- Debian 13 / Qt 6.8.2: release build and all eight CTest targets passed. QML covers keyboard threshold editing, disabled physical cutoff and rendered controller skins. Fake CLI integration covers polling both controllers. The SVG image plugin is a separate dependency on Debian 13.
- Installed with scripts/install.sh into a temporary prefix containing a space, validated the desktop entry, verified the installed version and generated DEB and TGZ with CPack. On COSMIC the remaining physical test is documented in docs/DUALSENSECTL.md.

## 1.1.1 — stable distribution and first connection

- Owner approved MIT for original code. LICENSE is installed with the application, and the third-party notices identify the controller artwork, dependencies and screenshot.
- Added stable and development update channels. A local Git fixture with different main and tagged revisions exercised both channels, including unavailable and prerelease tags.
- Built the release with Qt 6.8.2 on Debian 13. All eight CTest targets passed, including detecting a CLI installed after startup. Captured the overview from the real executable in isolated demo mode at 1180×780.
- CPack generated the DEB and TGZ. The main release job installs the Ubuntu package in a clean container, runs demo mode, attaches both packages and SHA256SUMS, and downloads the published assets for verification. Physical controller/COSMIC validation remains pending.


## Product presentation

Added concise English and Brazilian Portuguese READMEs, original vector banner, detailed guide preservation, preliminary Arch build documentation, contribution/issue templates, roadmap and scripts for real screenshot capture, screenshot tour, social preview, metadata setup and validation. Existing release automation and app icon are retained. New scripts require local execution; no new screenshots, video or physical Arch validation are claimed. Repository metadata and social preview require authorized local configuration.


## Layout alignment and README cleanup

Removed the overview screenshot from both landing READMEs while preserving the asset. Static QML review identified uneven button groups, compact icon alignment and narrow trigger-zone controls. Centered shared button content, aligned settings slots, tightened toolbar layout, and used responsive button grids. Added geometry regression checks for compact toolbar and navigation. Real desktop screenshot review remains pending; this is not a claim that every page is visually verified.


## Trigger selector, stable toolbar and camo artwork

Reworked shared ComboBox delegates and popup sizing; trigger options use a stable explicit model and validated mode changes. Reserved fixed toolbar widths and a persistent activity slot, and synchronized selection to stable device IDs. Replaced sparse mirrored camo blobs with asymmetric layered gray vector shapes. Added QML regression coverage for actual menu item clicks and selector geometry across queued edits. Physical and desktop visual verification remain pending until run locally; CI will validate the automated suite.


## Expanded controller appearance catalog

Added 40 locally bundled controller skins (50 total), including the publicly documented commercial editions found as of 2026-12-02 and four explicitly announced future variants. Existing preference keys are retained. Added searchable, collection-filtered, virtualized appearance grid and colored stick assets where relevant. Artwork is an original stylized approximation of product colors and motifs, not a photographic reproduction or hardware capability change. No remote runtime assets. Added catalog-wide resource and preference checks and gallery filtering tests; CI and desktop visual review are pending.
