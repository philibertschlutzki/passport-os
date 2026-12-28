# Passport OS v0.2.0-rc.61 · Reliable Weather Loading & High-Volume Distortion Fix

2026-11-15, local firmware package for community release; not yet uploaded or publicly released.

## What's Changed

### Home Weather No Longer Stuck on "N/A"

`api.open-meteo.com` routes devices to different overseas servers by region, and on some networks in China the assigned server can hang indefinitely, leaving the home screen stuck on "N/A". Improvements in this release:

- Waits up to 15 s per weather server. If unreachable, automatically falls back to Open-Meteo's alternate endpoint (`historical-forecast-api.open-meteo.com`, serving the same live weather data) and remembers the working server to try first next time.
- Temporarily boosts Wi-Fi responsiveness during weather requests and immediately restores power-save mode afterward to shorten connection time.
- Retries twice quickly at 30 s intervals after a weather fetch failure, then every 2 minutes, avoiding prolonged "N/A" right after waking the screen.

Weather refresh rules: with a city set, Wi-Fi connected, and the home screen awake, the first fetch runs after ~15 s; on success, weather refreshes every 15 minutes and air quality (PM2.5) every 30 minutes. Updates pause while the screen is off or away from home, and due updates run upon returning home.

### Radio & Xiaozhi High-Volume Distortion

At max volume, Radio and Xiaozhi audio previously hard-clipped, causing audible distortion. Both now use the same speaker protection as NetEase Cloud Music: filtering out sub-120 Hz bass that the small speaker cannot reproduce cleanly, and limiting peaks at high volume. Audio at 80% volume and below is unchanged.

## Package Files and Flashing

- `FoloToy-AI-Passport-v0.2.0-rc.61-app.bin`: Upgrade an existing Passport OS install with the same partition layout at offset **0x10000**. Back up first, flash only the app image, and do not select full chip erase to preserve config and data.
- `FoloToy-AI-Passport-v0.2.0-rc.61-full.bin`: Clean install at offset **0x0**. Select ESP32-C3, 8 MB Flash, DIO, 80 MHz. When wiping completely, back up first, then erase flash and write; Wi-Fi, identity, contact card, settings, and other local data will be cleared.
- `Passport-OS-v0.2.0-rc.61-source.zip`: Matching source snapshot, including build-time patch scripts and third-party licenses.
- `SHA256.txt`, `manifest.json`, `verification.json`: File checksums, image metadata, and verification scope.

After first install, follow the screen prompt to connect to `Passport-WiFi-XXXX`, open `http://192.168.4.1`, configure Wi-Fi and select a city, then return to the home screen and keep it awake until weather updates.

## Verification Scope

- Full host regression, release-config build, firmware layout, SRAM checks, and repo checks passed. New tests cover hung primary/backup weather servers, both failing, cancellation when leaving home, and speaker filtering/limiting at 16–48 kHz.
- The rc.61 app image in this package was flashed to real hardware: weather and PM2.5 auto-updated after data-preserving upgrade; after full-chip erase and full write, 8 MiB readback matched byte-for-byte, and the user confirmed weather loaded normally after re-provisioning.
- Automatic failover to the backup weather server was verified in host tests only; the primary server did not go down during hardware testing.
- High-volume audio changes have not been manually listened to for sign-off; if distortion remains at max volume, it may come from the speaker or amplifier hardware itself.
- A full 15-minute refresh cycle was not waited out, and not all weak-network or disconnect/recovery cases were tested; no new power, battery life, or long-term reliability claims are made.

Public firmware is built from the release configuration and contains no device backups, personal network configs, identity, contact card, or private logs. Packages are not auto-published; upload is performed by the maintainer.
