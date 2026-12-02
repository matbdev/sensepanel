# Third-Party Notices & Asset Attribution

## Original Project Assets
The original SensePanel code and artwork are licensed under MIT (see LICENSE). The app emblem is in `assets/icons`, the controller illustrations and stick artwork are in `assets/illustrations`, and the interface glyphs are drawn by the QML components. The README screenshot shows the running application in demo mode. Product names and marks belong to their respective owners.

## Runtime & Build Dependencies (Not Bundled)
SensePanel links dynamically against system-installed libraries and invokes an external CLI utility separately:

1. **Qt 6 (Core, Gui, Qml, Quick, QuickControls2, Widgets, DBus, Svg, Test, QuickTest)**
   - Version tested: Qt 6.4.2 (Pop!_OS 24.04 / Ubuntu 24.04 distribution packages)
   - License: LGPL-3.0 / GPL-2.0 / GPL-3.0 / Commercial (distribution dynamic linking under LGPL-3.0 obligations)
   - Website: https://www.qt.io/

2. **SDL2 (optional at build time for Input Tester & bounded rumble test)**
   - Version tested: SDL 2.30.0
   - License: zlib License
   - Website: https://www.libsdl.org/

3. **libudev (optional at build time for hotplug notifications)**
   - Version tested: systemd/libudev 255.4
   - License: LGPL-2.1-or-later

4. **dualsensectl (External CLI — NOT bundled or linked)**
   - Reference version: `nowrep/dualsensectl` 0.7.0
   - License: GPL-2.0-only
   - Repository: https://github.com/nowrep/dualsensectl
   - Integration boundary: Executed strictly out-of-process via `QProcess` as a user-installed system utility. No source code from `dualsensectl` is copied or linked into SensePanel.

5. **BlueZ (External System D-Bus Service — NOT bundled)**
   - Interface: `org.bluez` (`org.freedesktop.DBus.ObjectManager`, `org.bluez.Device1`)
   - License: GPL-2.0-or-later / LGPL-2.1-or-later (system daemon)

## Trademark Notice
"PlayStation", "PS5", "DualSense", and "DualSense Edge" are trademarks of Sony Interactive Entertainment Inc. SensePanel is an independent, unofficial Linux utility and is not affiliated with, endorsed by, or sponsored by Sony Interactive Entertainment Inc.

## Appearance catalog
Controller artwork is drawn locally as stylized approximations of commercially released and publicly announced colorways. No manufacturer photographs or remote image assets are bundled. Game names and edition names identify the corresponding designs and remain the property of their respective owners. See [catalog references](../docs/CONTROLLER_SKINS.md).
