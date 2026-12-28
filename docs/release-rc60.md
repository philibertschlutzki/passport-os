# Passport OS v0.2.0-rc.60 · Weather Auto-Update Fix

2026-11-14, local firmware package for community release; not yet uploaded or publicly released.

## What's Changed

Fixed an issue where home-screen weather could stay stuck on "Updating" or show no weather data on some networks. After the initial async connection wait timed out, the underlying socket was not re-armed for monitoring, so slow connections could not proceed even once established. Each poll now re-arms socket monitoring while preserving the original request deadline and exit cancellation logic.

Weather refresh rules are unchanged: with a city set, Wi-Fi connected, and the home screen awake, the first request runs after ~15 s; weather refreshes every 15 minutes (retrying after 2 minutes on failure), and air quality refreshes every 30 minutes. Updates pause while the screen is off or away from home, and due updates run upon returning home.

## Package Files and Flashing

- `FoloToy-AI-Passport-v0.2.0-rc.60-app.bin`: Upgrade an existing Passport OS install with the same partition layout at offset **0x10000**. Back up first, flash only the app image, and do not select full chip erase to preserve config and data.
- `FoloToy-AI-Passport-v0.2.0-rc.60-full.bin`: Clean install at offset **0x0**. Select ESP32-C3, 8 MB Flash, DIO, 80 MHz. When wiping completely, back up first, then erase flash and write; Wi-Fi, identity, contact card, settings, and other local data will be cleared.
- `Passport-OS-v0.2.0-rc.60-source.zip`: Matching source snapshot, including build-time patch scripts and third-party licenses.
- `SHA256.txt`, `manifest.json`, `verification.json`: File checksums, image metadata, and verification scope.

After first install, follow the screen prompt to connect to `Passport-WiFi-XXXX`, open `http://192.168.4.1`, configure Wi-Fi and select a city, then return to the home screen and keep it awake until weather updates.

## Verification Scope

- The fix passed full host regression, release-config build, firmware layout, and SRAM checks.
- The same weather fix code was previously flashed to hardware as a data-preserving upgrade labeled rc.59: automatic weather and PM2.5 requests succeeded, home screenshot looked normal, and heap integrity checks passed.
- The same fix code underwent full-chip erase, full write, and byte-for-byte 8 MiB readback verification; the user subsequently confirmed weather auto-updated after re-provisioning.
- This package bumps the version string to rc.60 and rebuilds; the rc.60 binary was not separately re-flashed to hardware. See `verification.json` for details.
- A full 15-minute refresh cycle was not waited out, and not all weak-network or disconnect/recovery cases were tested; no new power, battery life, or long-term reliability claims are made.

Public firmware is built from the release configuration and contains no device backups, personal network configs, identity, contact card, or private logs. Packages are not auto-published; upload is performed by the maintainer.
