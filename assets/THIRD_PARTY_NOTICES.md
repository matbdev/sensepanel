# Third-Party Notices & Asset Attribution

## Original Project Assets
All SVG icons, application emblem (`assets/icons/sensepanel.svg`), monochrome UI icons (`assets/icons/*.svg`), and the geometric DualSense-compatible controller schematic (`assets/illustrations/controller-schematic.svg`) were created originally for SensePanel. They do not contain Sony or PlayStation trademarks, logos, or copyrighted artwork.

The project license is provisional (recommended: MIT for original SensePanel source code) and remains pending final approval by the repository owner prior to public distribution.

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
