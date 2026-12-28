# AI Maintenance Guide

This is the current maintenance copy of Passport OS, organized on 2026-11-08. By default, read only this file and `docs/CURRENT.md`, then locate source files as needed for the task. Only read `docs/MAINTENANCE.md` when building or flashing.

- The user is satisfied with the current version; future work should focus on small, targeted fixes. Do not proactively expand features, refactor the entire project, or revisit historical decisions.
- This directory is the active location for changes; the old directory `F:/WORK/AI硬件/passport-os` is kept as a historical archive — do not sync changes between both.
- Do not traverse or read `firmware/`, `managed_components/`, `build*/`, generated font files, large test fixtures, or the old directory's `docs`, `_diag`, or `release` by default. Use `rg` to scope searches to relevant modules.
- `main/`, `components/`, and `bootloader_components/` contain the complete current source code; generated assets and third-party licenses must be preserved.
- Preserve other uncommitted changes. By default, upgrades keep configuration, identity, contact cards, and storage partitions; when the user explicitly requests a fresh install or full wipe, a full-chip erase is allowed after backing up, following the maintenance guide.
- Functional testing does not equal current draw or battery-life acceptance; serial-simulated button presses do not equal physical button or live microphone acceptance. The current version has not been publicly released as part of this reorganization.
- Run relevant tests after making changes; when delivering firmware, run the full host regression suite, ESP-IDF build, and firmware layout/SRAM checks.
- To update current status, edit only the necessary entries in `docs/CURRENT.md` — do not keep adding new milestone docs for every conversation. Put detailed temporary logs in the git-ignored `output/` directory; the next AI session does not need to read them by default.
