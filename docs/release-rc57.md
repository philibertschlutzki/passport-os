# Passport OS 0.2.0-rc.57 · Community Release Candidate

Date: 2026-11-08. For FoloToy AI Passport (ESP32-C3 / 8 MiB Flash). This package has not been publicly released yet and awaits on-device acceptance testing by the maintainer.

## Contents

Consolidates the current maintained source: 13 app cards with unified titles and icons, phone provisioning and contact card, Weather, Radio, NetEase Cloud Music, Xiaozhi and global quick chat, voice lists and recurring reminders, AI News, Pomodoro, games, and more. Retains three standby optimizations: 250 ms serial polling when screen is off in non-audio foreground apps, 1 Hz Xiaozhi expression updates when screen is off, and at least 300 s before the next offline standby scan. Version bumped from rc.56 to rc.57 to distinguish this public-config candidate build.

Built with PASSPORT_PUBLIC_RELEASE=ON and an empty default Muse proxy; contains no maintainer Wi-Fi, personal profile, device identity, or full-flash device backup. External services still require users to configure networking, bind accounts, or meet service requirements on their own.

## Package Files

- `*-full.bin`: Full initialization image, flash offset `0x0`.
- `*-app.bin`: Application image, offset `0x10000`; only suitable for data-preserving upgrades with the same partition layout.
- `*-source.zip`: Source snapshot corresponding to this package, including dependency lockfiles.
- `manifest.json`, `SHA256.txt`, `source-files.sha256.json`: Image and source checksums.
- `verification.json`: Actual verification scope and results.

## Clean Install

**Full flash erase clears Wi-Fi, bindings/config, contact card, reminders, lists, and other local data. Save your own backup first.** ESP32-C3 hardware eFuse/MAC data is not erasable Flash data.

After installing Python esptool, replace PORT with the actual serial port on the command line and run from the directory containing the files:

```text
python -m esptool --chip esp32c3 --port PORT erase-flash
python -m esptool --chip esp32c3 --port PORT write-flash 0x0 FoloToy-AI-Passport-v0.2.0-rc.57-full.bin
```

On first boot, the device initializes storage and enters the provisioning page. Follow the on-screen instructions to connect to the device hotspot and complete phone provisioning; use the exact hotspot name shown on the device. First-time initialization may be slower than a normal reboot.

## Pre-Release Manual Checklist

- First-time provisioning, auto-reconnect after reboot, phone contact card upload and display.
- Short/long presses on all three buttons, double-click confirm to enter Xiaozhi, wake from screen-off, and back navigation.
- Live microphone questions, speaker playback, exiting and re-entering Xiaozhi.
- Radio and music play/pause/switch; test Muse and Pocket Voice against actual services.
- Adding/editing/checking off lists, reminder firing, recurring reminders, and persistence across reboot.
- Games, Pomodoro, settings page, and repeated app switching.

## Known Acceptance Boundaries

Power consumption and battery life have no ammeter A/B data, so no savings percentage is claimed. Serial-simulated button presses do not replace physical button feel; first-boot checks do not mean all network services passed. Long-term runtime, multi-day recurring reminders, and different network environments still require real-world testing. See verification.json for full test results; community release will be decided after manual testing passes.

## Verification Completed

Full host regression suite, release-config full build, partition layout, and SRAM budget passed. On real ESP32-C3 hardware, performed full-chip erase and full write; 8 MiB readback matched the image plus erased region byte-for-byte. First boot entered phone provisioning, heap integrity passed, and 50 s of observation showed no crashes or watchdog errors. Provisioning and cloud services are not yet configured and remain for manual acceptance by the maintainer.
