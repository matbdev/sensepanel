# Architecture

## Stack and constraints
C++20, Qt 6.4+ (Core, Gui, Qml, Quick, QuickControls2, Widgets, DBus, Test, QuickTest; Svg if required), CMake >=3.22 and Ninja. SDL2 optional at build time for input/rumble; detect version and actual supported APIs, never require exclusive device access. QML UI compiled via qt_add_qml_module; native Wayland, XCB fallback only if needed. Prefer system packages; no network at runtime. Use QApplication if tray integration requires it. Check minimum Qt APIs and avoid Qt 6.5+ functions unless guarded. The exact COSMIC version is unknown: discover locally.

## Proposed layout (agent creates)
```
CMakeLists.txt
CMakePresets.json
src/
  main.cpp
  domain/           # immutable DTOs, enums, validators
  services/         # IProcessRunner, QProcessRunner, DualSenseClient, discovery
  models/           # QAbstractListModel and device state
  platform/linux/   # BlueZClient, SDLInputProvider, tray, XDG paths
  profiles/         # repository, JSON validation, application orchestration
  app/              # AppController, state reducers, settings
qml/
  App.qml
  theme/
  components/
  pages/
assets/icons/
assets/illustrations/
i18n/
packaging/
tests/unit/
tests/integration/
tests/qml/
tests/fixtures/
.github/workflows/ci.yml
```
Keep supplied docs/contracts intact unless correction is justified. Prefer clear modules over framework-heavy patterns.

## Data flow
QML -> typed QObject facade -> domain validator -> command factory -> device queue -> QProcessRunner -> CLI -> parser -> result/state reducer -> QML. No QML direct process, arbitrary command, filesystem or D-Bus bridge. App controller exposes high-level actions, model properties and busy/error signals. Use Q_PROPERTY NOTIFY with stable lifetimes, no unnecessary context-property sprawl. Presentation does not parse stdout.

## Typed contracts
- DeviceKey: serial, transport enum USB/Bluetooth/Unknown. Normalize known serial case, reject malformed/ambiguous IDs for writes. Do not use list index, hidraw path or name as serial. Stable model key contains transport; CLI selects by serial only, so same serial on both transports is ambiguous and writes are blocked until resolved. `???` or duplicate identity may be displayed but never targeted by writes.
- DeviceSnapshot: key, verified model (optional), battery Reading<percent,status,timestamp>, firmware fields optional, connectivity, access state, capability flags, last error, epoch/generation.
- DesiredSettings: sparse typed lighting, trigger left/right, audio, attenuation. Each section stores lastRequestedAt and optional lastSent result; no false readback. Stale/missing values use optional fields, not zero.
- CliRequest: operation enum, optional DeviceKey, typed payload, timeout, read/write classification, sequence/epoch; no arbitrary string command.
- CliResult: status enum (Success, SentUnverified, NoDevice, PermissionDenied, Unsupported, InvalidInput, Timeout, ProcessError, ParseError, HardwareError, Cancelled, AmbiguousDevice), stdout/stderr bounded, exitCode optional, elapsed, epoch. Parse output separately from transport. `info` can return 0 with an error; writes can return 0 with stderr; check both.
- Capability: Available, Unsupported, Unknown, TemporarilyUnavailable; probe version/help, never trial a write to discover support. Some hidden options known from source must be enabled only for verified compatible version/build or exposed as not verified.

## Process execution and queues
Resolve configured executable from trusted install locations (`/usr/bin`, `/usr/local/bin`) or explicit user selection with warning; canonicalize path, reject missing/nonregular/nonexecutable, no current-directory resolution; do not silently execute unknown writable binaries. QProcess::start(program, QStringList args); use signals finished/errorOccurred/readyRead, QTimer watchdog, no waitForFinished on GUI thread. Set LC_ALL=C for stable parsing, minimal inherited environment (remove LD_PRELOAD/LD_LIBRARY_PATH or other injection variables as appropriate), no shell. Cap stdout/stderr, kill on overflow/timeouts, drain and dispose. Handle process start errors and shutdown cleanup.

Use one process globally at a time initially (safe across devices), logical per-device queue, low-priority reads vs explicit writes, bounded pending queue and coalescing of redundant refresh/live preview. On disconnect or target switch, increment epoch, cancel pending writes for that key, discard stale results; if in-flight write cannot be undone mark uncertain. Never issue untargeted writes. Poll list every 3–5s when active and 5–10s background, battery per selected device default 5s, backoff max 30s, firmware once per connection epoch or manual refresh. Keep timers independent of page lifecycle; stop when app exits. No automatic retries of writes. Use udev/BlueZ events to request debounced refresh if available. Do not use shell-based `monitor` in app.

## Profile persistence
JSON schema version 1, profiles UUID, label (1–80 chars), created/updated ISO UTC, sparse settings. Example:
```json
{"schemaVersion":1,"id":"c1e6c3b1-1d8e-41dd-a0d7-53d386ad8794","name":"Azul","settings":{"lighting":{"rgb":[0,112,255],"brightness":160},"triggers":{"left":{"effect":"off"},"right":{"effect":"feedback","position":3,"strength":2}}}}
```
Use QStandardPaths AppConfigLocation and AppDataLocation, QSaveFile atomic writes, strict schema/types/ranges/size (import <=256 KiB), reject unknown fields or unsupported schema, no file paths/commands in profiles. Keep local associations separate from export, no serial by default. Resolve duplicate IDs on import with a new UUID, validate before any write. Settings stored via QSettings or atomic JSON. Apply sequence: validate all, confirm target and diff; lighting -> player LEDs -> attenuation -> audio -> triggers (last); skip missing sections. Mode/speaker share audio flags and may override one another: display limitation, no readback claims. If error, halt remaining commands by default, show partial success, allow explicit retry; no blind rollback. Auto-apply only once per confirmed connection epoch and per association, never raw effects, never on app resume if stale identity; no autoapply microphone settings without explicit consent.

## Demo and testing
Inject IProcessRunner and IInputProvider through constructors; FakeRunner deterministic scenarios, no real process allowed in demo, fake telemetry marked demo persistently; separate storage namespace. Real CLI integration tests execute a test-owned fake executable via QProcess and verify args, errors, timeout, stale result, no shell interpretation. No hardware calls in default test suite. Qt Test/Quick Test, CTest, optional sanitizer configuration.
