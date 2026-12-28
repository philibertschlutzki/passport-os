# Passport OS 0.2.0-rc.56

Local private candidate, not released or flashed.

## Muse Network Configuration

- Removed the Muse "use phone hotspot when away" setting, NVS routing rules, and automatic switching logic.
- Muse continues to support direct connection and manually entered computer LAN proxy IP and port.
- The network diagnostics page now only shows direct connection or computer proxy; the device hotspot used for initial provisioning is retained.

## Verification Scope

- ESP-IDF 5.5.3 / ESP32-C3 public release build passed.
- Firmware layout, app partition headroom, SRAM budget, and public defaults checks passed.
- Host regression tests for the phone settings page Muse flow passed.
- Not flashed to hardware in this round; no on-device network acceptance testing performed.
