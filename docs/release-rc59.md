# Passport OS 0.2.0-rc.59 · Faster Media Launch

2026-11-11, local community candidate, unreleased.

## Changes

- Faster Xiaozhi exit: sends a WebSocket PING before disconnecting so the server's PONG wakes the receive task immediately instead of waiting a full 1 s poll. When jumping from Xiaozhi to City Radio or NetEase Cloud Music, wait time for the previous app to exit dropped from ~0.98 s to ~0.1 s.
- Keeps the last expression frame visible while Xiaozhi exits instead of briefly flashing "Offline".
- Skips due weather/air-quality HTTPS requests during the first 4 s after entering the home screen (except manual refresh or city change). Passing through home no longer adds ~0.9 s to the next switch because of an uninterruptible TLS handshake; initial fetch after first boot remains 15 s.
- Lowered NetEase Cloud Music account-check and playlist-loading task priority below the UI task at launch so the first screen no longer stalls mid-draw waiting for TLS handshake. Time to finish the first screen dropped from ~1.1 s to ~0.3 s after switching; the account check itself is ~0.15 s slower.
- Changed post-switch first-frame timing logs to start only after the target screen is loaded, preventing leftover frames from the previous app from being miscounted.

## Measured Results (Serial-Simulated Keys, Same Device)

| Scenario | rc.58 | rc.59 |
| --- | --- | --- |
| Xiaozhi (listening) → City Radio, key press to first frame complete | ~1.4 s | ~0.5 s |
| Xiaozhi (listening) → NetEase Cloud Music, key press to first frame complete | ~2 s | ~0.4 s |
| Home (weather due) → City Radio | ~1.3 s | ~0.5–0.7 s |

Radio still takes ~1–1.5 s to start producing audio, mainly due to stream connection time, which was not changed here. Temporarily locking CPU to 160 MHz during switches was also tested, showed no first-frame improvement, and was reverted before this release.

## Installation and Testing

The full image `*-full.bin` is for clean installs at offset 0x0; the app image `*-app.bin` is for data-preserving upgrades on the same partition layout at offset 0x10000. Running erase-flash during a clean install wipes all data—back up first. Do not use the clean install flow on a device where you want to keep data.

Full host regression, release-config build, partition, and SRAM checks passed. Home weather scheduler tests gained assertions for skipping fetches when passing through home, fetching after dwelling, and fetching immediately on manual refresh.

Only the app partition was updated on the device, and an 8 MiB readback confirmed all non-app bytes remained intact; rc.59 boot and heap checks passed across multiple switches with no anomalies. The timings above use serial-simulated keys and do not replace physical button and live voice acceptance; existing manual boundaries (ammeter power, live microphone, long-term reminders, etc.) remain unchanged.
