# Passport OS v0.2.0-rc.73 · Reliable Xiaozhi Connection, Auto-Reconnect, AI Weekly & Studio Firmware Upgrade

This release fixes "Unable to connect to server" during Xiaozhi conversations, lets Music, Podcasts, and Wi-Fi recover automatically after network blips, fixes AI News while adding AI Weekly, and adds firmware backup and safe upgrade to AI Passport Studio. These notes cover all changes since rc.71 (rc.72 was not released separately).

## Xiaozhi Connection

- **Fixed "Unable to connect to server" after a sentence or two.** The device previously waited only 0.15 s when sending voice data, so brief network stalls caused the device to drop the connection itself. It now waits up to 3 s, avoiding disconnects on short hiccups.
- Prioritizes voice packets while speaking; Xiaozhi tool-list sync traffic only sends during pauses in speech instead of competing with the microphone. Voice send buffer increased from ~2 frames to ~8 frames to prevent dropped words during brief stalls.
- Switches Wi-Fi to full performance before speaking so the first few frames are unaffected by power-save mode.
- After ~1 minute of idle time, the server closes the connection. Instead of repeatedly reconnecting in the background (previously 50+ times per hour, where any failure showed "Unable to connect to server"), the device shows "Standby · Confirm to talk" and reconnects in ~1 s to start listening on confirm or double-click. Mid-conversation disconnects show "Disconnected · Confirm to reconnect".
- Pressing confirm at the exact moment of disconnect is no longer ignored; connection-failure logs now include memory state for diagnostics.

## Xiaozhi AI News

- **AI Daily, AI Trending, and AI News work again.** After the AIHOT API switched to compressed-only responses, the device always reported "Unable to reach AIHOT". It now requests and decompresses responses locally.
- **Added AI Weekly**: ask "What happened in AI this week?" or "Play this week's AI Weekly", and Xiaozhi reads the top headline, summary, and section highlights.
- Daily and Weekly digests now use AIHOT's compact voice-assistant payloads (~40% smaller), leaving enough memory to decompress while Xiaozhi is speaking; previously AI Weekly reported "Out of memory".
- Xiaozhi device tools expanded from 27 to 28.

## Music, Podcasts & Audiobooks

- On brief router drops, NetEase Cloud Music and QQ Music wait for Wi-Fi to return (up to 60 s, interruptible by button press) and automatically resume playback instead of stopping at "Network lost".
- Fetching a playback URL when changing tracks now retries twice automatically so a single network hiccup doesn't halt the whole playlist.
- When manually retrying in QQ Music and advancing to the next song, playback now starts from 0:00 (previously started at the prior song's offset, sometimes failing to play); offline errors no longer skip an entire page of songs at once.
- Long tracks and episodes survive multiple mid-stream network blips (previously limited to 2 reconnects per track); reconnect wait widened from 2.5 s to 6 s.
- Podcasts and Audiobooks show "Reconnecting" while waiting for the network instead of "Paused" (where pressing confirm would actually pause).
- Fixed NetEase Cloud Music and QQ Music falsely reporting "Cannot play" during slow buffering; Radio no longer triggers decode timeout while buffering.
- Pressing Back after a failed QQ Music pagination or "Refresh batch" load returns to the previous page and position.
- QQ Music connects directly from the device everywhere; legacy PC-proxy paths and corresponding Studio code/dependencies were removed.

## Wi-Fi & Home

- If the router reboots while the screen is off in standby, the device reconnects within tens of seconds (previously waited 5 minutes).
- When the Wi-Fi driver rejects a connect request, the device retries later instead of hanging or rebooting.
- Home weather and PM2.5 no longer fail on a single 0.5 s network stall (previously left PM2.5 blank for 30 minutes).

## AI Passport Studio

- Added a "Firmware Upgrade" page: auto-detects serial port, performs an automatic 8 MB full-flash backup before upgrading, writes only to the `0x10000` app partition, and verifies readback. Writing a full image to `0x0` is gated as high-risk, requiring image verification and typing `FULL` to confirm, and blocks writing `app.bin` to `0x0`.
- Added Windows portable packaging (extract and run).
- Fixed intermittent Muse status logging and refresh timing issues.

## Project Homepage

- Rewrote the GitHub README: leading with an "AI One-Click Install" prompt you can hand to an AI assistant to handle backup, download, flashing, and provisioning (see `docs/AI_INSTALL.md`); added live device GIFs for each feature.

## Known Limitations

- AI News comes from AIHOT (aihot.news) and requires internet access; when AIHOT is unavailable or rate-limited, Xiaozhi explains honestly.
- Captive-portal Wi-Fi networks (e.g., hotels, malls), real-world outage recovery, long Xiaozhi conversations over weak networks, battery life, and current draw have not been field-tested yet.
- Not yet handled: when internet drops while Wi-Fi remains connected, Podcasts and Audiobooks require a button press to resume and may drop to 32K quality; Radio auto-switches stations on internet loss; if Wi-Fi associates but the router never assigns an IP, the device stays on Connecting.

## Installation and Verification

Target hardware is ESP32-C3 with 8 MiB Flash and a 4 MiB app partition. Existing Passport OS devices should use `FoloToy-AI-Passport-v0.2.0-rc.73-app.bin` written at `0x10000` to keep existing settings, logins, and files. The full initialization image ends in `-full.bin` and is for first-time installs or full device recovery. See `docs/safe-flashing.zh_CN.md` in the source archive, or use Studio's "Firmware Upgrade" page.

`verification.json` records the verification scope, `manifest.json` records firmware size, app partition headroom, and source snapshot info, and `SHA256.txt` can be used to verify files.
