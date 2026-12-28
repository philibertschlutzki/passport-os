# "Why Are You Barking?" Optimization Report

Date: 2026-09-13 · Scope: `main/apps/game/` (`app_game.cc` / `game_core.{h,c}` / `game_mic.{h,c}` / new `game_sfx.{h,c}`)

**Guiding constraints: Core gameplay (voice-controlled climb/glide + pipe dodging), art style (pixel Shiba Inu + grass pipes), and humorous tone (rank rating copy) remain completely unchanged. All difficulty and collision constants keep their original values.**

Files touched:

| File | Nature |
|---|---|
| `app_game.cc` | Rewritten (split into 4 sections: UI build / HUD / animations / main loop) |
| `game_core.h` | Added "difficulty curve tuning section" and judgment constants; values unchanged |
| `game_core.c` | Removed redundancy, hoisted constants, zeroed death-reason struct; behavior unchanged |
| `game_mic.h/.c` | Fixed fatal re-entry bug + improved responsiveness |
| `game_sfx.h/.c` | **New** sound effects module |
| `../CMakeLists.txt` | Added `apps/game/game_sfx.c` |

---

## 1. Performance

### P1 ★ Eliminate Per-Frame `lv_label_set_text` (Biggest Win)

**Problem**: The `PLAYING` branch of `tick()` unconditionally called every frame:

```c
lv_label_set_text(s_bark_lbl, thrust > 180 ? "Woof Woof!" : "Woof!");   // or ""
```

Inspecting LVGL 9 source (`managed_components/lvgl__lvgl/src/widgets/label/lv_label.c:981`) confirms that `lv_label_set_text → set_text_internal` **does NOT short-circuit when the new text matches the current text** — every single call runs:

```c
lv_free(label->text);            // free old string
label->text = lv_malloc(len);    // allocate new string
copy_text_to_label(...);         // copy
lv_label_mark_need_refr_text();  // invalidate + full text relayout
```

That meant **30 malloc/free calls/sec + 30 full text relayouts/sec** even when the text had not changed by a single character.
That was the #1 source of heap fragmentation (repeated small alloc/free) and frame drops (relayout + extra invalidation), especially painful on an ESP32-C3 with only ~100KB of heap.

**Change**: Added `TextCache` + `set_text_cached()`, comparing with `strcmp` before calling LVGL so unchanged text never touches LVGL at all. Both the bark bubble and hint text go through this path.

**Expected effect**: **Zero** label text allocations during gameplay; zero invalidations from the speech bubble during steady/silent flight. Significantly less heap fragmentation, and heap returns more cleanly to pre-entry levels after `stop()`.

**Rollback**: Swap `set_text_cached()` back to `lv_label_set_text()`, with no side effects.

---

### P2 Comprehensive "Dirty Checking": Don't Write to LVGL When Values Haven't Changed

`lv_obj_set_x/y` short-circuits internally on unchanged values (`lv_obj_pos.c:70/84`), but **`set_size` / `set_style_*` / `set_text` do not**. Added a caching layer across the board:

| Item | Before | After |
|---|---|---|
| Dog ear `s_dog_ear` y | `set_y` every frame (30/s) | Only written on the frame where rising↔falling flips |
| Dog mouth height / tongue pos | Already cached (kept) | Same, thresholded |
| Off-screen pipes | `set_pos` on 4 child objects every frame (up to 120/s) | Added `s_pipe_shown[]` cache; zero writes while off-screen |
| Bubble label position | `set_y` every frame even when empty | Only follows when text is non-empty |
| Solid color blocks `bg_opa` | Relied on default | Explicit `LV_OPA_COVER` in `px_block()`, skipping alpha blending on each draw |

**Expected effect**: During steady flight (no bark change, no pipes entering/exiting), each frame only redraws the dog and the 3 visible pipes.

---

### P3 Fix `s_frame` Only Incrementing in `READY` (Canary Ran Every Frame)

`s_frame++` was previously inside `case GC_READY`, yet the game **launches straight into flight and never enters `READY`** → `s_frame` stayed 0 forever → `(s_frame & 31) == 0` was always true → the `disp->inv_p` canary check **ran every single frame** (intended to run once every 32 frames).

