---
name: qt-qml-design
description: Implement and review SensePanel Qt Quick screens, theme tokens, accessible components, responsive layouts, and actual visual quality gates.
---

# Qt/QML design workflow
Read `docs/DESIGN_SYSTEM.md` and `docs/SCREENS.md` before creating UI. Establish original assets and singleton theme tokens. Implement shell and shared components before pages. Prefer Qt Quick layouts and implicit sizes, not fixed absolute placement. Use visible strings through qsTr or C++ tr; provide accessible labels and focus, disabled reasons and error states. Apply dark/light/system themes and reduced motion. Distinguish observed, desired, demo and unverified values. Make numeric controls accessible and validated; charts illustrate effects, not measured physics. Do not expose backend calls directly to arbitrary strings. Build after changes; run QML tests and capture actual screenshots at specified sizes and themes where possible. Review clipping, density, contrast and navigation; fix issues before declaring done. Record evidence or limitation in STATUS.md.
