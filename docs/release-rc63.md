# Passport OS v0.2.0-rc.63 · AI Passport Studio Companion, Wireless Mic, Pairing Auth & Stability Hardening

2026-12-07, local firmware package for community release; builds on `v0.2.0-rc.62` by introducing the Windows companion app "AI Passport Studio" and completing pre-release security, streaming stability, and memory hardening.

## What's Changed

### AI Passport Studio Companion (Windows, first release bundled with firmware)

- **Control the device from PC**: Overview shows battery, signal, current app, and Xiaozhi state; switch apps, start/stop a Xiaozhi turn with one click, adjust volume/brightness/theme, toggle 14 optional apps, and mirror the device screen.
- **Wireless microphone**: Use the device as a virtual PC microphone (requires VB-CABLE) with hold-to-talk hotkey on PC; includes DC removal, packet-loss concealment, adaptive jitter buffering, and voice AGC on PC.
- **Lists, reminders, Pomodoro, contact card & avatar**: View and edit on PC with two-way sync to the device.
- **Battery & signal trends**: 6-hour / 24-hour / 7-day charts with low-battery tray alerts.
- **3D desktop pets**: 4 characters across 16 skins — cat (calico / orange / blue-white / ragdoll), Shiba Inu, milk frog, and Xiaozhi; lip-syncs when speaking, types while you type, covers eyes on password fields; earns a treat every 300 keystrokes for feeding via the tray/context menu. Toggle anytime with `Ctrl+Alt+P` or the tray menu; auto-hides and pauses keyboard monitoring during fullscreen games and videos.

### Pairing Authentication

- First-time pairing between PC and device requires confirming a 6-digit pairing code on the device screen (X25519 + HMAC-SHA256). Afterward, all control requests carry a signature and anti-replay counter; unpaired PCs can only discover the device and cannot open the mic, capture screenshots, or change settings. The device remembers up to 3 PCs; "Settings → Reset Defaults" clears all pairings.
- Pocket Voice UDP 33333 now also uses a short-lived key negotiated after pairing for verification.

### Device Features

- App visibility toggles: hide unused apps via Studio or Xiaozhi voice; Settings and provisioning remain available. Hiding "Reminders" only removes the drawer card—due reminders still ring normally.
- Xiaozhi: one-click single-turn conversation from PC; voice can enable/disable apps; Radio tool accepts station names alone (e.g., "Play China National Radio").
- Pocket Voice up key supports both "hold to talk" and "tap to toggle" modes.
- Pomodoro volume and reminder volume can be configured separately.
- Phone settings reuse saved Wi-Fi; Audiobook/Podcast paging failures show directional-key hints.

### Radio & Media

- Fixed frequent stalling and repeated "Buffering" on CNR HLS and Qingting FM stations: per-decoder heap thresholds for expanding the compressed buffer (`TS` ≥ 64 KiB, `AAC/MP3` ≥ 32 KiB with largest block ≥ 12 KiB) up to 24 KiB when memory allows; HLS live playback fills to 3/4 before starting, and the decoder retries on temporary lack of progress instead of dropping data; enabled lwIP TCP SACK and 12 dynamic Wi-Fi RX buffers.
- Qingting FM stations automatically switch from long-lived MP3 to the official 64 kbps HLS segment URL, resuming with `HTTP 206` Range on segment stalls (1 s) or non-cancel disconnects and shrinking initial connect timeout to 1.5 s for quick retries; only permanent errors such as `404/403/410` immediately fall back to MP3 within the same session, avoiding permanent downgrade on transient timeouts.
- Faster station switching: previously had to wait for the old connection's read timeout (up to 6 s); now the old connection stops within 0.5 s (measured 2–6 ms), connecting to the new station almost immediately after pressing the button.
- Daily rotation for Podcasts & Audiobooks: all non-exact search channels rotate their starting page by Beijing date (cycling pages 1–12, falling back to page 1 before time sync or on empty pages, while keeping long-press-up and re-entry pagination); Podcast "Today's Topic" expands from 4 to 8 keywords (interview/tech/story/business/movie/history/science/reading), and a CNR radio catalog is added.

### Pre-Release Hardening