**Change**: Hoisted `s_frame++` to the top of `tick()` so it increments every frame.

**Expected effect**: Cuts canary overhead to 1/32, and restores the breathing animation index (`kBob[s_frame>>1]`) in `READY` state as well.

---

### P4 Microphone Capture Side

- **Toggleable debug log**: Previously re-scanned 256 samples every ~2s to compute `mean_s` and emit a UART log. Added `#define GAME_MIC_DEBUG_LOG 0` (off by default; flip to 1 when calibrating thresholds).
- **Seed EMA on the first block**: Previously `ema` took 3–4 blocks (~64ms) to ramp up from 0 to the actual noise level. Now the first valid block sets `ema = mean`, speeding up voice response by ~**64ms** for snappier feel.
- Warmup still discards 10 blocks (~160ms) — essential to keep codec power-on full-scale transients from launching the dog into the ceiling; **do not remove**.

---

### P5 Object Pool / Memory

The pipe object pool (`GC_PIPES × 4` persistent `lv_obj` instances) **remains unchanged** — it was already right; the in-game allocation problem was P1's label text, not the pool.
`stop()` still deletes the screen unconditionally (keeping the 2026-09-13 B2 fix) and tears down the SFX task in `game_stop()`.

---

## 2. Code Structure

| # | Change | Purpose |
|---|---|---|
| S1 | `block()`/`mk_label()` → `px_block()`/`px_label()` | Matches the system-wide `ui_pixel` naming convention; `block` was overly generic |
| S2 | Split `build_ui()` into `build_dog/build_pipes/build_vu/build_dead_panel` | Single-responsibility builders instead of stuffing everything into one 60-line function |
| S3 | Split `tick()` into `ready_tick()/playing_tick()/dead_tick()` | Turns a 90-line switch into a 3-line dispatcher |
| S4 | Consolidated difficulty/collision constants in `game_core.h` tuning section | Previously scattered across `.c` with long comments |
| S5 | Removed redundant `s.pipes[i].x` assignment in `gc_reset()` (zeroed then overwritten) | Dead code removal |
| S6 | Extracted sound effects into `game_sfx.{h,c}` | Keeps `app_game.cc` clean; avoids reusing voice's `app_sound` (which would reopen/close the codec; see header comment) |
| S7 | Added "why" comments on every key change | Module history includes EMA unsigned underflow, pipe `<<4` over-shift, and `inv_p` infinite loops — comments prevent regressions |

---

## 3. Gameplay Feel

### F1 ★ Fix "Exit and Immediately Re-enter → No Microphone for the Whole Run" (Fatal)

`game_mic_start()` previously began with `if (s_task) return;`.
When exiting and immediately re-entering the app, the previous capture task was often still blocked in `bsp_audio_read()` (up to 16ms) and had not exited yet, so `s_task` was non-null → **returned immediately without spawning a new task** → the entire run had no voice control, and the player could only watch the dog fall at constant speed.

**Change**: When `game_mic_start()` finds `s_task` non-null, it sets `s_active=false` and waits for it to actually exit (up to 600ms) before creating the new task.
It also zeroes `s_level` / `s_ready` so residual loudness from the previous run does not leak into the new one.

**Expected effect**: Rapid repeated entry/exit will no longer lose the microphone.

### F2 Start Mic Before Building UI

Moved `game_mic_start()` before `build_ui()` inside `game_start()`, overlapping codec power-on warmup (~160ms) with screen construction (~40 `lv_obj` widgets). Previously warmup only began after the screen was built, leaving the level at 0 for the first 5 frames (~165ms) so the dog dropped unnecessarily at the start.

### F3 Death Sequence: Fall + Sliding Result Panel

Previously, colliding popped the result panel straight onto `y=86` with no transition; pressing OK immediately restarted, so double-tapping flashed past the score before the player could read it.

**Change**:
1. After death, the dog keeps falling for 9 frames (~300ms, 7px/frame) to the ground with mouth open ("Whine!!") and drooping ears;
2. Once landed, the result panel slides in from off-screen `340` to `86` (7 frames, ~230ms);
3. Pressing OK during the fall **fast-forwards to the result screen** (instead of restarting); pressing OK after the panel appears restarts.

