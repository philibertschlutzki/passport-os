# Safe Flashing Guide

This guide explains how to choose an image, back up data, and flash a FoloToy AI Passport (ESP32-C3, 8 MB Flash). It applies to Windows, macOS, Linux, and WSL. You do not need to install ESP-IDF if you only want to use prebuilt firmware.

> **One-sentence rule: Write full images to `0x0`, and app images only to `0x10000`.**
> Writing an app image to `0x0` overwrites the second-stage bootloader and partition table, causing the device to boot-loop.

## Supported Hardware

- FoloToy AI Passport
- ESP32-C3, 8 MB Flash
- Screen, audio codec, and button circuitry matching the release package's `partitions.csv`

Devices that look similar but have a different Flash size, screen, pinout, or audio chip cannot be flashed directly.

## Distinguish the Two Image Types First

Each release provides two images. Confirm which one you need before flashing:

| Your situation | Image to choose | Write address | Data impact |
| --- | --- | --- | --- |
| First-time install, full reset, or partition layout change | `FoloToy-AI-Passport-vX.Y.Z-full.bin` | `0x0` | Overwrites all data within the image range; Wi-Fi must be reconfigured after flashing |
| Passport OS already installed, just upgrading firmware | `passport-os.bin` (`*-app.bin` in release package) | `0x10000` | Preserves Wi-Fi, avatar, business card, reminders, checklists, and settings |

Partition layout (`partitions.csv`):

| Region | Offset | Size | Contents |
| --- | --- | --- | --- |
| bootloader | `0x0` | — | Second-stage bootloader |
| partition table | `0x8000` | `0x1000` | Partition definitions |
| NVS | `0x9000` | `0x6000` | Wi-Fi, settings, app data |
| phy_init | `0xF000` | `0x1000` | RF calibration |
| factory app | `0x10000` | `0x400000` | Application firmware |
| cardid | `0x410000` | — | Device identity |
| storage | `0x420000` | — | Files such as avatars and business cards |

Before upgrading, confirm that the device's current partition layout matches this table. Older versions or devices with a custom-modified partition table should be reinstalled with a full image.

## Preparation

1. Install Python 3.11 or newer.
2. Install esptool:

```bash
python3 -m pip install --user esptool
```

On Windows, use `py -m pip install esptool`, and replace `python3` with `py` in subsequent commands.

3. Connect the device with a USB data cable and identify the serial port:

| OS | Common port names | How to check |
| --- | --- | --- |
| Windows | `COM3`, `COM5` | Device Manager → Ports |
| macOS | `/dev/cu.usbmodem101` | `ls /dev/cu.usbmodem*` |
| Linux | `/dev/ttyUSB0`, `/dev/ttyACM0` | `ls /dev/ttyUSB* /dev/ttyACM*` |

On Linux, if you get a permission error, add the current user to the `dialout` group and log back in:

```bash
sudo usermod -aG dialout "$USER"
```

4. Verify the downloaded image checksum (optional):

```bash
# macOS / Linux
shasum -a 256 FoloToy-AI-Passport-vX.Y.Z-full.bin
# Windows PowerShell
Get-FileHash .\FoloToy-AI-Passport-vX.Y.Z-full.bin -Algorithm SHA256
```

## Routine Upgrade: Write App Partition Only (Preserve Data)

This is the recommended method for routine updates. The examples below use the full build output `build-public/passport-os.bin`.

### Using ESP-IDF (Recommended)

Run from a terminal with ESP-IDF activated. `app-flash` reads the correct offset from `flash_args`:

```bash
idf.py -B build-public -p /dev/cu.usbmodem101 app-flash
```

Windows example: `idf.py -B build-public -p COM3 app-flash`.

### Using esptool Directly

```bash
# macOS / Linux
python3 -m esptool --chip esp32c3 -p /dev/cu.usbmodem101 --baud 460800 \
  write_flash --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x10000 build-public/passport-os.bin

# Windows PowerShell
py -m esptool --chip esp32c3 --port COM3 --baud 460800 write-flash `
  --flash-mode dio --flash-size 8MB --flash-freq 80m `
  0x10000 .\passport-os.bin
```

