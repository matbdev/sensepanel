# Sources and verification notes

Reference date: 2026-12-01. The design and product requirements are original project decisions, not upstream guarantees.

## DualSensectl
- Repository: https://github.com/nowrep/dualsensectl
- Source: https://github.com/nowrep/dualsensectl/blob/main/main.c (blob 9c92b4b689c620d156c509c41cfbfa5f1ad38a29 at inspection; tree d3ae2fa272e1bf9a5c08a0ded3f374b40f7c73ac). Verify actual source at execution. These are blob/tree identifiers, not commit identifiers.
- Build: https://github.com/nowrep/dualsensectl/blob/main/meson.build (0.7.0 at inspection).
- Releases: https://github.com/nowrep/dualsensectl/releases
- Main source sections: list/dispatch ~1597–1851, battery/info ~460–555, illumination/audio ~556–780, trigger validation ~810–1035, monitor ~1038–1200, firmware update ~1200–1545. Source-derived CLI contract is not copied code.
- Source confirms hidden monoheadphone, error propagation limitations, serial list format, battery bucket estimates, explicit firmware file and monitor shell hooks. Real hardware behavior not tested here.

## Qt / Linux
- QProcess: https://doc.qt.io/qt-6/qprocess.html (use individual arguments, async signals; verify availability on installed Qt).
- Qt Quick Controls: https://doc.qt.io/qt-6/qtquickcontrols-index.html
- CMake QML module: https://doc.qt.io/qt-6/qt-add-qml-module.html
- QSystemTrayIcon: https://doc.qt.io/qt-6/qsystemtrayicon.html (runtime availability check).
- Qt D-Bus: https://doc.qt.io/qt-6/qtdbus-index.html
- BlueZ: https://github.com/bluez/bluez/tree/master/doc (Device1 and ObjectManager contracts; verify current version).
- SDL2: https://wiki.libsdl.org/SDL2/CategoryGameController (feature/API version checks).
- COSMIC: https://github.com/pop-os/cosmic-epoch (verify installed behavior; no tray guarantee).
- Desktop entry: https://specifications.freedesktop.org/desktop-entry-spec/latest/
- Agent skills: https://developers.openai.com/plugins/concepts/skills (SKILL.md frontmatter name/description); repository `.agents/skills` intended for Codex, with explicit AGENTS.md fallback if agent discovery differs.

Other GUI projects were not used as source for implementation. No runtime package or code is bundled in this specification kit. This kit has not compiled or run the future application. The coding agent must verify system packages and actual hardware support.