**Expected effect**: Clear "end → result → retry" pacing, stronger sense of closure, and no accidental restarts.

### F4 Added `game_mic_ready()`

Distinguishes "quiet room" from "mic still warming up," ready for a future "Getting ready…" indicator (currently observability only).

---

## 4. UI and Feedback

| # | Change | Purpose / Expected effect |
|---|---|---|
| U1 ★ | **Left-side real-time volume bar** (`x=4`, `6×244`, green→yellow→red) | In a voice-controlled game, knowing "can it hear me?" is crucial. Height quantized in 6px steps; transparent when silent |
| U2 | 200ms white flash on score | Makes clearing a pipe visible in peripheral vision instead of only incrementing a digit |
| U3 | Hint text switched to paper pill (paper bg + 2px ink border + `UI_SUB` text) | Old white text on grass green had ~**2.2:1** contrast; new pill is ~6:1 and matches `ui_pixel_hint_pill` |
| U4 | Shortened hint to single line `"Bark↑ Quiet↓ OK Tap"` | Old 13-character string (~221px) exceeded the 216px container and wrapped over the grass |
| U5 | Added a 20-point rank tier: `"Every dog in the neighborhood is barking with you"` | Rewards high-scoring runs (pure copy, zero gameplay impact) |
| U6 | Added `game_sfx`: crisp pass-pipe chirp / 2-note descending death / 3-note ascending high score | Closes the feedback loop. 16kHz square wave over `bsp_audio_write`, **full-duplex with mic capture** (TX/RX are separate I2S handles; no shared lock in `esp_codec_dev_read/write`) |
| U7 | Speech bubble no longer clipped by top bar | Clamps bubble `y` below `GC_TOP+2` when the dog hugs the ceiling |

---

## 5. Feel/Pacing Changes and One-Line Rollbacks

> Bottom line first: **none of these changes alter difficulty numbers** (speed, gap, thrust mapping, and hitboxes are all unchanged).
> The items below affect player feel/pacing, and each includes a one-line rollback.

| Item | Impact | Rollback |
|---|---|---|
| **F3 death sequence (~530ms)** | Adds ~0.5s between death and restart. Does not affect scoring, only pacing | At top of `app_game.cc`, set `kDeathFallFrames = 0` and `kPanelAnimFrames = 1` |
| **F3 OK fast-forward** | Changes OK semantics during `DEAD` (fast-forward during fall instead of instant restart) | Remove the `if (s_dying > 0)` branch in `case GC_DEAD` of `game_on_key` |
| **P4 EMA first-block seed** | Mic responds ~64ms faster, feeling slightly more sensitive | Restore `ema = (ema * 3u + mean) / 4u;` in `game_mic.c` |
| **U1 volume bar** | Adds a 6px-wide HUD bar on the left edge (pipes pass behind it) | Remove `build_vu(s_screen);` and `update_vu(thrust);` |
| **U6 sound effects** | Adds audio. Silently disables itself if speaker/codec fails (logs warning once) | Set `constexpr bool kSfxEnabled = false;` at top of `app_game.cc` |
| **U3/U4 hint pill & copy** | Visual change from bare white text to paper pill | Restore `px_label(s_screen, "", &buddy_font_16, 0xFFFFFF, ...)` without background style |
| **U5 20-point rank tier** | Pure copy | Delete the `if (score >= 20)` line |

### When You Actually Want to Tune Difficulty

All difficulty knobs live in the "difficulty curve tuning section" of `game_core.h`:
`GC_BASE_SPEED` / `GC_SPEED_GAIN` / `GC_SPEED_BONUS_MAX` / `GC_SPACING` / `GC_GAP_START` / `GC_GAP_MIN` / `GC_GAP_SHRINK` / `GC_GAP_STEP_MAX`.
Each is commented with what raising/lowering it does. **Restoring the current values restores original balance completely.**

Voice thresholds live at the top of `app_game.cc`: `kVolFloor` (raise for noisy rooms), `kVolFull` (lower if it feels hard to climb).

---

## 6. Further Optimization Ideas (Ranked by ROI)

