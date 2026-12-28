[English](firmware-review-2026-09-15.md) · English (zh_CN file)

# Passport OS Firmware Review and Optimization Log

Date: 2026-09-15. Review baseline: `manchunx7-bit/passport-os`, `main`, commit `e5dd58223d62c2be5de6ffcb370b0fcb7b04b11d`.

## Current Conclusion

A round of source code review, cross-page visual unification, and functional fixes has been completed, passing a full ESP-IDF 5.5.3 build, image merge, and partition protection verification. Changes were committed to `feature/retro-firmware-20260915`; see [draft PR #1](https://github.com/manchunx7-bit/passport-os/pull/1). **Build passed; real-hardware acceptance is not yet complete.** Not merged into `main`.

The project has clear app layering, a shared BSP, independent game logic, and existing firmware partition checks. The main weaknesses were diverging visual implementations, several "fixed" comments that did not match actual behavior, and broken engineering check entry points. Before adding more page decoration, existing functionality and verification workflows should be made reliable.

Scope includes boot flow, app registration and switching, home profile and weather, radio and Wi-Fi provisioning, both voice features, both games, shared UI, and build/verification scripts. Findings are based on source code and original CI logs; nothing was run on hardware, so this does not prove audio, wireless networking, display DMA, or all concurrent paths are safe.

## Visual Changes Implemented

Anchored on the home screen's green-phosphor terminal aesthetic: near-black green background, layered dark-green panels, phosphor body text, brighter secondary text, amber selection indicators, and sharp-cornered thin borders. No new font files or full-screen bitmap buffers were added. Game characters and blocks continue to use distinguishable colors.

| Page | Previous issue | Changes in this round |
| --- | --- | --- |
| Boot | Cursor moved over the full title without actually revealing characters one by one; width was hardcoded | Compute mask and cursor position from the real title layout, revealing text progressively |
| Home | Separate color source from other apps; secondary green text was too dim | Connected to the shared palette, brightened secondary text, kept portrait, clock, and bottom artwork |
| App drawer | Maintained its own colors; icon interiors still used light paper color; duplicated shadow text at the bottom | Uses the same palette, dark-background icons, and a single hint label |
| System settings | Blue sky and grass clashed with the phosphor desktop; selected row relied on a bright yellow solid block | Dark-green row cards, amber border, unified hint; app name displayed as "Settings" |
| AI Voice state pages | Paper-card background clashed with the rest of the OS; title covered by global top bar; time crowded battery text | Dark panel and status badge; title moved below top bar; clock moved to a separate position; foreground and background colors separated |
| Xiaozhi | Light message panel and rounded status bar inconsistent with other pages | Sharp-cornered terminal message area, unified hints, removed standalone shadow object |
| Radio and all settings/provisioning subpages | Blue-black background differed from home; low contrast on selected text | Shared green background and panels, keeping amber tuning scale; unified selection box; switched Chinese SSIDs to a more complete existing font |
| Both games | Blue sky and grass differed from other apps | Unified background, title, result panel, and hints; kept game object colors |
| Mobile config page and provisioning success page | Modern rounded corners and gradients clashed with the device | Terminal palette, sharp corners, monospace font, visible keyboard focus, and reduced-motion support |

The shared background removed clouds, stars, flowers/grass, fireflies, and continuous animations; it no longer keeps an object pointer to the "last background page." The day/night API is preserved, but no longer automatically switches to blue sky or night scene. **Standby current and actual memory savings have not yet been measured.**

## Functional Bugs Fixed

| Priority | Issue and impact | Fix |
| --- | --- | --- |
| High | Profile-saving web POST omitted the token, causing normal saves to be rejected | Added missing request parameter; regression-tested with the real webpage script |
| High | Avatar POST missed token validation; auth failure actually returned 400 | Added validation and returned 401 properly; parsed query parameters by key and checked full numeric format |
| High | Wake gesture only swallowed `PRESS`, allowing subsequent `CLICK`/`LONG` to trigger app actions | Swallow the entire wake gesture until the next new `PRESS` before resuming input |
| High | Page `stop`/`start` and `on_key` could concurrently access app resources; target was not rechecked after acquiring lock | Shared a recursive lifecycle lock between app switching and key dispatch; recheck target after acquiring lock; made active ID atomic |
| Medium | Marked screen as "off" even when LVGL lock was not acquired; sleep wait could ignore new activity | Only update state after sleep succeeds; recheck last activity time while holding lock; acquire lock for wake display operations too |
| Medium | Xiaozhi long text truncated before appending, so a single oversized message could still grow; byte truncation broke Chinese characters | Cap retained content at 1200 bytes, truncate tail on UTF-8 character boundaries, and enforce on both direct set and append paths |
| Medium | Profile fields silently truncated, potentially splitting Chinese characters; struct string checks could read out of bounds | Reject saving oversized fields; use bounded length checks on fixed arrays |
| Medium | Editing the city left the previous city's latitude/longitude behind | Clear coordinates when the city is edited, requiring re-location |
| Medium | High-priority Wi-Fi task could exit before creator published its handle; task creation failure left UI stuck on connecting page | Start task via notification after publishing handle; restore retryable page on creation failure; make state variables atomic |
| Medium | Provisioning success delay timer could switch away to the drawer after the user had already left the page | Recheck whether the page is still active before switching; this does not completely solve all provisioning re-entry races |
| Low | Tetris next-piece preview was always yellow | Expose next-piece color index so preview renders the matching color |
| Engineering | Existing CI exited because scripts lacked execute permission, never compiling | Restored execute bits on build, validation, and actionlint install scripts |
| Engineering | Static validation referenced nonexistent tests and stale file paths | Added regression tests, fixed paths, and added a standalone host test entry point |
| Engineering | C/C++ linkage conflict when radio and shared font headers redeclared the same fonts | Reused shared font declarations in radio, eliminating the conflict in the full build |
| Engineering | Offline image merge failed after receiving `--flash_size detect` | Used an explicit 8MB Flash config; chip and partition layout unchanged |
| Engineering | Firmware verifier still referenced the old project binary name and old partition addresses | Aligned with actual `passport-os.bin` and `partitions.csv`, added layout consistency regression tests, preserved cardid and trailing recovery protection |

The token is still sent to visitors by the device's home page; this round fixed API consistency and **did not upgrade it into account authentication or a private pairing scheme**.

## Verification Results and Boundaries

| Item | Result |
| --- | --- |
| `bash tools/test-host.sh` | Passed: pixel animation math boundaries, wake event sequences, Chinese/emoji/oversized text boundaries, 200-seed Tetris collision and preview tests, real profile webpage save event, synthetic merged-firmware protected region checks |
| Embedded JavaScript syntax in three webpages | Passed `node --check` |
| Shell script syntax | Passed `bash -n` |
| Patch whitespace check | Passed `git diff --check` |
| Baseline file consistency | Local baseline content hashes match the remote tree; patch is based on the original commit |
| Existing repo check | Failed: original repo lacked `AGENTS`/`CLAUDE` docs, `CHANGELOG`, `dependencies.lock`, several doc links, and language-paired files; checks were not deleted and project rules were not fabricated |
| Full ESP-IDF 5.5.3 build | Passed: [Run 34978238572](https://github.com/manchunx7-bit/passport-os/actions/runs/34978238572), commit `fd73397fc8693b814390ae6095aa87e42cdf22f1`; app 3,083,696 / 4,194,304 bytes, ~26% partition free |
| Actual merged image and partition verification | Passed: bootloader, partition table, and app compared segment by segment; cardid/recovery protection verified; full image 3,149,232 bytes |
| CI firmware artifact | Uploaded `firmware-34978238572`, containing `FoloToy-AI-Passport-full.bin`; downloadable from the run page above, retained until 2026-09-22 |
| Actual LVGL rendered screenshots / physical display | Not verified; no mockups were presented as real firmware screenshots |
| On-device audio, networking, power consumption, stability | Not verified |

The direct failure in the original "Build firmware" log was `./tools/validate.sh: Permission denied`, job ID `104394330260`. Therefore, the previous build result cannot be interpreted as "the original firmware already compiled successfully."

## Remaining Issues

1. **Avatar storage recovery strategy**: `home_profile.c` automatically tries to format SPIFFS after a mount failure, unable to distinguish a blank new partition from corrupted existing data; before replacing an avatar it deletes the old file first, so a rename failure can lose the old avatar. Add an explicit storage recovery entry point and a replacement strategy that preserves the old avatar, with power-loss fault testing.
2. **Full provisioning lifecycle**: This round fixed handle publication order, but has not yet added full session generations for scan, connect, exit, and re-entry. Re-entry after an old worker times out still needs dedicated refactoring and stress testing.
3. **Weather data and service errors**: The weather cache is a shared struct and numeric parsing lacks thorough range validation; continue checking cross-task reads/writes, malformed weather data, overly long coordinates, and truncated request paths.
4. **Low memory and failure feedback**: Some LVGL allocation and settings-storage failures still lack complete user feedback. Pure logic tests alone cannot prove every page can be created under low-memory conditions.
5. **Engineering artifact completeness**: First restore missing docs, accurate dependency lockfiles, and license notices from the project's actual sources. Do not invent rule files or licenses just to make checks turn green.

## Real-Hardware Acceptance Order

| Order | Action | Acceptance focus |
| --- | --- | --- |
| 1 | CI full build and merged image verification | ESP32-C3, 8MB Flash; app fits in partition, cardid/recovery not overwritten |
| 2 | Inspect boot, home, drawer, and settings page by page | Within 240×320 bounds, no clipped text, missing glyphs, or bright flashes; consistent reading hierarchy |
| 3 | Wake with each of the three buttons, then test short and long press | Wake itself does not launch apps, change settings, or start recording; subsequent press works normally |
| 4 | Enter and exit all apps in a loop at least 30 times | No black screens, deadlocks, or continuous memory drop; specifically record alternating provisioning and audio apps |
| 5 | Profile save, long Chinese text, interrupted upload, and reboot | No garbled data, oversized fields clearly rejected, persistence succeeds, interrupted uploads recover |
| 6 | Provisioning success / wrong password / no AP / back while connecting | Clear status, never stuck on a fake connecting screen; Chinese SSIDs readable |
| 7 | Xiaozhi long replies, continuous conversation, reconnect after disconnect | Long text preserves character integrity, latest content visible, no abnormal memory growth |
| 8 | Radio playback for at least 10 minutes, station switch, sleep timer | No noticeable audio regression; screen sleep does not adversely affect expected audio behavior |
| 9 | Run both games continuously, exit and re-enter | Acceptable input latency, complete result screen, correct next-piece preview color |

Item 1 above has already passed in CI; the remaining items require physical hardware verification. The build artifact corresponds to commit `fd73397fc8693b814390ae6095aa87e42cdf22f1`, and subsequent doc commits do not change firmware source. The draft PR remains open; merge to `main` only after hardware acceptance is complete.
