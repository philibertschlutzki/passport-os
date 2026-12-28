# Passport OS · AI-Assisted Install Guide

> This file is written for **AI coding agents** (Claude Code, Codex, Cursor, Gemini CLI, etc.) to read and execute.
> The user only needs to send the following message to their AI:
>
> ```text
> Please read https://raw.githubusercontent.com/manchunx7-bit/passport-os/main/docs/AI_INSTALL.md and follow the steps to help me install Passport OS on my FoloToy AI Passport.
> ```
>
> This file is written for AI coding agents. Reply to the user in the language they use.

---

## 0. Rules for AI (Mandatory)

1. **Hardware is strictly limited to FoloToy AI Passport (ESP32-C3, 8 MB Flash).** Stop immediately and tell the user why if the chip or Flash size does not match.
2. **Always perform a full-chip backup before writing to Flash**, and tell the user the path to the backup file.
3. **Explicit user consent is required** before running any of the following operations: `erase-flash`, writing a full image to `0x0`, or any write that overwrites existing data.
4. **App images (`*-app.bin`) must only be written to `0x10000`, never to `0x0`**; full images (`*-full.bin`) are only written to `0x0`.
5. Do not ask the user to unplug the cable during flashing; if a command fails, read the error message first before deciding what to do—do not retry blindly or try random flags.
6. After each step, report the result to the user in one or two sentences, and provide a complete summary at the end (version, write method, backup location, and next steps for Wi-Fi provisioning).

## 1. Confirm Installation Method with the User

Ask the user first (skip if the user has already specified):

| User situation | Method | Image | Address | Data impact |
| --- | --- | --- | --- | --- |
| First time flashing Passport OS / factory firmware / full reset | **Full install** | `*-full.bin` | `0x0` | Returns to first-time Wi-Fi setup after flashing |
| Already running Passport OS, just upgrading | **Upgrade preserving data** | `*-app.bin` | `0x10000` | Preserves Wi-Fi, business card, avatar, reminders, checklists, and pairing |

If unsure, treat it as a **full install** (after taking a backup), and inform the user in advance that Wi-Fi will need to be reconfigured.

## 2. Prepare Environment

Requires Python 3.11+ and esptool (ESP-IDF is not required).

```bash
# macOS / Linux
python3 -m pip install --user --upgrade esptool
# Windows (PowerShell / CMD)
py -m pip install --upgrade esptool
```

Below, `PY` refers to `python3` on macOS/Linux and `py` (or `python`) on Windows.

## 3. Find the Serial Port and Verify Hardware

Ask the user to connect the device with a **USB data cable**, then list serial ports:

```bash
PY -m serial.tools.list_ports -v
```

Common names: Windows `COM3`/`COM5`; macOS `/dev/cu.usbmodem*`; Linux `/dev/ttyACM0`/`/dev/ttyUSB0` (if permission is denied, run `sudo usermod -aG dialout "$USER"` and log back in).
If multiple serial ports appear, ask the user to unplug and replug the device once to identify the right one. Below, it is referred to as `PORT`.

Verify the chip and Flash size:

```bash
PY -m esptool --chip esp32c3 --port PORT flash-id
```

The output must contain `ESP32-C3` and `Detected flash size: 8MB`, otherwise stop.
(Commands in this document use esptool 5.x syntax. If the environment has 4.x, replace hyphens with underscores for subcommands and options: `flash_id`, `read_flash`, `write_flash`, `erase_flash`, `--flash_mode`, `--flash_freq`, `--flash_size`; or upgrade to 5.x with `pip install --upgrade esptool`.)

## 4. Full-Chip Backup (Required)

```bash
PY -m esptool --chip esp32c3 --port PORT --baud 460800 read-flash 0 0x800000 passport-backup-YYYYMMDD-HHMM.bin
```

Takes about 2–4 minutes. Confirm the file size is **8,388,608 bytes** before continuing, and tell the user where the backup is saved.

## 5. Obtain Firmware

**Preferred: Latest GitHub Release** (includes prereleases, so do not use `/releases/latest`):

```bash
curl -s "https://api.github.com/repos/manchunx7-bit/passport-os/releases?per_page=5"
```