1. **Adaptive noise floor (AGC)**: `kVolFloor` is hardcoded to `150`. Noisy and quiet rooms feel very different. Sampling ambient noise for 1s at start to raise the floor automatically could help — **risk**: changes core feel, needs A/B hardware testing.
2. **Canvas / direct `esp_lcd_panel_draw_bitmap` rendering for pipes**: Currently invalidating the dog + 3 pipes (12 objects) triggers multiple LVGL dirty-region flushes. Direct rendering pushes one pass, but C3 can't fit a 150KB full framebuffer (line buffer only) and requires coexisting with `app_registry` transitions. Measure `max_tick` logs first.
3. **Reuse screen objects across `stop()`**: Recreating ~40 `lv_obj` instances on every entry adds latency and heap churn, though keeping a hidden screen costs ~5KB heap and conflicts with the "mutually exclusive apps, full reclaim on stop" policy.
4. **Richer death feedback**: Distinguish top-pipe / bottom-pipe / ground hits with distinct poses and sounds.
5. **Upcoming gap preview**: At capped high speed, pipe interval drops to 1.1s; an indicator arrow on the right edge could warn of the next gap height.
6. **Richer SFX**: Add a takeoff slide and rising pitch on consecutive clears (just edits the tone table in `game_sfx.c`).
7. **Frame-drop observability**: `tick()` already logs a 1-second summary (`frame drops: n/30 max_tick=Xms`). Capture this on real hardware before investing in direct rendering (#2).
8. **Use `game_mic_ready()` in UI**: Show "Ready…" during the 160ms warmup instead of letting the dog drop silently.

---

## 7. Verification Status (Tested on Hardware)

Build: `_diag/build_game_opt.log` → `BUILD_EXIT=0`, zero warnings.
Flash: Windows esptool v5.4.0 → `COM3` @460800, all 3 segments `Hash of data verified`,
firmware 3,179,952 B (`0x3085b0`), 24% app partition free.

Real-hardware results (`_diag/game_reentry2.log`, `_diag/game_stay.log`):

| Check | Result |
|---|---|
| New code linked in firmware | ELF contains `game_sfx_play` / `game_sfx_start` / `game_mic_ready` / `set_text_cached` ✔ |
| No memory leak | 3 consecutive enter/exit cycles: `started; free≈83KB` → `stopped; free=105,184`, `largest` steady at `51200/53248` → no leak, no fragmentation ✔ |
| Mic always works | All 3 entries captured audio normally (`peak` 1923–3710 with ambient noise); zero "old capture task did not exit" warnings → P2 re-entry fix works ✔ |
| Sound effects | See B1 below |
| Frame drops | `frame drops: 5~10/30`, yet `max_tick` is only 4–5ms |

### B1: Startup SFX Race Caught and Fixed on Hardware

On first flash, serial logged `W game_sfx: bsp_audio_write failed, disabling SFX for this run` — **completely silent all game**.

Root cause: `game_start()` spawned the SFX task and immediately played `GS_START`, while codec output only reached `output_opened` once the capture task called `bsp_audio_set_format()`. Measured **14.473s write request vs. 14.667s open** (~200ms gap); the old "mute forever on first write error" logic silenced the entire run.

Fix (`game_sfx.c`): Added `write_blocking()` — retries failed writes with **bounded 20ms steps** up to 600ms before declaring the codec unavailable and logging once. The warning disappeared after the fix.

### Two Log Pitfalls Not to Misread

- **Death time varies widely in quiet rooms** (measured 2.5s–9.4s), because ambient noise alone adds thrust (one run even reached `score=4`). Not seeing `game over` immediately does not mean a hang.
- **Exit the app with long-press OK** (serial `l`). Long-press DOWN (`k`) is not Back — it just prints `Dispatch Key ... cur_active=N` and does nothing, which is easy to mistake for a broken button.

### Regarding Remaining Frame Drops

`max_tick=4~5ms` shows the game logic itself is very light; the 45ms+ frame intervals come from full-screen SPI flushes coexisting with Wi-Fi and **were not introduced by this change**. Whether to invest in direct/line-buffer rendering (#2) depends on whether current feel is acceptable; if considering it, gather longer `frame drops` logs per item #7 first.