> App images must only be written to `0x10000`. If written to `0x0`, the ROM treats the app as the second-stage bootloader, repeatedly printing
> `rst:0x7 (TG0WDT_SYS_RST)` and `Invalid image block, can't boot` on serial while the screen flashes and reboots;
> writing several megabytes starting at `0x0` also overwrites the partition table and NVS.

## First-Time Install or Full Reset: Full Image

The full image already contains the bootloader, partition table, and app, and is written to `0x0`. It overwrites configuration within its range and boots into first-time Wi-Fi setup. If you need a completely clean slate, erase the entire Flash first:

```powershell
# Windows PowerShell
py -m esptool --chip esp32c3 --port COM3 --baud 460800 erase-flash
py -m esptool --chip esp32c3 --port COM3 --baud 460800 write-flash `
  --flash-mode dio --flash-size 8MB --flash-freq 80m `
  0x0 .\FoloToy-AI-Passport-vX.Y.Z-full.bin
```

```bash
# macOS / Linux
python3 -m esptool --chip esp32c3 -p /dev/cu.usbmodem101 --baud 460800 erase-flash
python3 -m esptool --chip esp32c3 -p /dev/cu.usbmodem101 --baud 460800 \
  write_flash --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x0 FoloToy-AI-Passport-vX.Y.Z-full.bin
```

You can also write the full image without erasing the entire Flash, but old settings in NVS will remain; `erase-flash` is still required for a clean first-time experience.

**Do not run `erase-flash` or write a full image to an existing device without a backup and explicit authorization.**

## Post-Flash Verification

1. Do not unplug USB while flashing. The device resets automatically after a successful write.
2. Inspect the serial log (exit with `Ctrl+]`):

```bash
idf.py -B build-public -p /dev/cu.usbmodem101 monitor
```

A healthy boot log should include:

- `boot: Loaded app from partition at offset 0x10000`
- `App version: ...`
- `Passport OS Boot Complete`

3. Send `v` over serial; the log should report `heap_ok=1`.
4. After a routine upgrade, confirm Wi-Fi is still connected and your avatar and business card are intact; after a full image flash, confirm the device enters the `Passport-WiFi-xxxx` hotspot provisioning page.

## Recovering from a Wrong Offset

If an app image was accidentally written to `0x0`, recover using the full layout. NVS settings will be lost and the device will return to first-time Wi-Fi setup; `cardid` and `storage` remain intact if they were not overwritten.

```bash
python3 -m esptool --chip esp32c3 -p /dev/cu.usbmodem101 \
  --before default_reset --after no_reset erase_region 0x9000 0x7000
python3 -m esptool --chip esp32c3 -p /dev/cu.usbmodem101 \
  --before no_reset --after hard_reset \
  write_flash --flash_mode dio --flash_freq 80m --flash_size 8MB \
  0x0 build-public/bootloader/bootloader.bin \
  0x8000 build-public/partition_table/partition-table.bin \
  0x10000 build-public/passport-os.bin
```

`0x9000/0x7000` covers both NVS and phy_init, which must be erased after being corrupted by app data so the firmware can reinitialize them. You can also flash the corresponding version's full image directly.

## FAQ

**Still showing the old UI after flashing**: Confirm you wrote the newly built `passport-os.bin` to `0x10000`; app images do not update the bootloader or partition table.

**Boot-looping after writing an app image to `0x0`**: Follow the previous section to restore the full layout; do not keep rewriting the app image.

**Serial port never appears**: Try a different USB cable that supports data transfer; on Windows install CP210x/CH34x drivers; on Linux check `dialout` permissions; on WSL use `usbipd` to attach the USB device to the distro, or run esptool directly on Windows.

**Wi-Fi and user data disappeared**: Full images or `erase-flash` wipe configuration. For routine upgrades, use only the app image and back up first.

**Disconnected midway through flashing**: Reconnect the device and repeat the same command; a failed write usually does not damage the device, and you can recover with the full image if needed.
