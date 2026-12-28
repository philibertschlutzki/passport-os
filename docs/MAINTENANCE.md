# Maintenance Guide

## Routine Small Changes

Locate the relevant module starting from `AGENTS.md` and the current status doc, edit the source code, and run the corresponding tests; run the full host regression suite before delivery. Update only the changed items and verification results in the current status doc instead of maintaining duplicate historical notes.

## Environment and Commands

Use ESP-IDF 5.5.3 (same version as CI).

**Windows users**: Work inside WSL `Ubuntu-24.04`, where ESP-IDF is installed at `/opt/esp-idf`. Enter the corresponding WSL path for this directory:

```bash
cd /mnt/f/WORK/AI硬件/passport-os-current
```

**macOS / Linux / WSL**: Enter the repository root:

```bash
bash tools/test-host.sh
bash build.sh            # Local development build
bash build.sh release    # Release-configuration build and verification
```

Host tests require Python 3, a C/C++ compiler, Node.js, and standard tools used by the scripts. The first firmware build requires preparing `managed_components` according to `dependencies.lock`; this trimmed directory does not include the ~210 MB download cache. The original directory has the same dependency cache—a copy can be reused if needed, but do not modify dependencies in the old directory.

`build.sh` searches for ESP-IDF in `IDF_DIR`, `IDF_PATH`, and common installation paths (`~/.espressif/v5.5.3/esp-idf`, `/opt/esp-idf`, `~/esp/esp-idf`), supporting both standard installs and macOS EIM installs. If another version is already activated, pass `IDF_DIR` explicitly to avoid mixing toolchains. `build.sh` regenerates the configuration from `sdkconfig.defaults` on every run so stale sdkconfig files cannot break the memory budget. Do not remove the CMake memory-configuration checks. `bash build.sh release` is a standalone release-configuration build and does not mean a release has been published; `diag` is a diagnostic build and must not be used as an official package.

Firmware delivery checks (in a shell with ESP-IDF loaded):

```bash
idf.py -B build merge-bin -o FoloToy-AI-Passport-full.bin
python3 tools/verify_firmware.py build
```

`python3 tools/check_repo.py --firmware-fork` runs repository checks; `bash tools/validate.sh --static` also runs `actionlint` and the full host test suite (the install script needs network access the first time tools are missing). Refer to `docs/CURRENT.md` for Git links and the current review branch.

## Device Updates

First confirm the actual serial port and the user's intended scope of operation. Full images are written to `0x0` and are only for first-time installs or full resets; routine upgrades preserve on-device data by default, updating only the `0x10000` app partition, reading back after write to verify, and confirming non-app regions remain untouched. Without explicit full-erase authorization, do not erase the entire flash or overwrite existing device data with a merged image.

Partition layout (see `partitions.csv`): bootloader `0x0`, partition table `0x8000`, NVS `0x9000/0x6000`, phy_init `0xF000/0x1000`, factory app `0x10000/0x400000`, cardid `0x410000`, storage `0x420000`.

For complete per-platform commands, backup steps, and recovery from mis-flashed offsets, see the [Safe Flashing Guide](safe-flashing.zh_CN.md). Core constraint: `idf.py -p <port> app-flash` or `esptool ... 0x10000 <app.bin>` writes only the app partition and preserves NVS (Wi-Fi/settings), cardid, and storage; writing an app image to `0x0` causes a boot loop with `rst:0x7 (TG0WDT_SYS_RST)` and `Invalid image block, can't boot`. Boot is considered healthy only when the serial log prints `Loaded app from partition at offset 0x10000`, `Passport OS Boot Complete`, and sending `v` reports `heap_ok=1`.

`firmware/passport-os-app.bin` has been updated to the rc.58 release-configuration app image; it is not a full initial image, and it does not update automatically when source code is edited and rebuilt. Only replace it after re-verifying and updating the status/checksum manifest. All firmware images are tracked by SHA256.

## Original Directory and Handoff Verification

The old project at `F:/WORK/AI硬件/passport-os` is the complete historical archive from before this cleanup, preserving old docs, builds, and release packages; the adjacent `_diag` directory holds on-device evidence and private backups. Maintain only the new directory day to day. Do not have AI load both projects at the same time.

`firmware/snapshot-manifest.json` stores SHA256 hashes of copied files and the source Git HEAD; that HEAD is for traceability only, as the snapshot includes uncommitted and newly added files. Source code and generated assets were copied byte-for-byte, and historical test outputs were excluded. On 2026-11-08, the pinned-version dependency cache was copied over and a full rc.57 release-configuration build and verification were completed from the new directory. The source snapshot still excludes regenerable `build-public` and `managed_components`.

This cleanup only adjusted `.gitignore` and the file list of the source packaging tool: including `AGENTS` and diagnostic default configs; public docs were restored in a subsequent remote baseline cleanup (see `docs/CURRENT.md`). Runtime source code, assets, tests, and build configs remain byte-for-byte unchanged. A dry-run of source packaging (without generating a release package) confirmed that the streamlined docs will be retained in the next packaging run.
