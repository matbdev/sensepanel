# Contributing to SensePanel

Thank you for helping improve SensePanel. Start with a [bug report or feature request](https://github.com/matbdev/sensepanel/issues).

- Read [AGENTS.md](AGENTS.md), [architecture](docs/ARCHITECTURE.md), [design system](docs/DESIGN_SYSTEM.md) and [security design](docs/SECURITY.md).
- Create a branch from main (e.g. `feat/short-description` or `fix/short-description`); never commit to main.
- Use single-line English Conventional Commits. Keep pull requests focused, with a conventional title and 2–4 short summary bullets.
- Run `bash scripts/verify.sh` before opening a PR. For UI changes, capture real demo screenshots using `bash scripts/screenshots.sh`.
- Document what was tested and what requires physical hardware. Do not include serial numbers, MAC addresses or private data in reports.

Keep hardware writes typed, validated and least-privileged. Do not run the GUI as root. Preserve English and Brazilian Portuguese localization, accessibility and the separation between requested and confirmed hardware state.
