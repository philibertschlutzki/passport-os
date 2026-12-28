# Passport OS Community Installation Guide

This is an installation guide for regular users. Using prebuilt firmware does not require AI tools: just download the firmware, flash it to matching hardware, and complete first-time Wi-Fi setup. Return to the [Project Home](../README.md) to view the app list and DIY development entry points.

## Supported Devices

- FoloToy AI Passport
- ESP32-C3, 8 MB Flash
- Hardware revision matching the release package's `partitions.csv`, screen, audio codec, and button circuitry

Devices that look similar but have a different Flash size, screen, pinout, audio chip, or battery circuit cannot be flashed directly.

## Download Files

Download from the same GitHub Release:

- `FoloToy-AI-Passport-vX.Y.Z-full.bin`: For first-time install or full reset; write to `0x0`.
- `FoloToy-AI-Passport-vX.Y.Z-app.bin`: For routine upgrades on devices with the same Passport OS partition table; write to `0x10000`.
- `SHA256.txt`: To verify downloaded files were not corrupted or replaced.

Do not mix full images, app images, and partition tables from different versions. Full images overwrite device settings; to preserve Wi-Fi, avatar, business card, or game records, use the app image after confirming the partition table matches.

## Flash the Image

Write full images to `0x0`, and app images only to `0x10000`. Windows commands are shown below; for macOS / Linux, backups, and wrong-offset recovery, see the [Safe Flashing Guide](safe-flashing.zh_CN.md).

### Windows

1. Install Python 3.11 or newer.
2. Open PowerShell and install esptool:

```powershell
py -m pip install esptool
```

3. Connect the device via USB and check the COM port in Device Manager (e.g., `COM3`).
4. Optional: Verify the downloaded full image:

```powershell
Get-FileHash .\FoloToy-AI-Passport-vX.Y.Z-full.bin -Algorithm SHA256
```

5. For first-time install or erasing all data, run:

```powershell
py -m esptool --chip esp32c3 --port COM3 --baud 460800 erase-flash
py -m esptool --chip esp32c3 --port COM3 --baud 460800 write-flash `
  --flash-mode dio --flash-size 8MB --flash-freq 80m `
  0x0 .\FoloToy-AI-Passport-vX.Y.Z-full.bin
```

6. For routine upgrades, write only the app region:

```powershell
py -m esptool --chip esp32c3 --port COM3 --baud 460800 write-flash `
  0x10000 .\FoloToy-AI-Passport-vX.Y.Z-app.bin
```

Do not unplug USB during flashing. The device resets automatically after a successful write; if serial output does not appear right away, replug USB and check the device screen.

### macOS / Linux

```bash
python3 -m pip install --user esptool
ls /dev/cu.usbmodem*        # macOS; on Linux use ls /dev/ttyUSB* /dev/ttyACM*
```

For first-time install or erasing data (write full image to `0x0`):

```bash
python3 -m esptool --chip esp32c3 -p /dev/cu.usbmodem101 --baud 460800 erase-flash
python3 -m esptool --chip esp32c3 -p /dev/cu.usbmodem101 --baud 460800 \
  write_flash --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x0 FoloToy-AI-Passport-vX.Y.Z-full.bin
```

For routine upgrades, write only the app region (preserves Wi-Fi and user data):

```bash
python3 -m esptool --chip esp32c3 -p /dev/cu.usbmodem101 --baud 460800 \
  write_flash --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x10000 FoloToy-AI-Passport-vX.Y.Z-app.bin
```

On Linux, if you get a permission error, add your user to the `dialout` group and log back in. WSL cannot see serial ports by default; use `usbipd` to attach the device, or flash directly from Windows.

## First Boot

On first boot, the device enters the mobile setup screen and starts an open (passwordless) hotspot such as `Passport-WiFi-D7A9`:

1. Connect your phone to this hotspot.
2. Open `http://192.168.4.1` in a browser.
3. Save your home Wi-Fi, city, and profile.
4. Upload an avatar or business card as prompted; optional items can be skipped.
5. Return to the home screen after saving; the device will connect using its own Wi-Fi settings.

## Features and External Services

- Home weather and air quality require internet access and city coordinates.
- Radio depends on public internet stream URLs, which may stop working due to region or service changes.
- Xiaozhi requires internet access and corresponding backend server configuration.
- Companion Voice requires running the separate Windows desktop bridge app.
- Muse requires phone pairing; when using a proxy, enter the proxy host's LAN IP and HTTP port (the port depends on the proxy tool).
- Dog Game, Tetris, Voice Jump, Stopwatch, and Pomodoro work offline.

## Building from Source

Source developers need ESP-IDF 5.5.3, Python 3, Git, and Linux, macOS, WSL, or another environment capable of running bash:

```bash
git clone https://github.com/manchunx7-bit/passport-os.git
cd passport-os
bash build.sh release
```

`build.sh` searches for ESP-IDF in `IDF_DIR`, `IDF_PATH`, and common installation paths, and supports macOS EIM installs; if installed elsewhere, pass `IDF_DIR=/actual/path/esp-idf bash build.sh release`.

The full image is written to `build-public/FoloToy-AI-Passport-full.bin` and the app image to `build-public/passport-os.bin`. ESP-IDF components are fetched according to `dependencies.lock` before building; do not commit your local `managed_components/` or generated `sdkconfig` to the repository.

Run verification in an environment with ESP-IDF 5.5.3 activated:

```bash
bash tools/test-host.sh
./tools/validate.sh --static
./tools/validate.sh --firmware
```

## FAQ

**Cannot connect to the hotspot**: Confirm the device has booted to the mobile setup page; replug USB if needed. The hotspot is open and does not require a password.

**Old data still appears after flashing**: Only the app partition was written, or the erase range was incomplete. Use the full image and run `erase-flash` first for a fresh experience.

**Xiaozhi or Muse cannot connect**: First verify home Wi-Fi is working, then check service account, phone pairing status, and proxy host/port.

**Want to maintain your own fork**: Edit the corresponding app in source, run host tests and firmware verification, then build your own app or full image.

## License and Contributing

The main Passport OS codebase is licensed under MIT. Muse's Noise protocol code and adapter layer include Apache-2.0 upstream content; refer to `LICENSE`, `NOTICE.md`, and third-party notices in the component directories for details. Before submitting code, make sure not to include Wi-Fi passwords, API tokens, device logs, personal avatars, or local config exports.

Issues, hardware compatibility feedback, and feature improvements are welcome; please include the firmware version, hardware revision, flashing method, and whether device data was preserved.
