# Passport OS Open-Source Cleanup Audit Report

Audit date: 2026-10-25  
Audit target: Current workspace and firmware `0.2.0-rc.55` just fully flashed to `COM3`  
Audit goal: Determine what the open-source package should keep, what it should exclude, and how community users download, flash, and perform first-time setup.

This report presents the cleanup findings first without deleting workspace contents or changing current build defaults. Historical candidates, diagnostic evidence, and temporary build directories remain in place until the maintainer confirms the checklist.

## 1. Current Firmware Identity

| Item | Current value |
| --- | --- |
| Chip | ESP32-C3 |
| Flash | 8 MB |
| Firmware version | `0.2.0-rc.55` |
| Current app image | `passport-os-status-fixed.bin` |
| App image SHA256 | `112eb7d1cce27e2c47d60b5913f6da954120de3f549e34e02034c74679016466` |
| Current full image | `FoloToy-AI-Passport-full.bin` |
| Full image SHA256 | `985ea2f3afa4cbead16933dad2624a5942c8b86c82719a1d2b789aed3231a0f9` |
| ESP-IDF | 5.5.3 |
| Partitions | factory `0x10000 / 0x400000`, NVS `0x9000 / 0x6000`, storage `0x420000 / 0x200000` |
| Current build flags | `PASSPORT_PUBLIC_RELEASE=ON`, `PASSPORT_RADIO_HLS_TEST=OFF`, `PASSPORT_MUSE_USE_JOLLYBOT=ON` |

Full erase, 8 MB erased readback, full-image write, and readback verification all passed. First-boot logs confirmed no old Wi-Fi auto-connected, the open provisioning hotspot started normally, and the device stayed on the first-time setup page.

## 2. Features Actually Included in the Current Firmware

These features are compiled in `main/CMakeLists.txt` and belong to the current product scope, so their source code, assets, and tests should be retained:

- Home: profile, avatar/business card, weather, air quality, city directory, clock, open mobile provisioning.
- Launcher and Settings: four themes, brightness, auto-sleep, volume, key tones, Wi-Fi, network and time, timer recovery.
- Radio: city directory, recommended stations, MP3 playback, volume, sleep timer, and network status.
- Companion Voice: PC voice-input/hotkey bridge protocol, UDP audio, time sync, and local settings.
- Xiaozhi: WebSocket voice chat, Opus audio, OTA config, dialog state, and UI.
- Muse: BLE pairing, Noise protocol, TLS/HTTP proxy routing, chat pipeline, and device status.
- Games: Dog Game, Tetris, Voice Jump (the latter currently does not draw predicted trajectory or landing guide lines).
- Stopwatch and Pomodoro: timing, background recovery, and alert tones.
- Board support: ESP32-C3 pinout, ST7789 display, LVGL, ES8311 audio, ADC 3-button input, battery, power management, and USB Serial/JTAG.

## 3. Recommended Open-Source Package Structure

### Must Keep

```text
.
├── CMakeLists.txt / build.sh / dependencies.lock / partitions.csv
├── sdkconfig.defaults / LICENSE / README.md / README.zh_CN.md
├── .github/                         # CI, contributing, security, and support templates
├── bootloader_components/bl_early/  # Current early bootloader code
├── components/bsp/                  # Current board drivers
├── components/esp-wifi-connect/     # Provisioning, DNS, station connect, and saved Wi-Fi
├── components/noise_core/           # Muse Noise protocol, including Apache-2.0 notices
├── components/passport_muse/        # Muse adapter layer, including upstream license and NOTICE
├── main/                            # All compiled source, fonts, and built-in assets for current firmware
├── third_party/china-cities/        # MIT data and license needed to generate the city directory
├── tests/                           # Host tests, simulators, and test stubs
├── tools/                           # Build, verification, generation, and packaging scripts
└── docs/                            # Streamlined architecture, feature, release, and contribution docs
```

`main/apps/home/cities.json.gz`, `main/apps/radio/radio_cities.inc`, `main/fonts/city_symbols.txt`, and `main/ui_sfx_pcm.inc` are generated resources that get compiled into the firmware; their generator scripts and source data must also be kept.

