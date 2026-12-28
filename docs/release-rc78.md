# Passport OS v0.2.0-rc.78 · New Radio Station Picker, More Online Stations & Phone Earphone Playback

Highlights of this release: press Confirm once in Radio to open the station picker with 100 built-in curated stations and many previously broken online streams working again; added "Phone Earphones" to listen to device audio through Bluetooth headphones paired with your phone.

## Radio

- Pressing **Confirm** during playback pauses and opens the station picker with the cursor on "Continue"; press again to resume.
- The picker navigates to Recently Played, Categories, 34 Regions (your province first), Local Stations, and Phone Earphones.
- Includes 100 curated stations across news, music, traffic, arts, finance, and regional categories, plus online discovery sorted by popularity.
- Many legacy Qingting online station URLs had expired; the device now automatically switches to playable URLs.
- Remembers the last played online station and resumes it when reopened. Stations played for at least 5 s are added to Recently Played (up to 8).

## Phone Earphone Playback

- Added "Phone Earphones" to the app drawer (17 apps total). Connect your phone and device to the same Wi-Fi, scan the on-screen QR code to open the web page, and audio plays from your phone so you can listen over Bluetooth headphones.
- Supports Radio, Podcasts, Audiobooks, NetEase Cloud Music, and QQ Music; Xiaozhi and game audio are also routed to the phone.
- When active, the device speaker is muted while reminders still ring.
- While Radio waits for the phone to connect, it shows "Waiting for phone"; hold Up to switch back to the speaker.

## Default Theme

- Changed the default theme to "Quiet Night" for first-time setup and "Reset Defaults". Devices with a saved theme keep their setting and can switch back under Settings → Theme.

## Upgrading

On devices with Passport OS already installed, back up first and write `-app.bin` to `0x10000`, or upgrade via Studio's "Update Center" to preserve settings and contact card. Use `-full.bin` at `0x0` only for first-time installs or intentional reinstalls.

## Verification Scope

Full host regression, Simplified and Traditional Chinese builds, partition, SRAM, and public defaults checks passed. The Radio changes were upgraded on ESP32-C3 with data preserved using the same code (still labeled rc.77), checking station picking, switching, online playback, and reboot resume via serial-simulated keys. Phone Earphones was tested with a PC simulating a phone. Real-phone lock-screen playback, physical button feel, long-duration playback, battery life, and the Traditional Chinese build remain to be verified. Some online stations have slow origins and may buffer.
