# Passport OS v0.2.0-rc.62 · Podcasts & Audiobooks, Obsidian Studio Theme, True-Color Portraits & UX Upgrades

2026-11-25, local firmware package for community release; builds on `v0.2.0-rc.61` with cross-platform build docs, true-color portraits, and several new features.

## What's Changed

### New Apps (15 Total)

- **Podcasts**: Supports Top Podcasts, Today's Topic, Business News, Stories & Culture, Comedy & Storytelling, and resume playback ("Continue · Last Episode"), with an 18-bar real-time PCM level meter, volume overlay, Xiaozhi voice playback, and sleep timer.
- **Audiobooks**: Provides four channels (Popular Audiobooks, Mystery & Suspense, History & Storytelling, Classics & Sci-Fi) and persistent resume state for a bookshelf of up to 5 books, with 64K/32K automatic fallback, continuous free-chapter playback, and sleep timer.

### 5th Theme: Obsidian Studio

- Alongside the existing 4 themes (Classic Green, Travel Instrument, Pixel White, Neon Black), adds a dark colorful theme **Obsidian Studio** (`UI_THEME_STUDIO`): layered graphite rounded cards paired with signal orange, sky blue, violet, and emerald accents across the home screen, app drawer, settings, media players, and Xiaozhi UI.

### True-Color Home Portraits & Phone Settings Upgrade

- Integrates PR #4 and revamps the provisioning/portrait settings page (`http://192.168.4.1`):
  - **True-Color Original (`PT37`)**: The default "Original" style is upgraded to 16-bit true-color RGB565, skipping smoothing blur and 15-color quantization, with color retention (default 100%) and solid-color background removal.
  - **5 Theme Portraits & Texture Effects**: Theme portrait palettes are derived directly from firmware theme enums; monochrome themes support "Dot Matrix", "Flat", and "Flat + Dot Matrix" textures, with full backward compatibility for legacy `PT35`/`PT36` portrait files.
  - **Phone UX Improvements**: Compact side-by-side crop frame and "Device Preview" layout, with GPU-accelerated pan/zoom and pinch-to-zoom to eliminate lag on phones.

### Xiaozhi AI Voice Control & Playback

- Expanded MCP device control tools to 25: added voice control for editing home name/signature, switching theme/screen-off timeout/key tones, checking battery/city weather/bookshelf, and playing Podcasts/Audiobooks with sleep timers.
- Enlarged the audio playback ring buffer, raised decoder task priority, and temporarily switched Wi-Fi to high-performance mode during active conversations to reduce mid-reply stutter; shows centered operation hints before a conversation starts.

### Performance, Cross-Platform Builds & Other Improvements

- Single-object band-rendered Tetris, band-clipped home dot-matrix clock and pixel graphics, immediate display-task wake from `bsp_lvgl_unlock()`, and a larger `input_disp` task stack significantly improve switching and redraw responsiveness.
- Disabled low-battery beep tones (screen warning and dimming remain); Pocket Voice supports PC hold-to-talk hotkey.
- Merged PR #3: added macOS / Linux / Windows cross-platform build instructions, [Safe Flashing Guide (ZH)](safe-flashing.zh_CN.md), and [Safe Flashing Guide (EN)](safe-flashing.en.md).

## Package Files and Flashing

- `FoloToy-AI-Passport-v0.2.0-rc.62-app.bin`: Upgrade an existing Passport OS install with the same partition layout at offset **0x10000**. Back up first, flash only the app image, and do not select full chip erase to preserve Wi-Fi, profile, avatar, and contact card.
- `FoloToy-AI-Passport-v0.2.0-rc.62-full.bin`: Clean install at offset **0x0**. Select ESP32-C3, 8 MB Flash, DIO, 80 MHz. When wiping completely, back up first, then erase flash and write; Wi-Fi, identity, contact card, settings, and other local data will be cleared.
- `Passport-OS-v0.2.0-rc.62-source.zip`: Matching source snapshot, including build-time patch scripts and third-party licenses.
- `SHA256.txt`, `manifest.json`, `verification.json`: File checksums, image metadata, and verification scope.

After upgrading to this version, if you previously saved a legacy 15-color avatar, re-select and save the image once in "Settings → Phone Settings" to switch "Original" mode to a true-color `PT37` avatar.

## Verification Scope

- Full host regression tests (including JS phone page and pixel pipeline, `PT35`/`PT36`/`PT37` storage and lifecycle, 25 MCP device tools, 5-theme glyphs and icons, audio lifecycle, etc.), repo static checks, release-config build, firmware layout, and SRAM budget checks all passed.
- An `rc.61` evolution build of the same runtime code prior to bumping the version to `0.2.0-rc.62` (commit `a347d33`) completed an 8 MiB full backup on COM3, data-preserving upgrade at `0x10000`, and byte-for-byte readback verification; non-app regions were fully preserved, and boot, provisioning hotspot, and heap checks passed.
- The binary rebuilt with version `0.2.0-rc.62` was not separately re-flashed to hardware; real-phone `PT37` portrait visuals, live Xiaozhi voice replies, speaker listening, and long-term battery/current draw remain for manual hardware acceptance.

Public firmware is built from the release configuration and contains no device backups, personal network configs, identity, contact card, or private logs.
