<p align="right">
  <strong>zh_CN</strong> · <a href="CONTRIBUTING.md">English</a>
</p>

# Contributing Guide

Thank you for contributing code, documentation, firmware, and feedback to FoloToy AI Passport. This repository serves as the open-source development baseline for wearable AI hardware aimed at AI agents. It is frequently forked for customization; fork conventions are documented in [`docs/fork-guide.zh_CN.md`](../docs/fork-guide.zh_CN.md).

## Before You Begin

- Read [`AGENTS.zh_CN.md`](../AGENTS.zh_CN.md) first: it is the authoritative entry point and rule index for AI agents, not a replacement for this guide.
- Read the hardware capability contract in [`README.zh_CN.md`](../docs/README.zh_CN.md) and the full hardware context in the [AI Hardware Development Guide](../docs/hardware-design/AI_HARDWARE_DEVELOPMENT_GUIDE.zh_CN.md).
- Follow [`CODE_OF_CONDUCT.md`](CODE_OF_CONDUCT.md) when participating in the community; see [`SUPPORT.md`](SUPPORT.md) for general usage questions.
- Do not commit credentials, tokens, authorization files, or personal data.
- Keep the `main` branch synced with the upstream baseline; fork users should develop on `feature/*` branches (see `docs/fork-guide.md`).

## Development and Verification

Use ESP-IDF 5.5.3. On a fresh machine, follow the [environment setup guide](../docs/development/engineering/environment-setup.zh_CN.md) first.

Prefer running the repository firmware gate when building. For fresh installs or full resets, write the verified merged image to `0x0`; for upgrades that preserve Wi-Fi and user data, write only to the `0x10000` app partition—never write an app image to `0x0`. See the [Safe Flashing Guide](../docs/safe-flashing.zh_CN.md). The direct IDF commands below are only for incremental development.

```bash
source <ESP-IDF-v5.5.3-path>/export.sh
idf.py --version               # Must output ESP-IDF v5.5.3
./tools/validate.sh --firmware # Preferred: build merged firmware
idf.py app-flash               # Write only app partition 0x10000, preserving config
idf.py flash monitor           # Optional: flash current build and view serial logs
idf.py fullclean               # Clear generated state if config is stale (do not use to wipe source edits)
```

`bash build.sh` searches for ESP-IDF via `IDF_DIR`, `IDF_PATH`, or common installation paths, using the same command on macOS, Linux, WSL, and Git Bash.

The current baseline includes a pure-logic test that runs without hardware:

```bash
cc -std=c11 -Wall -Wextra -Werror -Imain \
  tests/test_ui_pixel_math.c main/ui_pixel_math.c \
  -o /tmp/test_ui_pixel_math
/tmp/test_ui_pixel_math
```

This repository provides a single validation entry point for both local development and CI:

```bash
./tools/validate.sh --static
./tools/validate.sh --firmware  # Requires ESP-IDF 5.5.3 environment activated
./tools/validate.sh             # Full gate
```

Follow the verification requirements in [`docs/development/build-and-test.zh_CN.md`](../docs/development/engineering/build-and-test.zh_CN.md): a clean `idf.py build` is the minimum automated check, not hardware acceptance. Record build results and on-device results separately, and never describe a passing build as passing hardware verification.

## Submitting a Pull Request

1. Create a short-lived `feature/*` branch from `main`, keeping each PR focused on one clear problem.
2. Title PRs as `<type>(<scope>): <short description>`, e.g. `feat(bsp): ...` or `docs: ...`. See [`docs/contribution/commit-and-pr.zh_CN.md`](../docs/contribution/commit-and-pr.zh_CN.md) for allowed types.
3. Review the full diff to ensure there are no credentials, unrelated generated files, or unintended edits.
4. Follow the PR requirements in `docs/contribution/commit-and-pr.md`: specify the hardware/revision tested, summarize behavior changes, report build and on-device results, link related issues, and explicitly record observed on-device results for pin, display rotation, codec clock, ADC, or DMA changes.
5. Wait for CI and review; do not push directly to `main` without an explicit maintainer exception.

Small documentation fixes are welcome directly via PR. For larger changes involving hardware, architecture, or user data, open an issue first to discuss scope and compatibility.

## Contribution Licensing

This repository is licensed under the [MIT](../LICENSE) License. By submitting a contribution, you agree that your contribution will be incorporated under its MIT terms.

## Security Vulnerabilities

Do not disclose vulnerabilities, credentials, or exploitable details in public issues, Pull Requests, or discussions. Follow the private reporting process in [`SECURITY.md`](SECURITY.md).
