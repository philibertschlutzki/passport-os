# App Evaluation: AI Voice & AI Device (2026-09-12)

Evaluated modules (Launcher display name → code path):

| Card Name | App ID | Code | Size |
| --- | --- | --- | --- |
| AI Voice | `APP_ID_VOICE` "Portable AI Voice" | `main/apps/voice/` | 28 files ≈ 4.4k lines |
| AI Device | `APP_ID_CODEX` "Codex Companion" | `main/apps/codex/` | 38 files ≈ 38.5k lines (`buddy_font_16.c` accounts for 31k lines, reused by Home) |

---

## 1. AI Voice (`apps/voice`)

### 1.1 What It Actually Is Today

A **pure "dumb terminal + external PC" design** with zero ASR on the device:

```
Hold UP → play 440Hz beep → capture starts only after beep finishes
   → bsp_audio_read fetches 3200B (16kHz/16bit/mono) every 100ms
   → IMA ADPCM 4:1 compresses to 804B → BLE notify (2M PHY, DLE 251, 5 fragments)
   → PC companion runs ASR/LLM/injection
   → Downlink results: transcript / agent.status / agent.approval_request
```

Key evidence:
- `audio_streamer.c:405` encodes ADPCM → `ble_audio_notify_audio`, 804B/100ms = 8KB/s
- `app_voice.cc:80-89` uplinks `{"event":"voice.start","audio":"ima_adpcm"}` / `voice.end` / `status{drop}`
- `app_protocol.c:133-136` downlinks ≤128B text only; **text injection has been retired to PC** (`app_types.h:96`)

### 1.2 Three Hard Weaknesses You Must Know

**① 100% unusable offline, and the companion is not in this repo**
`app_state.c:176` immediately toasts `OFFLINE - PTT blocked` when disconnected. The companion is `companion/relay.py` + `companion/adpcm.py` (see comments in `audio_streamer.c:16` and `adpcm.c:5`), which **are not in this repo**. Even the system clock relies on the PC sending `time.set`.

**② `APP_EV_TICK` has a handler but no producer → all timeouts are dead (functional bug)**
`app_state.c:725` is the only occurrence in the entire repo. Consequences:
- 20s screen-off never fires
- **30s transcription timeout never fires**
- **60s PTT safety cap never fires** — holding the button records forever

This must be fixed regardless of transport choice.

**③ Duplicated audio stack with Xiaozhi**
Both call `bsp_audio_read` at 16kHz/16bit mono and are push-to-talk with no wake word; yet Voice uses ADPCM+BLE+PC ASR while Xiaozhi uses Opus 60ms+WebSocket+cloud STT. Codec lifecycle, rings, state machines, and button semantics are **implemented twice with no shared audio service layer**.

**④ Using BLE stops Wi-Fi upon entering Voice (hurts other apps)**

`app_voice.cc:222` verbatim:
```c
// Voice transport is BLE/USB; release Wi-Fi runtime buffers while active.
suspend_wifi_driver();
```
Same pattern as Codex (`app_codex.cc:135`). Consequence: enter Voice → Wi-Fi stops → weather/time sync/uploads all break; exit → Wi-Fi reconnects (slow, power-hungry, can fail). **Home's weather and clock depend on Wi-Fi**, so returning to Home after Voice forces weather to wait for reconnection.

This is collateral damage from choosing BLE, not a flaw intrinsic to Voice.

**⑤ BLE puts the entire device on a memory cliff (biggest stability threat)**

Original comment in `ble_audio.c:186-189`:
> After `nimble_port_init(controller)` eats **~44.7KB** heap, largest remaining block is only **~7KB**. Dynamic stack allocations compete with the host task (4096B), causing host task creation failures → no advertising, cannot connect.
> **Raising to 5120 shrinks heap by 1KB → `ble_hs_start` allocation failure boot loop.**

`audio_streamer.c:83-84` also notes: after encoder + NimBLE controller, **only ~3KB heap remains**, so worker stacks had to be moved to static `.bss`. The same comment preserves a historical conclusion:
> "In the Opus era, raising stack to 16384 still crashed — the root cause was **heap exhaustion**, not stack."

