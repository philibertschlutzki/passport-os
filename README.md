**Download AI Passport Studio 1.0.0 Desktop Companion** · [Setup & Pairing](#desktop-companion-ai-passport-studio)

**[Windows 10/11 · 64-bit](https://github.com/manchunx7-bit/passport-os/releases/download/studio-v1.0.0/AI-Passport-Studio-win64-portable.zip)**　|　**[Mac · Apple Silicon (Beta)](https://github.com/manchunx7-bit/passport-os/releases/download/studio-v1.0.0/AI-Passport-Studio-macOS-arm64.zip)**　|　**[Mac · Intel (Beta)](https://github.com/manchunx7-bit/passport-os/releases/download/studio-v1.0.0/AI-Passport-Studio-macOS-x86_64.zip)**

Mac users: open the Apple menu → "About This Mac". Choose Apple Silicon if you see "Chip Apple M…", or Intel if you see "Processor Intel". Installing the desktop companion does not require Python or flashing.

> **🤖 One-Click AI Firmware Installation**: Send the prompt below to your AI assistant (Claude Code / Codex / Cursor / Gemini CLI, etc.) and it will guide you through backup, download, flashing, and Wi-Fi setup:
>
> ```text
> Please read https://raw.githubusercontent.com/manchunx7-bit/passport-os/main/docs/AI_INSTALL.md and follow the steps to help me install Passport OS on my FoloToy AI Passport.
> ```

<div align="center">

<img src="companion/ui/assets/logo.png" width="88" alt="Passport OS Logo" />

# Passport OS

**Turn your FoloToy AI Passport into a handy pocket smart terminal and desktop companion**

<p>
  <a href="https://github.com/manchunx7-bit/passport-os/releases/tag/v0.2.0-rc.78"><img src="https://img.shields.io/badge/Version-v0.2.0--rc.78-16a34a?style=flat-square" alt="Version v0.2.0-rc.78" /></a>
  <img src="https://img.shields.io/badge/Hardware-ESP32--C3%20%7C%208%20MB%20Flash-2563eb?style=flat-square" alt="ESP32-C3 8 MB Flash" />
  <img src="https://img.shields.io/badge/Companion-Windows%20%2B%20macOS-0891b2?style=flat-square" alt="Windows and macOS desktop companion" />
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-6b7280?style=flat-square" alt="License MIT" /></a>
</p>

**English** · [English Docs](docs/README.en.md)

[Feature Overview](#feature-overview) · [Feature Details](#feature-details) · [Desktop Companion](#desktop-companion-ai-passport-studio) · [Installation](#installation) · [Building from Source](#building-from-source) · [Support the Project](#support-the-project)

<br />

<img src="docs/assets/readme/tour.gif" width="340" alt="Passport OS on-device UI tour" />

<sub>All screens above are real device captures (240×320), not rendered mockups</sub>

</div>

---

Passport OS is open-source firmware built specifically for **FoloToy AI Passport** (ESP32-C3, 8 MB Flash, no PSRAM). Three physical buttons, a 240×320 display, a microphone, and a speaker packed with:

<div align="center">

| 🏠 Home Base | 📱 17 Apps | 🎨 7 Themes | 🗣️ 28 Xiaozhi Voice Tools | 💻 Windows & macOS Companion |
| :---: | :---: | :---: | :---: | :---: |
| Clock · Weather · Portrait · Cards | Voice · Music · Radio · Tools · Games | Classic Green / Travel Instrument / Pixel White / Neon Black / Obsidian Studio | Control the whole device in one sentence | Wireless Mic · Sync · Screen Mirror |

</div>

> **[v0.2.0-rc.78 Pre-release](https://github.com/manchunx7-bit/passport-os/releases/tag/v0.2.0-rc.78)** · [Simplified Chinese Upgrade Firmware](https://github.com/manchunx7-bit/passport-os/releases/download/v0.2.0-rc.78/FoloToy-AI-Passport-v0.2.0-rc.78-app.bin) · [Traditional Chinese Upgrade Firmware](https://github.com/manchunx7-bit/passport-os/releases/download/v0.2.0-rc.78/FoloToy-AI-Passport-v0.2.0-rc.78-zh-TW-app.bin)
>
> For devices already running Passport OS, upgrade with the app image written to `0x10000`. Open Studio 1.0.0 "Update Center" and connect the device via USB. On rc.76, manually select "简体中文" or "繁體中文" and verify the serial port before upgrading. For first-time installations, see the full image on the pre-release page.

## Feature Overview

| Category | Apps & Capabilities |
| --- | --- |
| **Home & Personalization** | Clock, local weather & PM2.5, true-color portrait, up to 6 pocket contact cards / QR codes; 7 themes (including Daylight & Quiet Night card-style home and 3×3 app grid); offline phone-hotspot provisioning & profile setup; hide unused apps anytime |
| **AI & Voice** | **Xiaozhi AI** (global wake, conversation, and device control) · **AI Voice Input** (wireless PC mic / voice typing) · **Muse** (lightweight streaming chat, auto-syncs PC proxy) |
| **Audio & Media** | **QQ Music** (QR login, hot songs / playlists / new releases, scrolling lyrics, auto-play) · **NetEase Cloud Music** (QR login / playlists / search) · **City Radio** (local provincial/city stations & CNR live streams) · **Podcasts** · **Audiobooks** (bookshelf with resume playback) · **Phone Headphone Playback** (scan QR on phone to listen via Bluetooth headphones) |
| **Productivity** | **Pomodoro Timer** · **Stopwatch** · **Reminders** (recurring alarms) · **Checklists** (two-way sync with PC) · **Settings** |
| **Mini Games** | **Tetris** · **Bark to Fly** (voice-controlled flight) · **Sound Jump** (long sound jumps far, short sound jumps near) |

## Feature Details

### 🏠 Home Screen & App Drawer

<table>
<tr>
<td width="300" align="center"><img src="docs/assets/readme/home-drawer.gif" width="280" alt="Home screen and app drawer" /></td>
<td>

- **Home Base**: Large pixel clock, date and city, real-time weather / humidity / wind / PM2.5, paired with your true-color portrait, nickname, and signature on the left.
- **Pocket Cards**: Short-press **Up** to flip through up to 6 cards or QR codes (WeChat, personal homepage, etc.) for instant scanning in person.
- **App Drawer**: Short-press **OK** to enter, then use Up/Down to browse all 17 apps; hide unused apps in the phone setup page or desktop companion.
- **Phone Provisioning**: On first boot, connect to the `Passport-WiFi-XXXX` hotspot and use your phone browser to configure Wi-Fi, avatar, cards, and profile—no app required. Long-press **Down** anytime to re-enter.

</td>
</tr>
</table>

### 🗣️ Xiaozhi AI: Say It, It Does It

<table>
<tr>
<td width="300" align="center"><img src="docs/assets/readme/xiaozhi.gif" width="280" alt="Xiaozhi AI" /></td>
<td>

**Double-press OK** from any screen (including sleep) to wake Xiaozhi; short-press during a conversation to interrupt/end, or long-press to exit. Built-in **28 device tools** let you control the entire device with natural speech:

| Scenario | Try Saying |
| --- | --- |
| **Listen** | "Play Voice of China and stop in half an hour" / "Play a Jay Chou song" / "Play a tech podcast" / "Open my audiobook shelf" |
| **News & Info** | "What are today's AI highlights?" / "Read today's AI daily brief" / "Any big AI news this week?" (AI Weekly) / "What's my battery level?" |
| **Schedule** | "Remind me to drink water in 10 minutes" / "Remind me of the weekly meeting every Monday at 9 AM" / "Create a shopping list: milk, eggs" |
| **Focus** | "Start a Pomodoro timer" / "How much time is left?" / "Pause the Pomodoro timer" |
| **Settings** | "Switch to Obsidian Studio theme" / "Set volume to 30%" / "Hide Sound Jump" / "Change my signature to Stay Curious" |

</td>
</tr>
</table>

### 🎵 QQ Music · NetEase Cloud Music

<table>
<tr>
<td width="300" align="center"><img src="docs/assets/readme/qq-music.gif" width="280" alt="QQ Music scrolling lyrics" /></td>
<td>

- **QQ Music Direct Playback**: Scan the QR code with your phone to log in and browse hot songs, top charts, favorites, your playlists, new releases, curated playlists, and recommendations.
- **Line-by-Line Scrolling Lyrics**: The player displays song title, artist, credits, and the active lyric line alongside a real-time spectrum bar.
- **Auto-Play Next**: Automatically advances to the next track; expired signed URLs are refreshed seamlessly and playback resumes from the current position.
- **Xiaozhi Song Requests**: Say "Play ... on QQ Music"—if you are not logged in yet, it runs automatically once you scan to sign in.
- **NetEase Cloud Music**: Scan to log in for liked songs, daily recommendations, hot/new/rising/original charts, and song search.

</td>
</tr>
</table>

### 📻 City Radio

<table>
<tr>
<td width="300" align="center"><img src="docs/assets/readme/radio.gif" width="280" alt="City Radio" /></td>
<td>

- **Provincial, City & CNR Stations**: Automatically sorts local stations based on your city, plus national CNR channels such as Voice of China.
- **Radio-Style Interface**: Simulated tuning dial, bold frequency digits, and animated spectrum bars. Up/Down switches stations; OK pauses and opens the station selector (press again to resume).
- **Station Selector**: Recently played, categories (100 curated built-in stations plus more online), 34 regions, local stations, and phone headphone playback.
- **Smooth HLS Streaming**: Buffers while playing so rapid station switching stays responsive; supports sleep timer (tell Xiaozhi "stop in half an hour").

</td>
</tr>
</table>

### 🎧 Podcasts & Audiobooks

<table>
<tr>
<td width="300" align="center"><img src="docs/assets/readme/podcast-book.gif" width="280" alt="Podcasts and audiobooks" /></td>
<td>

- **Podcasts**: Hot podcasts, today's topic, business news, stories & culture, crosstalk/storytelling, updated daily; cassette-style player remembers your last episode.
- **Audiobooks**: Popular audiobooks, mystery/thriller, history & storytelling, classics & sci-fi, with one-press chapter jumping.
- **Pocket Bookshelf**: Save up to 5 books, each with independent **resume playback**; or double-press OK to ask Xiaozhi directly.

</td>
</tr>
</table>

### ⏱️ Productivity Tools

<table>
<tr>
<td width="300" align="center"><img src="docs/assets/readme/productivity.gif" width="280" alt="Pomodoro timer, stopwatch, checklists, and reminders" /></td>
<td>

- **Pomodoro Timer**: 25-minute focus sessions with 5-minute short breaks and 15-minute long breaks, tracks completed rounds, and rings when each phase ends.
- **Stopwatch**: 0.01-second precision with lap recording.
- **Checklists**: Check off shopping lists and to-dos on the go with **two-way sync** to the desktop companion.
- **Reminders**: One-time or daily / weekday / weekly repeats with ringing alerts; or tell Xiaozhi "Remind me in 10 minutes to...".

</td>
</tr>
</table>

### 🎮 Mini Games

<table>
<tr>
<td width="300" align="center"><img src="docs/assets/readme/games.gif" width="280" alt="Mini games" /></td>
<td>

- **Tetris**: Three-button controls for moving left/right, rotating, and hard dropping, with score and line counts.
- **Bark to Fly**: "Bark" into the microphone to make the dog fly upward through gaps between pillars.
- **Sound Jump**: Long sounds jump farther, short sounds jump closer, across 8 increasingly challenging levels.

</td>
</tr>
</table>

### 🎙️ AI Voice Input · ⚙️ Settings

<table>
<tr>
<td width="300" align="center"><img src="docs/assets/readme/voice-input.gif" width="280" alt="AI Voice Input" /></td>
<td width="300" align="center"><img src="docs/assets/readme/settings.gif" width="280" alt="Settings" /></td>
</tr>
<tr>
<td>

**AI Voice Input**: Turns the device into a **low-latency wireless microphone** for your PC. Hold Up to talk and release to send; pair with your PC's input method for voice typing. A privacy indicator lights up whenever the mic is active.

</td>
<td>

**Settings**: Volume, screen brightness, auto-sleep, themes, key sounds, phone setup, and Wi-Fi—all controllable with three physical buttons or via Xiaozhi.

</td>
</tr>
</table>

<details>
<summary><strong>⌨️ Physical Button Quick Reference</strong></summary>

| Where | Action |
| --- | --- |
| **Any Screen** | **Double-press OK**: Wake Xiaozhi (even while asleep); short-press during chat to interrupt/end, long-press to exit |
| **Home Screen** | Short-press OK: Open app drawer · Short-press Up: Flip 6 cards/QR codes · Short-press Down: Home details · Long-press Down: Phone setup |
| **Inside Apps** | Up/Down: Switch and scroll · Short-press OK: Confirm/play · Long-press OK: Go back one level |

</details>

## Desktop Companion: AI Passport Studio

| Download Studio 1.0.0 (ZIP) | How to Launch | Checksum |
| --- | --- | --- |
| [Windows 10/11 · 64-bit](https://github.com/manchunx7-bit/passport-os/releases/download/studio-v1.0.0/AI-Passport-Studio-win64-portable.zip) | Right-click and choose "Extract All", double-click `AI-Passport-Studio.exe`, and keep the `_internal` folder beside it. | [SHA-256](https://github.com/manchunx7-bit/passport-os/releases/download/studio-v1.0.0/AI-Passport-Studio-win64-portable.zip.sha256) |
| [Mac · Apple Silicon (Beta)](https://github.com/manchunx7-bit/passport-os/releases/download/studio-v1.0.0/AI-Passport-Studio-macOS-arm64.zip) | Unzip in Finder, drag AI Passport Studio into Applications, and launch it. | [SHA-256](https://github.com/manchunx7-bit/passport-os/releases/download/studio-v1.0.0/AI-Passport-Studio-macOS-arm64.zip.sha256) |
| [Mac · Intel (Beta)](https://github.com/manchunx7-bit/passport-os/releases/download/studio-v1.0.0/AI-Passport-Studio-macOS-x86_64.zip) | Unzip in Finder, drag AI Passport Studio into Applications, and launch it. | [SHA-256](https://github.com/manchunx7-bit/passport-os/releases/download/studio-v1.0.0/AI-Passport-Studio-macOS-x86_64.zip.sha256) |

**On first launch on macOS**, allow local network access. The beta builds are not yet signed or notarized with an Apple Developer ID. If macOS cannot verify the developer, check the source and checksum first; once verified, open System Settings → Privacy & Security and click "Open Anyway".

**To pair**, connect your PC and Passport OS device to the same Wi-Fi network. In Studio, click "Start Pairing", enter the **6-digit pairing code** shown on the device screen, and click "Confirm Pairing".

The Mac beta does not yet support desktop pets, system tray, global hotkeys, or auto-wake recording. Closing the window exits the companion. Download updates manually from the [Studio Releases page](https://github.com/manchunx7-bit/passport-os/releases/tag/studio-v1.0.0). On-device pairing, voice, and USB flashing on macOS are still awaiting verification.

<div align="center">
<img src="docs/assets/readme/studio.gif" width="760" alt="AI Passport Studio interface" />
</div>

- **Remote Control & Sync**: Battery and signal trends (6 h / 24 h / 7 d), screen mirroring, app visibility toggles, one-click Xiaozhi chat, and two-way sync for checklists, reminders, Pomodoro timers, and profile cards/avatars.
- **Firmware Backup & Safe Upgrade**: Built-in 8 MB serial full-chip backup and `0x10000` safe upgrade (automatically backs up and verifies SHA256 readback before flashing to help prevent bricking).
- **Wireless Microphone**: On Windows, pair with [VB-CABLE](https://vb-audio.com/Cable/) for hotkey and voice typing. On Mac, install [BlackHole 2ch](https://github.com/ExistentialAudio/BlackHole), restart Studio, select BlackHole 2ch as input in your calling app, and click "Enable Device Microphone" in Voice Input.
- **Light & Dark Appearance**: Switch between light and dark UI modes to match your preference.

### 🐾 3D Desktop Pets (Windows Only)

<div align="center">
<img src="docs/assets/readme/desktop-pets.gif" width="760" alt="3D desktop pets: Rongrong, Douchai, Mianmian, Jiguang, Xiaozhi" />
</div>

Transparent always-on-top desktop companions—five characters with 4 skins each: **Rongrong** (calico / orange / blue-white / ragdoll cat), **Douchai** (red / black / cream / sesame shiba), **Mianmian** (lop-eared bunny), **Jiguang** (penguin), and **Xiaozhi**.

- Types along on a mini keyboard as you type; earn enough keystrokes to **feed snacks**.
- **Lip-syncs** when the device speaks; automatically **covers its eyes** during password input; **auto-hides** for fullscreen games or video.
- Signature moves, idle animations, drag-and-place positioning, and click-through mode; press `Ctrl+Alt+P` anytime to show/hide.

## Installation

### Option 1: Let AI Install It for You (Recommended)

Send the prompt from "One-Click AI Firmware Installation" at the top of this page to your AI coding assistant. Following the [AI Install Guide](docs/AI_INSTALL.md), it will verify hardware → back up full flash → download and verify firmware → flash → guide Wi-Fi setup, asking for confirmation before writing.

### Option 2: Flash Prebuilt Firmware Manually

Download from the [Community Firmware Page](https://ai-passport.folotoy.cn/plays/438/?v=5579-4)—no build environment required.

> [!WARNING]
> - **Hardware Match**: Only for **FoloToy AI Passport (ESP32-C3, 8 MB Flash, DIO 80 MHz)**. Do not flash onto other hardware.
> - **Choose the Right Image (always back up full flash first)**: For first-time install or full reset, flash `*-full.bin` to `0x0`. To upgrade while keeping Wi-Fi, cards, and pairing data, flash only `*-app.bin` to `0x10000`. **Never flash `*-app.bin` to `0x0`**, or the device will not boot!

For full commands and recovery steps, see the [**Safe Flashing Guide**](docs/safe-flashing.zh_CN.md). On first boot, connect to `Passport-WiFi-XXXX` and visit `http://192.168.4.1` to configure Wi-Fi.

### Install the Desktop Companion (Optional)

[Download for Windows or Mac and view pairing steps](#desktop-companion-ai-passport-studio)

<details>
<summary>Developer Option · Run the Desktop Companion from Source</summary>

Source code is in [companion/](companion/).

```bat
:: Windows install and launch (requires Python 3.11+; wireless mic also needs VB-CABLE)
git clone https://github.com/manchunx7-bit/passport-os.git
cd passport-os
python -m venv companion\.venv
companion\.venv\Scripts\pip install -r companion\requirements.txt
companion\Start_Passport_Studio.bat
```

</details>

## Building from Source

Requires **Git** and **ESP-IDF 5.5.3**:

```bash
git clone https://github.com/manchunx7-bit/passport-os.git
cd passport-os
bash build.sh release
```

Build outputs are written to `build-public/FoloToy-AI-Passport-full.bin` (`0x0`) and `build-public/passport-os.bin` (`0x10000`). After modifying source files, run `bash tools/validate.sh --static` for static checks and host regression tests.

- **Related Standalone Projects**: [Muse Module (`ai-passport-muse`)](https://github.com/manchunx7-bit/ai-passport-muse) · [AI Voice Input (`folo-ai-passport-voice`)](https://github.com/manchunx7-bit/folo-ai-passport-voice)

## Support the Project

If Passport OS helps you, consider giving it a **Star** ⭐ or buying the author a coffee to support ongoing maintenance and updates:

<div align="center">
<table>
  <tr>
    <td align="center">
      <img src="docs/assets/sponsor-wechat.png" width="220" alt="WeChat Support" /><br />
      <strong>WeChat Support</strong>
    </td>
    <td align="center">
      <img src="docs/assets/sponsor-alipay.jpg" width="220" alt="Alipay Support" /><br />
      <strong>Alipay Support</strong>
    </td>
  </tr>
</table>
</div>

## License & Acknowledgments

- The main project is licensed under the [MIT License](LICENSE); third-party components retain their respective notices ([Muse Notice](main/apps/muse/JOLLYBOT-NOTICE.md) · [Three.js License](companion/ui/assets/vendor/THREE-LICENSE.txt)).
- Thanks to FoloToy for the hardware platform, to Leo for LEO RADIO and AIHOT open news feeds, and to everyone in the community who reported feedback and helped test!