- Fixed: deeply nested JSON packets on the LAN could overflow the device stack and reboot it. The pairing channel now enforces nesting depth before parsing, and the global JSON nesting limit is lowered from 1000 to 20 levels.
- Fixed: hiding the Reminders app muted all reminders and marked them as missed.
- Fixed: stopping the wireless mic could access a freed buffer if the background thread did not exit in time.
- Avatar fetching is rejected immediately under memory pressure (e.g. during playback) instead of competing for ~29 KB of contiguous memory.
- Wireless mic privacy badge retries when the UI is busy, guaranteeing it appears when the mic is open and disappears when closed.
- Companion app: Muse proxy only allows LAN devices to reach Muse cloud instead of acting as an open relay; forged LAN responses cannot downgrade the PC to plaintext or delete pairing keys; config files are written atomically with automatic backup on corruption; desktop pet keyboard hook no longer slows down system typing.

## Package Files and Flashing

- `FoloToy-AI-Passport-v0.2.0-rc.63-app.bin`: Upgrade an existing Passport OS install with the same partition layout at offset **0x10000**. Back up first, flash only the app image, and do not select full chip erase to preserve Wi-Fi, profile, avatar, and contact card.
- `FoloToy-AI-Passport-v0.2.0-rc.63-full.bin`: Clean install at offset **0x0**. Select ESP32-C3, 8 MB Flash, DIO, 80 MHz. When wiping completely, back up first, then erase flash and write; Wi-Fi, identity, contact card, settings, and other local data will be cleared.
- `Passport-OS-v0.2.0-rc.63-source.zip`: Matching source snapshot (including `companion/`), build-time patch scripts, and third-party licenses.
- `SHA256.txt`, `manifest.json`, `verification.json`: File checksums, image metadata, and verification scope.

## Installing AI Passport Studio

Requires Windows 10/11, Python 3.11+, and Microsoft Edge WebView2 runtime (bundled with Windows 11). Wireless mic additionally requires the VB-CABLE virtual audio driver.

1. Extract the source archive and open a command prompt inside `passport-os`:

   ```bat
   python -m venv companion\.venv
   companion\.venv\Scripts\pip install -r companion\requirements.txt
   ```

2. Double-click `companion\Start_Passport_Studio.bat` to launch; the AI Passport Studio icon appears in the system tray.
3. Connect the device and PC to the same Wi-Fi, click "Pair" in Studio's Overview page, and enter the 6-digit code shown on the device screen.

## Known Limitations

- Pairing code exchange does not use PAKE: an active LAN MITM attacker during the 60-second pairing window could brute-force the pairing code offline. Complete pairing on a trusted network; a future release will improve the protocol.
- The device–PC channel is authenticated but not encrypted; plaintext content (such as reminder text and mic audio) is still visible on the same network.
- Remaining app partition space is ~14.6 KB (14,912 B).
- Battery life and power draw have not been measured with an ammeter; live mic, physical button feel, and speaker audio quality are subject to user testing.

## Verification Scope

- Host regression (`tools/test-host.sh`): PASS.
- Companion unit tests (`companion/tests/test_*.py`): 93/93 PASS.
- Repo static and sensitive-term check (`tools/check_repo.py --firmware-fork`): PASS.
- Release-config build (`build.sh release`, ESP-IDF 5.5.3): app image `4,179,392 / 4,194,304 B` (`14,912 B` remaining), merged image `4,244,928 B`, first SRAM heap region `76,616 B` (threshold ≥ `73,728 B`), release defaults and firmware layout checks PASS.
- On-device data-preserving upgrade verification (only `0x10000` app partition written, readback SHA256 matched build artifact):
  - Radio soak test (same-day radio build prior to the podcast catalog change): Qingting FM HLS played continuously for 5 minutes across screen-off (`24,576 B` FIFO, `refills=0`, 1 `HTTP 206` resume and 2 connect-timeout retries recovered seamlessly); switched to CNR Voice of China with old connection exiting in `2 ms` and played 3 minutes (`refills=0`); switched to a third station with old connection exiting in `6 ms` and played 1 minute (`refills=1`). Zero dropouts/decode errors throughout; minimum heap during playback `19,828 B`, `heap_ok=1`.
  - Final `v0.2.0-rc.63` on-device check: after SNTP sync, opening Top Podcasts landed on page 11 (8 items), re-entering landed on page 12 (8 items); opening Popular Audiobooks landed on page 5 (8 items); returning home showed `free_heap=71,404 B`, `largest=40,960 B`, `minimum=54,136 B`, `heap_ok=1`, `failures=0`.
- Remaining user acceptance items: battery life and ammeter power tests, live voice mic/speaker listening, physical button feel, and long-duration playback stability over weak networks or phone hotspots.

Public firmware is built from the release configuration and contains no device backups, personal network configs, identity, contact card, or private logs.