Choose the latest non-draft firmware release. Distinguish by language first, then by image type. Starting with `v0.2.0-rc.76`, filenames containing `-zh-TW-` are Traditional Chinese builds, and versioned firmware without a language suffix are Simplified Chinese builds. Prefer the language specified by the user; when upgrading, keep the known existing language; for a first-time install, default to Simplified Chinese. Do not simply pick the first item in the list by suffix alone.

- Full image: filename ends with `-full.bin`
- App image: filename ends with `-app.bin`
- Checksum file: `SHA256.txt` (if present)

Download the required image using `browser_download_url`. If `SHA256.txt` is present, verify that the hash matches:

```bash
# macOS / Linux
shasum -a 256 <image-file>
# Windows PowerShell
Get-FileHash .\<image-file> -Algorithm SHA256
```

If the Release does not contain the image the user needs (for example, an upgrade preserving data is needed but only a full image is available), tell the user and offer two options:

- Have the user download it manually from the [community firmware page](https://ai-passport.folotoy.cn/plays/438/?v=5579-4) and provide the file path;
- Or build from source (requires Git and **ESP-IDF 5.5.3**):

  ```bash
  git clone https://github.com/manchunx7-bit/passport-os.git
  cd passport-os
  bash build.sh release
  ```

  To build the Traditional Chinese version, replace the last line with `PASSPORT_LOCALE=zh-TW bash build.sh release`. Both languages share the output directory.

  Outputs: `build-public/FoloToy-AI-Passport-full.bin` (write to `0x0`) and `build-public/passport-os.bin` (write to `0x10000`).

## 6. Flash

### A. Upgrade preserving data (app image → `0x10000`)

```bash
PY -m esptool --chip esp32c3 --port PORT --baud 460800 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 8MB \
  0x10000 <xxx-app.bin>
```

### B. Full install (full image → `0x0`, requires user consent)

```bash
PY -m esptool --chip esp32c3 --port PORT --baud 460800 write-flash \
  --flash-mode dio --flash-freq 80m --flash-size 8MB \
  0x0 <xxx-full.bin>
```

When the user explicitly requests a "fresh install / full erase", you may run the following before writing (also requires consent and a completed backup):

```bash
PY -m esptool --chip esp32c3 --port PORT --baud 460800 erase-flash
```

> In Windows PowerShell, replace line-ending `\` with a backtick `` ` ``, or put the command on a single line.

## 7. Verify

After a successful write, the device will reboot automatically. Optionally, read the boot log over serial (115200 baud); you should see
`Loaded app from partition at offset 0x10000` and `Passport OS Boot Complete`; sending the character `v` over serial should log `heap_ok=1`.

```bash
PY -m serial.tools.miniterm PORT 115200
```

**Troubleshooting**: If the log repeatedly shows `rst:0x7 (TG0WDT_SYS_RST)` or `Invalid image block, can't boot`, the image was usually written to the wrong offset. Recover by writing the full image back to `0x0` using Step 6B; if that still fails, restore the backup from Step 4 verbatim with `write-flash 0x0 <backup.bin>`. See the [Safe Flashing Guide](safe-flashing.zh_CN.md) for details.

## 8. Tell the User What to Do Next

- **After a full install**: Connect a phone to the hotspot `Passport-WiFi-XXXX` shown on the device screen, open `http://192.168.4.1` in a browser, and complete Wi-Fi, profile, and business card setup.
- **Buttons**: **Double-click OK** on any screen to wake Xiaozhi; short-press OK on the home screen to enter the app drawer; long-press OK to go back.
- **Optional: Windows desktop companion AI Passport Studio** (wireless microphone, device remote control, 3D desktop pet). Requires Python 3.11+; wireless mic also requires [VB-CABLE](https://vb-audio.com/Cable/):

  ```bat
  git clone https://github.com/manchunx7-bit/passport-os.git
  cd passport-os
  python -m venv companion\.venv
  companion\.venv\Scripts\pip install -r companion\requirements.txt
  companion\Start_Passport_Studio.bat
  ```

  Connect the PC and device to the same Wi-Fi, and enter the 6-digit pairing code shown on the device screen as prompted by Studio.

Finally, report to the user: the installed version, the method used (upgrade / full install), the backup file location, and the next steps above.