### Must Not Enter the Open-Source Code Package

- `build/`, `build-*`, `managed_components/`, `.cache/`, `sdkconfig`, `.elf`, `.map`, `.bin`, `.log`: machine-generated or local configs. Components are fetched again via `dependencies.lock` and the ESP-IDF Component Manager.
- Historical archives from `rc.12–rc.55` under `release/`, old candidate directories, and old verification files: they are not current source code and make it easy for users to flash the wrong version.
- `_diag/`, `output/`, temporary previews, screenshots, private serial logs, and device verification directories: keep in the maintainer archive, not in the public source package.
- `all_chars.txt`, `ui_chars.txt`, `.impeccable/`, design-process drafts, and experimental assets not referenced by builds or tests.
- Old HLS-specific candidates, old release notes, historical visual audits, and duplicate feature docs; consolidate into current docs or move to historical archive.
- `web/phone-location.html` is not currently embedded by firmware CMake or the mobile provisioning page; exclude unless published as a standalone webpage.

### Items Requiring Separate Handling

1. **Muse avatar assets**: The firmware just flashed used the Jollybot frames in `main/apps/muse/muse_avatar_frames.c`; the repository also contains `muse_avatar_public_frames.c`, documented as an MIT public geometric avatar. Jollybot is not an Apache-2.0 or MIT asset and cannot be automatically relicensed just because the software source uses MIT. Recommend switching the public source default to `PASSPORT_MUSE_USE_JOLLYBOT=OFF` to ship the MIT geometric avatar, keeping Jollybot strictly as a maintainer build option after separate authorization.
2. **Muse upstream code**: `components/passport_muse/LICENSE`, `NOTICE.md`, and `components/noise_core/NOTICE.md` must stay with the source; Apache-2.0 code, Meta upstream origin, local adapter changes, and personal config defaults must be documented separately.
3. **Fonts and images**: Fonts are derived resources compiled into the firmware; source, generation parameters, and license notices must be preserved before open-sourcing. Recommend adding a unified `docs/THIRD-PARTY-NOTICES.md`.
4. **Network services**: Weather, IP city lookup, public radio streams, Xiaozhi services, and Muse proxies are not hosted by this project; docs should clearly explain network availability, third-party terms, and that users manage their own accounts/proxy configs.

## 4. Issues to Fix Before Release

- Both the `PASSPORT_MUSE_USE_JOLLYBOT` default and the public build path are currently `ON`, conflicting with the public avatar notice.
- `dependencies.lock` is ignored by `.gitignore`, even though it is an important input for reproducible builds; the public repo should unignore and commit it.
- The current workspace has many uncommitted changes and untracked files, so the current Git HEAD cannot be used directly as the release source.
- The version number is still `0.2.0-rc.55`. Recommend bumping the version for the formal community open-source release and keeping source, firmware, release notes, and SHA256 manifest consistent.
- `tools/package_firmware.py` already supports source snapshots and per-file hashing, but it must only be run after cleanup rather than reusing historical release ZIPs.

## 5. Recommended Community Installation Path

Regular users do not need AI or ESP-IDF first: download the matching `*-full.bin`, verify SHA256, write it to `0x0`, connect to the open `Passport-WiFi-xxxx` hotspot on first boot, and finish provisioning at `http://192.168.4.1`. Routine upgrades write a `*-app.bin` verified for the same partition table to `0x10000`.

Source developers install ESP-IDF 5.5.3 and run `bash build.sh release` or `./tools/validate.sh --firmware`. The build script regenerates `managed_components` and verifies partitions, app size, SRAM, and public default configs.

## 6. Audit Conclusion

The project already has the source code, build scripts, tests, and license foundations needed for open-sourcing; remaining issues are concentrated in excessive historical artifacts and the Muse avatar release boundary. Recommend creating a clean public branch defaulting to the MIT geometric avatar while keeping full feature source and essential tests, and separately confirming whether to publish Jollybot assets.

This report did not perform any deletions, default changes, or re-releases.
