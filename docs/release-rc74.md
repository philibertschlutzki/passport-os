# Passport OS v0.2.0-rc.74 · Auto Profile Recovery After Upgrade, Muse Connection Fix & UX Polish

Highlights of this release: after upgrading with a full image (including official web flashers), your name, signature, avatar, contact card, saved Wi-Fi, and Muse pairing are automatically restored without reconfiguring; fixed Muse failing to connect due to low memory; and polished several button, prompt, and page details. These notes cover all changes since rc.73.

## No More Lost Data on Upgrade

- **Automatic recovery after full-image upgrades.** Name, signature, city, avatar, contact card album, saved Wi-Fi, and Muse pairing are backed up to a second copy on the device. Full images (`*-full.bin`, used by the official web flasher) clear the settings partition, and on the next boot the device automatically restores that copy; avatar and contact card photos remain on the device and appear immediately.
- **Takes effect starting with this version.** You must configure data at least once on rc.74 or newer (existing data after upgrade is auto-backed up ~20 s after boot) for subsequent upgrades to recover automatically. Upgrading from rc.73 or earlier with a full image still requires setting up once this time.
- Restores only on the first boot after settings are wiped, and only fills in empty fields; anything reconfigured after flashing is never overwritten, and Wi-Fi networks or Muse pairings you manually delete are never "restored".
- Choosing "Erase entire Flash" before flashing wipes the backup too and cannot be recovered. Data-preserving upgrades (`*-app.bin` at `0x10000`, or Studio's "Firmware Upgrade" page) always preserve all settings.

## Muse

- **Fixed Muse repeatedly reconnecting and reporting out of memory.** rc.71 enlarged the network receive buffer for QQ Music, leaving no room for Muse's reserved receive area. It is now allocated once after connection succeeds; when entering Muse with fragmented memory, the system cleans up memory first.
- Holding Up right after entering Muse now shows "Still connecting, please wait" instead of a red error. When a single reply fails while the connection is still alive, it shows "Didn't succeed · Hold Up to retry", and pressing confirm will not disconnect and reconnect.
- Pressing Down to "Stop waiting" now shows "Stopped; check your phone for the reply".

## Xiaozhi

- Keeps the screen awake while listening and thinking, and resets the timeout on each subtitle sentence during replies so the screen no longer turns off mid-conversation.
- Pressing confirm while "Thinking" stops immediately; prompt changed from "Confirm to interrupt" to "Confirm to stop" to match actual behavior.
- Pressing confirm while offline and only connecting much later no longer automatically opens the mic to listen (requests expire after 30 s).

## Music, Radio, Podcasts & Audiobooks

- Fixed the QR code overlapping the hint text below on the QQ Music login screen.
- QQ Music: hold Up in a song list to return to the Now Playing screen; selecting the currently playing song jumps straight back to Now Playing instead of restarting from 0:00; when logged out or expired, shows "Confirm to scan login" and enters QR login directly instead of retrying in vain; marks "Liked / My Playlists / Made For You" with "· Login" when signed out. While playing, both QQ and NetEase list views show "Hold Up for player" at the bottom.
- Radio: resumes by the last listened station name at boot (previously could show a different station); shows "Finding local stations" instead of "Paused" during local lookup and avoids overwriting the saved station by accident.
- Podcasts & Audiobooks: pressing Down on the last item of a page advances to the next page; pressing Up on the first item returns to the previous page; Podcasts shows "Page X / Y".
- Audiobooks: removing an item from the bookshelf with long-press Up now requires a second long-press (since it also deletes listening progress), preventing accidental deletion when confusing it with volume.

## Reminders

- Ring duration extended from 30 s to 60 s; muting with Up changes the prompt to "Muted", and a muted one-time reminder is recorded as "Done" instead of "Missed".
- When the 20-reminder limit is full, the oldest completed reminder is replaced automatically so Xiaozhi can still create new reminders; list order changed to Pending, Missed, Done.
- The ringing popup no longer obscures conflicting bottom action hints.

## System & Settings

- Settings → Wi-Fi: long-press Confirm backs out step by step (keyboard, saved networks → network list → Settings) instead of exiting Settings outright and discarding a password being typed; volume editing and Reset Defaults confirmation also exit edit mode first on long-press Confirm.
- Returning to the app list keeps focus on the app you just used.
- Automatic reboots triggered to defragment memory show only the first frame of the boot logo instead of the full boot animation, opening apps faster.
- When no Wi-Fi is saved, the phone provisioning page keeps the screen awake only for the first 5 minutes so an unattended device doesn't drain the battery.
- Shortened low-battery warning text so it doesn't wrap; skips the boot chime when battery is very low or after a brownout reset to avoid voltage sag reboot loops; low-battery alerts don't pop up again right after reboot.

## AI Passport Studio

- The full-image flash confirmation dialog honestly states whether a full backup will run first; turning off auto-backup shows an explicit warning that data cannot be recovered.
- Disabled the "Cancel" button while firmware is being written (interrupting a write can brick the device); cancellation remains available during backup.

## Known Limitations

- Automatic profile recovery covers name, signature, city, avatar, contact card, Wi-Fi, and Muse pairing only; reminders, lists, music logins, and other settings still need to be reconfigured after a full-image upgrade. Wi-Fi passwords and Muse tokens in the backup are stored in plaintext on the device, just like the settings partition.
- Button, prompt, and page fixes in this release were verified in host tests and builds; live voice, battery life, and current draw have not been field-tested yet.
- Not yet handled: when internet drops while Wi-Fi remains connected, Podcasts and Audiobooks require a button press to resume and may drop to 32K quality; Radio auto-switches stations on internet loss; if Wi-Fi associates but the router never assigns an IP, the device stays on Connecting.

## Installation and Verification

Target hardware is ESP32-C3 with 8 MiB Flash and a 4 MiB app partition. Existing Passport OS devices are recommended to use `FoloToy-AI-Passport-v0.2.0-rc.74-app.bin` written at `0x10000` to keep all settings, logins, and files. The full initialization image ends in `-full.bin` and writes to `0x0` for first-time installs or full recovery; starting with this release, upgrading with it automatically restores name, signature, avatar, contact card, Wi-Fi, and Muse pairing. See `docs/safe-flashing.zh_CN.md` in the source archive, or use Studio's "Firmware Upgrade" page.

`verification.json` records the verification scope, `manifest.json` records firmware size, app partition headroom, and source snapshot info, and `SHA256.txt` can be used to verify files.
