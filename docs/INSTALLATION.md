# Installation and compatibility

[English README](../README.md) · [Guia em português](USER_GUIDE.pt-BR.md)

## Ubuntu 24.04 and Pop!_OS

Use the [release DEB](https://github.com/matbdev/sensepanel/releases/latest) for x86_64. Save the package and SHA256SUMS in the same directory, then run `sha256sum --ignore-missing -c SHA256SUMS`. Install with `sudo apt install ./<downloaded-package>.deb` (replace the placeholder). Close the previous instance, including its tray icon, before updating. The Ubuntu release tarball depends on Ubuntu-compatible system libraries.

## Arch Linux (preliminary)

Install native dependencies on a fully updated system:

```bash
sudo pacman -Syu --needed base-devel git cmake ninja qt6-base qt6-declarative qt6-svg qt6-tools sdl2-compat systemd-libs desktop-file-utils
```

Package names follow the [Arch Qt 6 packages](https://archlinux.org/groups/x86_64/qt6/) and [SDL2 compatibility package](https://archlinux.org/packages/extra/x86_64/sdl2-compat/). Bluetooth requires a working BlueZ service and desktop pairing.

For the external CLI, install the build requirements `meson`, `hidapi` and the dependencies above. Obtain [dualsensectl](https://github.com/nowrep/dualsensectl), review the source and choose the supported version (0.7.0 reference); build following its upstream instructions. SensePanel looks for it in /usr/bin or /usr/local/bin, or accepts a validated absolute path under Diagnostics.

Clone SensePanel and run `./scripts/install.sh` to build, test and install into ~/.local. Use `./scripts/install.sh --update` (requires authenticated GitHub CLI for private releases) or `./scripts/install.sh --main` to build from main. Do not mix system DEB and user-local installations without checking which binary your launcher resolves.

## Validation

Ubuntu automated validation does not certify Arch or physical controller operation. Before claiming Arch support, record OS/kernel, Qt, SDL, desktop, CLI and firmware versions, run `bash scripts/verify.sh`, then exercise USB and Bluetooth, lighting, audio, triggers, battery alerts, tray and input tester using the physical checklist in [TESTING.md](TESTING.md) and the [detailed guide](USER_GUIDE.pt-BR.md).

Never run the GUI as root. For permission problems, prefer the distribution's existing udev rules and the least-privilege guidance in the detailed guide. Steam Input may override lighting and effects.

## Source builds and developer notes

The detailed guide contains full Ubuntu development dependencies and CMake commands. Build and run with `cmake --preset release`, `cmake --build --preset release` and `./build/release/sensepanel --demo`. No hardware is required for demo mode.
