# Passport OS v0.2.0-rc.64 · Local Test Baseline Before Music Integration

This candidate preserves the local workspace as of 2026-12-11 as a comparison and rollback baseline for upcoming QQ Music integration experiments. The device music app uses NetEase Cloud Music. The package includes a source snapshot matching this build, including the Windows companion app Studio.

## Contents

- Podcasts and Audiobooks support resume playback, primary/backup source failover, per-episode URL renewal, and resuming pending playback requests once Wi-Fi reconnects.
- Radio handles long buffering periods and stalled HLS live playlists. NetEase Cloud Music keeps the current track and playback position when audio output fails.
- The media player reuses Radio and Muse buffers on demand. During media playback, screenshots are rendered in smaller strips to leave runtime memory for networking and decoding.
- The streaming player registers MP3, AAC, and MPEG-TS. Xiaozhi voice uses a separate Opus path.

## Installation and Verification

Target hardware is ESP32-C3 with 8 MiB Flash and a 4 MiB app partition. Existing Passport OS devices should use `FoloToy-AI-Passport-v0.2.0-rc.64-app.bin` written at `0x10000`. The full initialization image ends in `-full.bin` and is for first-time installs or full device recovery. See `docs/safe-flashing.zh_CN.md` in the source archive for steps.

`verification.json` records the verification scope, `manifest.json` records firmware size, app partition headroom, and source snapshot info, and `SHA256.txt` can be used to verify files.
