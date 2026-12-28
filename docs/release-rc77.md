# Passport OS v0.2.0-rc.77 · Daylight & Quiet Night Themes, Podcast Auto-Advance & Stability Fixes

Highlights of this release: added two new themes, "Daylight" and "Quiet Night"; Podcasts advance to a newer episode after finishing one; fixed several Wi-Fi, Radio, and QQ Music disconnect/reconnect issues. All five existing themes and the default theme remain unchanged.

## New Themes: Daylight & Quiet Night

- Select them under Settings → Theme, or tell Xiaozhi "Switch to Quiet Night theme".
- Home screen uses a card layout: portrait, large clock, date, name & signature, plus weather, humidity, wind, and PM2.5.
- App drawer uses a 3×3 grid showing 9 apps per page.
- Xiaozhi screen features a glowing orb that changes expressions; long replies automatically switch to a reading layout.
- Radio and Podcasts retain the tuning dial, speaker grille, and cassette deck with refined details. Other pages update palette and corner radii.
- Studio does not have buttons for these two themes yet—switch them on the device. Downgrading to older firmware falls back to Classic Green.

## Podcasts, Audiobooks & Radio

- Finished podcast episodes are marked "Played"; "Continue Listening" and re-entering the show advance to a newer episode.
- Popular, Today's Topic, and other categories rotate more fresh content daily to reduce repeats.
- Episodes without an audio URL are marked "No audio", and Audiobooks no longer misreport them as paid.
- Radio backs off reconnects progressively during repeated drops; auto-switching stations no longer overwrites the station you manually selected.

## Wi-Fi & Settings

- Easier Wi-Fi password entry: Space, Connect, Delete, Case, and Numbers/Letters are pinned to the bottom row; holding Up/Down scrolls continuously without clearing typed text.
- If the device associates with a hotspot but gets no IP address, it retries automatically and then moves on to the next saved network.
- Volume changes take effect immediately and save once you stop adjusting.

## Other Fixes

- Low-battery warnings, pairing codes, and mic indicators are no longer covered by the full-screen contact card.
- After low-battery dimming, charging back to 15% automatically restores brightness.
- QQ Music no longer marks an entire page of songs as played when offline; when the next track fails to fetch, press Confirm to retry.
- Xiaozhi reconnects faster when re-entering after sitting idle.
- Cut unnecessary redraws, making the Simplified Chinese app image ~55 KB smaller than rc.76.

## Upgrading

On devices with Passport OS already installed, back up first and write `-app.bin` to `0x10000`, or upgrade via Studio's "Update Center" to preserve settings and contact card. Use `-full.bin` at `0x0` only for first-time installs or intentional reinstalls.

## Verification Scope

Full host regression, Simplified and Traditional Chinese builds, partition, SRAM, and public defaults checks passed. The Simplified Chinese build was upgraded on ESP32-C3 with data preserved, checking the Quiet Night home screen, app drawer, Radio, and Podcasts via serial-simulated keys. The Daylight theme and Traditional Chinese build were not checked on hardware. Physical button feel, long-duration playback, live voice, and battery life remain to be verified.