Being sensitive to 1KB-level memory shifts makes this the #1 risk to stability.

Side notes: `audio_streamer_peak()` computes peak level yet nothing calls it → **no waveform on the recording screen**; USB transport is half-finished (`mode.c:13-19` `mode_channel_up(USB)` always returns false; no `usb_link` anywhere). Also, RF interference caused ghost button presses, forcing `app_state.c:10-72` to stack 5 groups of mV gates — removing BLE eliminates that too.

### 1.3 Positioning Correction: It's a "Wireless Mic," Not a Voice Assistant

> 2026-09-12 user clarification: the goal is **device as microphone → PC-side ASR → paste text**.
> Prioritize **extreme lightweight design**, while keeping **every app running reliably**.

This overrides the earlier draft idea of switching to Xiaozhi MCP. Once positioning changed, the answer changed.

### 1.4 Ruling Out Two "Seemingly Cleaner" Paths First

**① Device appears directly as a USB microphone (zero companion) → impossible on C3 hardware**

Espressif official FAQ & `esp-iot-solution` peripheral matrix:
- ESP32-C3 only has **USB-Serial-JTAG**: **"cannot customize descriptors"**, **"does not support modifying USB functions or descriptors"**.
- USB-OTG (for USB Audio / HID / MSC) exists only on S2 / S3 / P4; C3 is marked X.

→ **C3 cannot be a UAC microphone; a companion app is mandatory. Hardware fact.** (Moving to ESP32-S3 long-term would let the companion disappear.)

**② On-device local ASR → impossible**

On a C3 without PSRAM, ESP-SR only supports WakeNet9s wake words — **not MultiNet command words**, let alone continuous dictation.

**Conclusion**: "Device captures audio → send to PC → PC ASR + paste" **is already the optimal architecture for this hardware**. The issue isn't *what* it does, but *which transport* it uses.

### 1.5 The Real Optimization: Switch Transport from BLE to Wi-Fi

| Dimension | BLE (before) | **Wi-Fi UDP (recommended)** |
| --- | --- | --- |
| Stack memory | NimBLE controller **~44.7KB**, ~7KB largest contiguous block left | **0** — lwIP is already running (weather/time/upload) |
| Impact on other apps | **Must call `suspend_wifi_driver()`** (`app_voice.cc:222`), breaks weather/time/upload | No need to stop; apps coexist |
| Stability | Stack 4096→5120 (+1KB) causes `ble_hs_start` **boot loop** | No such risk |
| Bandwidth | 8KB/s (2M PHY + DLE 251; mbuf backpressure is the real bottleneck) | LAN Mbps-class, massive headroom |
| End-to-end latency | 100ms/packet pacing | Lower, though **ASR dominates latency** |
| RF interference | Yes (ghost presses; 5 mV-gate groups in `app_state.c`) | None |
| Code size | `ble_audio.c` 747 lines + full BLE wrapper | One UDP socket, a few dozen lines |
| Prerequisite | Pairing only, no shared LAN required | **Device and PC must share the same LAN** |

**Key insight: this pipe already exists.** Home avatar upload already runs over Wi-Fi (httpd, verified on hardware at `http://192.168.5.4`). The device↔PC IP path is already proven; Voice only adds a UDP port.

**Tradeoffs & mitigations**:
- Requires same LAN: naturally true when sitting at your PC.
- Peer IP discovery: UDP broadcast + companion reply for auto-discovery, or reuse the upload page's "device listens, PC connects" pattern.
- Companion receiver update: BLE notify → UDP socket (small change).

### 1.6 Recommendation: What to Keep vs. Change

