<div align="center">

<img src="docs/images/sensepanel-hero.svg" alt="SensePanel — Your controller. Your way." width="100%">

<a href="https://www.kernel.org/"><img src="docs/images/badges/linux.svg" alt="Linux" height="30"></a>&nbsp;
<a href="https://www.qt.io/"><img src="docs/images/badges/qt.svg" alt="Qt 6" height="30"></a>&nbsp;
<a href="LICENSE"><img src="docs/images/badges/mit.svg" alt="MIT License" height="30"></a>&nbsp;
<a href="https://github.com/matbdev/sensepanel/actions/workflows/ci.yml"><img src="docs/images/badges/ci.svg" alt="CI and tests — view workflow status" height="30"></a>

[**Download / Releases**](https://github.com/matbdev/sensepanel/releases/latest) · [Issues](https://github.com/matbdev/sensepanel/issues) · [Roadmap](ROADMAP.md) · **English** · [Português (Brasil)](README.pt-BR.md)

</div>

# SensePanel

Take control of your DualSense on Linux. Customize lighting, adaptive triggers, audio and vibration in a native Qt 6 desktop application, monitor battery levels, and save your favorite settings as profiles.

![SensePanel overview in demo mode](docs/images/overview.png)

## Highlights

| Feature | What you can do |
| --- | --- |
| Lighting | Pick RGB colors, adjust brightness and player LEDs in real time. |
| Adaptive triggers | Tune L2 and R2 independently with validated effects and a zone editor. |
| Battery | Monitor controllers and receive configurable low-battery and charge-threshold alerts. |
| Audio and haptics | Adjust microphone, output routing, volume and vibration. |
| Input tester | Visualize buttons, sticks, triggers and supported sensors. |
| Personalization | Choose controller appearances, light/dark themes and reusable profiles. |

USB and Bluetooth · Local settings · No account or runtime telemetry · Isolated demo mode.

## Get started

### Pop!_OS / Ubuntu 24.04 (AMD64)

Download the DEB and optional SHA256SUMS from the [latest release](https://github.com/matbdev/sensepanel/releases/latest). Install the downloaded package (adjust the filename to match):

```bash
sudo apt install ./sensepanel_1.1.1_amd64.deb
```

Open SensePanel from your application launcher. Install [dualsensectl](https://github.com/nowrep/dualsensectl) separately for physical controllers. Connect over USB or pair over Bluetooth using desktop settings. Explore without hardware using Demo Mode or `sensepanel --demo`.

### Arch Linux (preliminary compatibility)

Build natively from source instead of using the Ubuntu DEB or tarball.

```bash
sudo pacman -Syu --needed base-devel git cmake ninja qt6-base qt6-declarative qt6-svg qt6-tools sdl2-compat systemd-libs desktop-file-utils
git clone https://github.com/matbdev/sensepanel.git
cd sensepanel
./scripts/install.sh
```

See [installation and compatibility](docs/INSTALLATION.md) for external CLI dependencies and update instructions. Arch hardware and desktop behavior still need documented testing.

## Compatibility

| Platform | Status |
| --- | --- |
| Ubuntu 24.04 (x86_64) | Automated build, tests and package smoke test |
| Pop!_OS / COSMIC | Target desktop and DEB distribution |
| Arch Linux (x86_64) | Preliminary source-build instructions; validation pending |
| Other Linux distributions | Potential source-build support; not verified |

DualSense and DualSense Edge are target controllers. Feature availability depends on transport, firmware, permissions and CLI version (verified reference 0.7.0). Successful writes do not imply hardware readback. Battery percentages are estimates; charge alerts notify the user, not physically stop charging.

## Documentation

- [Install, update and troubleshoot](docs/INSTALLATION.md)
- [Detailed Portuguese user guide](docs/USER_GUIDE.pt-BR.md)
- [Architecture](docs/ARCHITECTURE.md) · [Testing](docs/TESTING.md) · [Security design](docs/SECURITY.md)
- [Contributing](CONTRIBUTING.md) · [Changelog](CHANGELOG.md) · [Roadmap](ROADMAP.md)
- [Presentation and visual assets](docs/PRESENTATION.md)

## License

[MIT](LICENSE). See [third-party notices](assets/THIRD_PARTY_NOTICES.md). SensePanel is an independent project, not affiliated with Sony.
