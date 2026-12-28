# Passport OS v0.2.0-rc.71 · QQ Music & Xiaozhi Song Requests

This release adds the QQ Music app alongside NetEase Cloud Music. The device can log in, browse, and play directly without relying on a PC. Xiaozhi can also open QQ Music and play songs by voice. These notes cover all changes since rc.64.

## QQ Music

- Log in to QQ Music on the device by scanning a QR code with WeChat; login credentials are stored locally only.
- Home menu includes Hot Songs, Pop Chart, Liked, My Playlists, New Releases, Featured Playlists, and Made For You. New Releases can be filtered by region; My Playlists splits into "Created" and "Saved".
- Displays scrolling lyrics during playback.
- Continuous auto-play: picks an unplayed track at random from the current list first, then fetches the next page when the page finishes. Tracks the account cannot play are skipped automatically.
- Resuming after a long pause automatically refreshes the playback URL and continues from the previous position.
- NetEase Cloud Music and QQ Music can be enabled or hidden independently in Studio Overview.

## Xiaozhi Voice

- Saying "Open QQ Music" or "Open NetEase Cloud Music" opens that app directly. "Open Music" opens whichever was used most recently, or the other one if it is hidden.
- Song requests without a specified platform go to the most recently used music app.
- QQ Music voice playback supports song title or "song + artist", Hot Chart, Pop Chart, New Releases, Liked, Made For You, and your own playlists by name. You can also request shuffle or a sleep timer (e.g., "stop in half an hour").
- QQ Music song requests made while logged out will automatically run once QR login succeeds.

## Other Improvements

- After obtaining a Wi-Fi IP, the device checks internet reachability. If the check fails or a captive portal is suspected, it keeps the current network and shows a status hint; after a real disconnect, it still reconnects to the original network.
- Faster button response while the screen is awake, with immediate visual feedback on press in the home screen, app drawer, and music pages.
- Pauses level-bar computation while the screen is off during playback; NetEase lyrics fetching uses an independent timeout so it no longer delays playback start.
- Companion Studio: added penguin and rabbit desktop pet characters, moved all five pets to the right side of the screen with mouse interaction; Pocket Voice no longer falsely triggers when another app holds the microphone.

## Known Limitations

- QQ Music VIP tracks require an account with playback rights.
- Voice search fetches only the top 4 matches per request and then continues with the Hot Chart. Saying "song + artist" works best.
- Opening another list from the QQ Music menu stops current playback.
- Single QQ Music tracks pushed from PC Studio do not display lyrics and loop the single track when finished.
- Captive-portal Wi-Fi networks (e.g., hotels, malls) and real-world outage scenarios have not been field-tested yet.

## Installation and Verification

Target hardware is ESP32-C3 with 8 MiB Flash and a 4 MiB app partition. Existing Passport OS devices should use `FoloToy-AI-Passport-v0.2.0-rc.71-app.bin` written at `0x10000` to keep existing settings, logins, and files. The full initialization image ends in `-full.bin` and is for first-time installs or full device recovery. See `docs/safe-flashing.zh_CN.md` in the source archive for steps.

`verification.json` records the verification scope, `manifest.json` records firmware size, app partition headroom, and source snapshot info, and `SHA256.txt` can be used to verify files.