**Keep (these designs are right — don't touch)**
- **ADPCM**: `adpcm.h:25-28` 4B header + 800B block, **independently decodable per block** → packet loss affects only one block, naturally suited to UDP. Much lighter than Opus (`audio_streamer.c:90` notes Opus crashed even at 16384 stack due to heap exhaustion).
- Push-to-talk interaction.
- Companion handling ASR + paste (dictated by hardware).

**Change (ranked by ROI)**
1. **Transport BLE → Wi-Fi UDP** — removes 44.7KB resident memory + forced Wi-Fi teardown + boot-loop risk + ghost presses, **hitting both lightweight and stability goals at once**.
2. Remove `suspend_wifi_driver()` calls.
3. Delete `ble_audio.c` (747) + half-finished USB `mode.c` + dead code → estimated 4.4k → ~1.5k lines.
4. **Add `APP_EV_TICK`** (P0, independent of transport, must be fixed anyway).
5. Wire up `audio_streamer_peak()` for a recording waveform.

**Regarding the "physical approval handbrake"**: unrelated to wireless mic (`app_state.c:585-612`, OK=approve / UP=reject / no timeout / screen stays on). Cut it to trim further if unused, or keep it — pure state machine, zero extra RAM.

> Note: if `suspend_wifi_driver()` / `resume_wifi_driver()` ever become unpaired (early return on error), Wi-Fi stays dead permanently. Moving to Wi-Fi eliminates this risk automatically.

---

## 2. AI Device (`apps/codex`)

### 2.1 Decisive Finding: The Data Pipeline Is Broken

This isn't a "weak feature" — **incoming data never even enters the state machine**:

```
buddy_ble.c:369   emits BUDDY_BLE_EVENT_RX_LINE
        ↓
app_codex.cc:112  on_codex_ble_event() only handles CONNECTED / DISCONNECTED
        ↓  ✗ no else branch for RX_LINE
buddy_orchestrator_process_rx()   ← zero callers across all of main/
                                    (only defined at buddy_orchestrator.c:42
                                     and declared at .h:29; confirmed via Grep)
        ↓  ✗
buddy_protocol_parse() never executes → s_codex_state is never written after init
```

**Verified** (`app_codex.cc:112-119`, verbatim):
```c
static void on_codex_ble_event(const buddy_ble_event_t *event, void *context) {
    (void)context;
    if (event->type == BUDDY_BLE_EVENT_CONNECTED) {
        ESP_LOGI(TAG, "Codex BLE connected");
    } else if (event->type == BUDDY_BLE_EVENT_DISCONNECTED) {
        ESP_LOGI(TAG, "Codex BLE disconnected");
    }
}
```

**Consequences**:
- `tokens` / `tokens_today` are **always 0**, regardless of BLE connection
- Task monitoring / approval popups / celebration animations **never trigger**
- `buddy_app_logic.c` (544 lines) is dead code; `buddy_screenshot.c` isn't in CMakeLists
- `app_codex.cc:190-210` — **all three buttons (OK / UP / DOWN) only play sound effects**; the UI hints "UP switch page / DOWN reject / OK allow" (`buddy_ui.c:379`) are unimplemented
- Home hint permanently reads "Please connect Codex Buddy on PC" (`buddy_ui.c:322-323`)

**Direct impact on Home (worse than it looks)**:
`s_usage_ready` is set in `codex_app_start()` (`app_codex.cc:164`) and **never cleared**. So visiting the Codex app even once turns Home's two stat cards from `--` into a **permanent `0`** — looking like real zero data, which is more misleading than `--`.

### 2.2 Risks of Embedding Codex Into Home

| Risk | Details | Severity |
| --- | --- | --- |
| **Wi-Fi vs. BLE architectural conflict** | `app_codex.cc:135` `suspend_wifi_driver()` kills Wi-Fi to make room for the 38KB canvas. Embedding in Home = **either permanently disable Wi-Fi** (killing weather/time/upload) **or likely OOM** with 38KB + Wi-Fi buffers | 🔴 Architectural deadlock |
| **42KB+ resident** | 38KB I4 canvas (`buddy_ui.c:18,505`) + 6KB task stack + 4KB NimBLE host stack, moving from on-demand to permanent | 🔴 |
| **Resident CPU** | 5fps full-screen 38KB memset + per-pixel redraw (`buddy_ui.c:485,558`), fighting Home for the lock and single core | 🟠 |
| **Zero benefit** | You'd only be moving "forever-zero counters + a BSOD sprite" with no new capability | 🔴 |

**Conclusion: do not embed.** Home already pulls Codex's only meaningful surface (`codex_app_get_usage()` for two stat cards); moving more in adds nothing and breaks Wi-Fi.

### 2.3 Recommendation (Two Steps)

**Step 1 (immediately, 1–2 hours): Fix the data pipeline so Home's two cards mean something**
Add the `RX_LINE` branch in `on_codex_ble_event()` forwarding to `buddy_orchestrator_process_rx()`.
Also fix `s_usage_ready` so `codex_app_get_usage()` returns false while BLE is disconnected, letting Home fall back to `--`.

**Step 2 (product decision, pick one)**
- **A. Keep the card**: keep the pixel pet as a desk toy, just don't embed it in Home
- **B. Remove the card**: keep `codex_app_get_usage()` as the data source and delete `buddy_ble` / `state` / `ui` / `orchestrator` / `app_logic` / `screenshot`. Launcher goes from 6 cards to 5

> ⚠️ **Verify before deleting**: `buddy_font_16.c` (31,044 lines) is **Home's Chinese font**. Every Chinese string on Home (name/bio/weather/hints) depends on it. **Never delete it when removing `codex/`.**

**Also fix**: `codex_app_stop()` does not free the `buddy_sound` task (4096B stack, no deinit, permanently resident after stop) + `buddy_settings.c:318` never calls `nvs_close` → **entering/exiting Codex leaks**.

---

## 3. Action Priority

| Priority | Action | Effort |
| --- | --- | --- |
| P0 | Add `APP_EV_TICK` (all Voice timeouts dead; holding button records forever) | Small |
| P0 | Add `RX_LINE` dispatch in `on_codex_ble_event` + fix `s_usage_ready` semantics | 1–2h |
| **P1** | **Voice transport BLE → Wi-Fi UDP** (saves 44.7KB, keeps Wi-Fi up, removes boot loops & ghost presses) | Medium |
| P1 | Fix Codex sound task / NVS handle leak | Small |
| P2 | Wire `audio_streamer_peak()` for recording waveform | Small |
| P2 | Delete BLE stack / half-finished USB / dead code (Voice 4.4k → ~1.5k lines) | Medium |
| P2 | Keep or remove Codex card | ✅ Decided: **removed**, see §5 |
| — | Keep or remove approval handbrake (unrelated to wireless mic) | TBD |

---

## 4. Appendix: Evaluation Method and Evidence

- Voice: read all 28 files in `main/apps/voice/`, focusing on `app_state.c` / `audio_streamer.c` / `ble_audio.c` / `app_protocol.c` / `app_voice.cc`
- Codex: read `main/apps/codex/`, double-checked key findings via Grep (`buddy_orchestrator_process_rx` confirmed zero callers)
- External facts (verified online 2026-09-12):
  - **ESP32-C3 only has USB-Serial-JTAG, cannot customize descriptors, cannot be a USB UAC mic** (Espressif FAQ + `esp-iot-solution` peripheral matrix; USB-OTG only on S2/S3/P4)
  - **ESP-SR on C3 (no PSRAM) only supports WakeNet9s, not MultiNet** → local ASR infeasible

---

## 5. AI Device Black Screen Root Cause & Removal (2026-09-12)

The user reported "opening AI Device shows a black screen." Investigation confirmed this module **had never run successfully on real hardware** in this project, and its value required a PC Codex bridge that isn't currently needed → **removed in full** with user approval.

### 5.1 Investigation Steps & Evidence

| Step | Method | Result |
| --- | --- | --- |
| 1 | Grep all historical logs for codex | **Zero hits** — never executed once on hardware since repo creation |
| 2 | Add diagnostic logs (canvas alloc / heap / LVGL lock) → build & flash → send `'4'` | `canvas 38468 bytes OK`, `ui_init done; screen loaded`, **no panic, no reboot** |
| 3 | Add canvas pixel histogram (count 16 palette indices every 2s) | `nonzero=4595` (ink=608 / dim=1583 / line=428 / orange=111), `active=1` |
| 4 | Audit LVGL 9 source | **Root cause**: see below |

Conclusion: **the canvas contents were correct and the Codex screen was active, yet the physical display stayed solid `0x080A0C` (near black)**.

### 5.2 Root Cause

`main/apps/codex/buddy_ui.c` used `lv_canvas` + `LV_COLOR_FORMAT_I4` (4bpp indexed color) as a full-screen framebuffer to save RAM (I4 = 38KB vs. RGB565 = 150KB, with only ~124KB free upon entry).

However, **LVGL 9's software renderer does not support blending I4 source images onto RGB565 destinations**:
- In `src/draw/sw/blend/lv_draw_sw_blend_to_rgb565.c:444-451`, the indexed image branch **only implements `case LV_COLOR_FORMAT_I1`** (gated by `LV_DRAW_SW_SUPPORT_I1`); I2/I4/I8 all hit `default: LV_LOG_WARN("Not supported source color format")` and draw zero pixels.
- Other destination formats (`rgb888`/`argb8888`/`l8`/`a8`/`al88`) similarly only handle I1.
- `sdkconfig` enables `CONFIG_LV_DRAW_SW_SUPPORT_I1=y`, and LVGL's Kconfig has **no switches for I2/I4/I8** — it is a capability limit of this LVGL version, not a missed flag.

That also explained why zero warnings appeared in serial logs: `LV_LOG_LEVEL` wasn't set to `WARN`.

### 5.3 Why Remove Instead of "Fix"

There is no cheap fix for I4 rendering:
- Switch to RGB565 full-screen canvas → needs 150KB, **not enough RAM** (~124KB free on entry).
- Bypass LVGL and push line buffers via `esp_lcd_panel_draw_bitmap()` → turns Codex into a special-case app outside LVGL's panel/transition ownership (refactor, not a fix).
- Even if rendering worked, **the app was still broken**: half the data/command pipeline wasn't wired (`buddy_orchestrator_process_rx` uncalled, buttons only play sound effects), and it needs a PC Codex bridge the user doesn't currently want.

Cost comparison: 38KB canvas + ~45KB NimBLE controller + `suspend_wifi_driver()` killing Wi-Fi on startup.

### 5.4 Execution

- **Saved the font**: moved `buddy_font_16.c` (4360-glyph Chinese font shared by Home + Radio) to `main/fonts/buddy_font_16.c`, declared in `main/fonts/app_fonts.h`.
- **Backup**: entire `codex/` directory (38 files) backed up to `F:\WORK\AI硬件\_diag\removed-codex-backup-2026-09-12\codex\` (also in git history).
- **Build**: removed 17 codex source files, `apps/codex` include path, and codex-only `-Wl,--wrap=ble_att_svr_register` linker flag (wrapper lived in `buddy_ble.c`) from `main/CMakeLists.txt`.
- **Registry**: removed `g_codex_app` and its extern from `app_registry.cc`; **added unknown app-id guard** (rejects switch if target doesn't exist, preventing a black-screen hang on the transition screen).
- **Enum**: removed `APP_ID_CODEX` from `app_base.h` and renumbered (`WIFI=4 / SETTINGS=5 / HOME=6`); updated serial keys in `main.cc` from `'1'-'7'` to `'1'-'6'`.
- **Launcher**: removed the "AI Device" card name and icon cases.
- **Home**: removed `codex_app_get_usage()` call; both stat cards (Today / Total) always show `--` (matches prior unconnected state); renamed `update_codex_labels` to `update_stat_labels`.
- **Deleted**: entire `main/apps/codex/` directory.

### 5.5 Hardware Verification (`_diag/after_remove.log`)

| Item | Before | After |
| --- | --- | --- |
| Launcher cards | 6 | **5** |
| Boot to Home | `Switching app: 0 -> 7` | `0 -> 6` (enum renumbered) |
| Free heap after boot screen | 132 KB | **141 KB** (+ ~9KB `.bss` reclaimed) |
| Free heap after leaving Home | 146 KB | **155 KB** |
| Serial `'4'` | → Codex (black screen) | → Wi-Fi (correct) |
| codex/BLE logs | Full screen of BLE_INIT/NimBLE | **Zero hits** |
| Panic / reboot | None | None |

Firmware size dropped from 3,161,360 → **3,108,096 bytes (−52KB)**; 26% app partition free.

### 5.6 Bonus Bug Found & Fixed: Voice Exit Always Crashed (Pre-existing)

Running a full app sweep after removing Codex revealed that **entering and exiting AI Voice 100% panicked and rebooted** (`Load access fault`). Historical logs never showed `Switching app: 2 -> 3` or `Stopping app: Portable AI Voice` — that path had never been tested before.

`riscv32-esp-elf-addr2line` call stack:
```
app_registry_switch_to (app_registry.cc:141)
 → voice_app_stop (app_voice.cc:292)
  → app_ui_deinit (app_ui.c:412) → app_ui_hide (app_ui.c:407)
   → lv_screen_load → lv_obj_add_flag → lv_obj_invalidate
    → lv_obj_tree_walk → lv_obj_get_display → lv_obj_get_parent   ← crash here
```

**Root cause**: `app_ui_show()` in `app_ui.c` cached `lv_screen_active()` (which at that moment was `app_registry`'s **transition screen**) in `s_previous_screen`, and `release_transition_screen()` deleted it once the switch finished → leaving Voice called `lv_screen_load()` on a dangling pointer. Restoring the previous screen was unnecessary anyway since `app_registry` owns screen transitions.

**Fix**: deleted `s_previous_screen` and all restore logic from `app_ui.c`; `app_ui_hide()` only hides its own chrome. Voice was the only app doing this.

**Verification**: `_diag/voice_exit_test.log` (before) panicked every time; `_diag/voice_fix_verify.log` (after) entered/exited twice cleanly with `Voice App cleanly stopped. Free heap: 105 KB`, zero panics; `_diag/full_sweep.log` passed all 5 apps in order + long-press OK back to Home.

### 5.7 If Restoring Codex in the Future

1. Retrieve source from `_diag/removed-codex-backup-2026-09-12/codex/` or git history (keep `buddy_font_16.c` inside `main/fonts/`).
2. **Fix I4 rendering first**: switch `buddy_ui.c`'s canvas to an LVGL-supported format, or push line buffers directly to the panel (`buddy_i4.c` / `buddy_sprite.c` can stay).
3. Wire up `buddy_orchestrator_process_rx()`.

- Note on Xiaozhi AI v2 capability matrix (ESP-SR wake word / Opus / streaming ASR+LLM+TTS / voiceprint / device & cloud MCP / ESP32-C3 support): applies to a "voice assistant" positioning; after the user clarified "wireless microphone," Xiaozhi is no longer a replacement for Voice (updated in §1.3–§1.6).

---

## 6. AI Voice Transport Rewrite: BLE → Wi-Fi UDP (2026-09-12)

Direction approved by the user: **rewrite transport to Wi-Fi UDP** and **completely replace BLE (no fallback)**.
Full protocol contract is in [`voice-udp-channel.md`](./voice-udp-channel.md); this section only records what was done, measured results, and boundaries.

### 6.1 In One Sentence

Entering Voice no longer kills Wi-Fi; uplink audio/events moved from NimBLE notify to UDP unicast; NimBLE dropped out of the link completely.

### 6.2 Protocol (Shared Contract Between Device and Companion)

| type | Direction | payload | Total length (incl. 1B type) |
| --- | --- | --- | --- |
| `0x01` AUDIO | Device→PC | `[seq][0x80]` + 804B IMA ADPCM block | 807B |
| `0x02` EVENT | Bidirectional | UTF-8 JSON line (**with trailing `\n`**) | ≤ 513B |
| `0x03` BEACON | PC→Device | `{"v":1,"role":"pc","port":33333}`, broadcast every 1s | ~40B |
| `0x04` PING | Device→PC | Empty, every 2s, **keepalive only** (not dispatched to relay) | 1B |

- Port **33333**; companion = server (bind + broadcast beacon), device = client (bind + learn PC IP from beacon).
- `link_up` = peer IP learned **and** last peer packet < 3000ms ago.
- **AUDIO keeps the BLE-era 2B fragment header** (now `[seq][0x80]`) so `reassemble_adpcm()` needs zero edits; EVENT keeps `\n` so `reassemble_event()` needs zero edits.

### 6.3 What Changed

**Device (`passport-os`)**

| File | Change |
| --- | --- |
| `main/apps/voice/udp_audio.c` / `.h` | **New** (348 lines): socket + RX task + beacon learning + PING keepalive |
| `main/apps/voice/mode.c` | Rewritten as single-transport forwarder (dropped USB half-finished branch) |
| `main/apps/voice/app_voice.cc` | Removed `suspend_wifi_driver()` / `resume_wifi_driver()`; `ble_audio_*` → `udp_audio_*` |
| `main/apps/voice/app_state.c` / `app_ui.c` | Display label `"BLE"` → `"WiFi"` |
| `main/CMakeLists.txt` | `ble_audio.c` → `udp_audio.c`; dropped `bt` from `REQUIRES` |
| `main/apps/voice/ble_audio.c` / `.h` | **Deleted** (747 lines; backup in §6.7) |

**Companion (`folo-ai-passport-voice/companion/`)**

| File | Change |
| --- | --- |
| `udp_transport.py` | **New**: `UdpTransport` implementing the existing 5-method contract (`scan`/`connect`/`write`/`notify`/`disconnect`) + beacon loop + read thread |
| `relay.py` | Added `channel == "wifi"` branch in `_build_transport()` |
| `fre_state.py` | Added `"wifi"` to `VALID_CHANNELS`; removed stale "WiFi channel removed" error text |
| `tests/test_udp_transport.py` | **New**: 13 unit tests (including cross-module contract with `reassemble_adpcm` and real socket loopback) |

Core `relay.py`, `adpcm.py`, `asr_client.py`, and `inject.py` were **untouched**.

### 6.4 Measured Results

| Item | Before | After |
| --- | --- | --- |
| Firmware size | 3,108,096 B | **2,870,416 B (−232 KB)** |
| App partition free | 26% | **32%** |
| NimBLE symbols in ELF | Present | **Zero** (`nm` finds no `ble_audio*` / `nimble_port*` / `ble_gap_*` / `ble_gatts*`) |
| Wi-Fi when entering Voice | `StopStation()` + `esp_wifi_deinit()` | **Completely untouched** |
| Transport code | `ble_audio.c` 747 lines | `udp_audio.c` 348 lines |

Build `BUILD_EXIT=0`; hardware `_diag/udp_voice.log`: clean enter/exit (`UDP RX task started (port 33333)` → `UDP channel ready` → `UDP channel closed`), Wi-Fi stayed up, zero NimBLE logs, `Free heap: 131 KB` after exit, no panic. Companion unit tests: `13 passed` (`_diag/pytest_udp.log`).

### 6.5 Verification Boundaries

**Live device→PC audio e2e was not run on this machine** due to network topology, not code: the device connected to `ZTE-2302-5G` (`sta ip: 192.168.5.4`), while this PC's only routable interface was `192.168.1.3` (Ethernet, Wi-Fi adapters disconnected); `Test-Connection 192.168.5.4` returned False.

To reproduce e2e: run `relay.py` on a PC **on the same subnet as the device** with companion `channel` set to `wifi` (`udp_port` blank = 33333), and allow inbound UDP 33333 in the firewall popup.

### 6.6 Residual Risks (Same as `voice-udp-channel.md` §8)

1. Requires same subnet; router **AP isolation (client isolation)** blocks beacons → permanently OFFLINE.
2. **No encryption or authentication** (sole security regression): any host on the subnet can spoof beacons or downlink JSON.
3. Single-device assumption (fixed port 33333; two devices on the same gateway conflict).
4. Resident Wi-Fi + LVGL + capture heap headroom checked after exit (131 KB), but **continuous long-duration recording** not yet stress-tested.

### 6.7 Follow-up Cleanup

Design doc §7 slated `ble_audio.c/.h` for removal, yet review found both files **still sitting in the workspace** (git showed `M`). Confirmed they were **not in `main/CMakeLists.txt` SRCS and had zero `#include "ble_audio.h"`** → orphaned dead code, now deleted.

- Backup: `_diag/removed-ble-backup-2026-09-12/` (`ble_audio.c` 747 lines + `ble_audio.h` 128 lines).
- Recoverable from git history (`git show HEAD:main/apps/voice/ble_audio.c`).
- Rebuilt to verify (`_diag/build_udp2.log`) → **build unaffected**.
