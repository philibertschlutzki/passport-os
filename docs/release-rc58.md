# Passport OS 0.2.0-rc.58 · Provisioning Page Fixes

2026-11-08, local community candidate, unreleased.

## Changes

- Updated computer voice input instructions to "Open the link on your computer to configure and use.", with a "Copy tutorial link" button that copies https://github.com/manchunx7-bit/passport-os . Removed the Windows installer download entry from the phone page.
- Added clipboard copy support in secure contexts with a fallback for the device's HTTP provisioning page; when automatic copy is unavailable, the link is displayed and selected for long-press copying.
- Exposed the optional Muse computer proxy fields directly: IP fills the remaining width, port is fixed at 88px, and each has its own label.
- Changed the hardware provisioning page hotspot name from Montserrat 14px to the existing 20px font; the actual Passport-WiFi-D7A9 text is 180px wide and fits completely within the 224px area.

## Installation and Testing

The full image `*-full.bin` is for clean installs at offset 0x0; the app image `*-app.bin` is for data-preserving upgrades on the same partition layout at offset 0x10000. Running erase-flash during a clean install wipes all data—back up first. Do not use the clean install flow on a device where you want to keep data.

Full host regression, release-config build, partition, and SRAM checks passed. Phone layout previews at 320px and 390px widths were generated and inspected; HTTP auto-copy success/failure and clipboard permission success/failure fallbacks passed production script tests, though verification on real phones is still needed.

The package includes full/app images, source snapshot, SHA256 manifest, and verification.json. Hardware update results are governed by verification.json. Existing manual acceptance boundaries (ammeter power testing, live microphone, long-term reminders, etc.) remain unchanged and are not claimed as fully accepted.

Only the app partition was updated on the device, and an 8 MiB readback confirmed all non-app bytes remained intact; rc.58 boot and heap checks passed. Captured the device provisioning page showing the 20px hotspot name completely displayed, and left the device on the phone settings page.
