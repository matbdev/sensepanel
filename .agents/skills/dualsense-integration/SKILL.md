---
name: dualsense-integration
description: Implement or modify the typed dualsensectl, BlueZ, SDL, discovery, polling, device targeting, and profile integration safely; validate CLI source-derived contracts.
---

# Hardware integration workflow
Read `docs/DUALSENSECTL.md`, `docs/ARCHITECTURE.md`, `docs/LINUX_INTEGRATION.md`, `docs/SECURITY.md`, `contracts/cli-contract.json`. Verify installed version and capability; never guess commands. Build typed argv with absolute executable, no shell, validated serial and ranges before casts, reject ambiguity. Exclude monitor and update; raw expert only explicit. Async QProcess, timeout, bounded output, stderr checks even exit zero, stale epoch prevention. Separate observed and desired state; report sent-unverified. Do not apply effects during startup/test. Fake CLI and fixtures first, test every safe command and invalid input. Use BlueZ system bus only for explicit already-paired device actions. No privilege escalation, input capture in background, or firmware writes. Record real vs simulated verification separately.
