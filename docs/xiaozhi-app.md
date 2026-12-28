# Xiaozhi AI Voice Chat App (`passport-os/main/apps/xiaozhi`) Refactoring Log

This document records the root-cause analysis and fixes after merging FoloToy's `folo-ai-passport-xiaozhi` conversation capability into Passport OS, specifically targeting two issues: "service doesn't work (no reply)" and "unstable / crashes during conversation."

Hardware: ESP32-C3 (400KB SRAM / 8MB Flash), with approximately **94KB** free heap after app startup.
Desktop log baseline: `Initial Free Heap: 95 KB`; upon entering the Xiaozhi app: `94 KB`.

---

## 1. Summary of Conclusions

| # | Symptom | Root Cause | Fix |
| --- | --- | --- | --- |
| 1 | Cannot connect to Xiaozhi backend / no reply | Completely skipped the official **OTA config fetch** flow, hardcoding `wss://api.tenclass.net/xiaozhi/v1/` + literal `test-token` instead of receiving `websocket{url,token,version}` from the server | Added `xiaozhi_ota.cc`: follows official `POST /xiaozhi/ota/`, parses `websocket` / `activation`, and persists results to NVS |
| 2 | No reply | `listen`/`abort` messages **omitted `session_id`**, so the server could not attach the turn to a session | Parse server `hello.session_id` and echo it in all outbound messages |
| 3 | No reply | Handshake lacked the `Protocol-Version` header; `Client-Id` spoofed the MAC (official backend requires a persistent UUIDv4) | Add `Protocol-Version`; generate a UUIDv4 on first boot and store it in NVS |
| 4 | No reply (intermittent) | Client **DTX silence suppression**: drops packets when silence is detected, so the server receives no audio and never replies | `enable_dtx = false` (DTX only hurts in push-to-talk scenarios) |
| 5 | Reply not visible on screen | Reply text was bound to the `llm` message, whereas the official `llm` only carries `emotion` and the text is in **`tts/sentence_start`** | Rebind reply text to `tts/sentence_start` (keeping compatibility with `llm.text` on some servers) |
| 6 | **Crash (100% reproducible)** | "Press OK to interrupt while AI is speaking": websocket task called `StartPlayback()` while input task called `StopPlayback()`, mutating the same codec handle and buffers without locks → use-after-free → panic reboot | Allow only the control task to manage audio lifecycle; websocket callbacks only post events / push to ring buffer |
| 7 | Crash (stack overflow) | Opus codec scratch buffers live on the stack: **~19KB for encode, >6KB for decode**; the original 24KB recording stack barely fit, but after splitting tasks no single stack was large enough | Share **one persistent worker thread** (20KB stack) for encode and decode; half-duplex makes them naturally mutually exclusive |
| 8 | Crash (stack overflow) | Deep call chain of OTA mbedTLS handshake + NVS/SPI-Flash reads overflowed the control task's 6KB stack | Move OTA into a temporary `xzg_ota` task (12KB stack) that deletes itself on completion |
| 9 | Hang / deadlock | `StopRecording()` spun indefinitely waiting for task exit; once the recording task blocked in `portMAX_DELAY` I2S read, `esp_websocket_client_stop()` also waited forever | Change all task waits to **bounded timeouts**; on timeout, log and continue teardown |
| 10 | App stuck on "Thinking", OK unresponsive | State machine lacked a timeout: if the server never returned `tts`, it stayed in Thinking forever | Add thinking/reply timeout fallback that automatically aborts back to Idle |

---

## 2. Key Measured Numbers (Real-Hardware `COM3` Serial Logs)

Numbers worth keeping in mind during future changes so we do not regress:

| Item | Measured value | Notes |
| --- | --- | --- |
| Opus **encoder** stack requirement | ~19KB | `clt_mdct_forward_c` / `silk_NSQ_c`; an 8KB stack overflowed by 6040 bytes |
| Opus **decoder** stack requirement | >6KB | `quant_all_bands`; a 4KB stack overflowed by 1320 bytes |
| Opus encoder **heap** footprint | ~23KB | Opened/closed per turn to return memory to heap |
| Server-sent sample rate | **24000 Hz** | Decoder and codec must open at 24kHz, otherwise pitch and speed are wrong |
| Server-echoed `frame_duration` | Follows client | Server `hello` echoes whatever value the client advertises |
| Free heap while speaking | ~14KB | Encoder + TLS both active; this is the tightest moment |
| Free heap during reply | ~20KB | Encoder released, decoder active |

**Frame duration choice**: Client advertises **60ms**, encoding side fixed at **16kHz** mono.
20ms and SILK (VOIP) encoding were tested, but the server never responded (reverted),
and frame duration barely affects encoder stack usage (CELT scratch buffer size is largely independent of frame duration).

**Known benign logs**:

- `tts state=sentence_end (ignored)` — newer servers send this just to mark the end of a sentence;
  it does not affect audio streaming or the state machine, so ignoring it is correct.
- `Playback ring full (...), frame dropped` — server burst exceeded buffer headroom.
  Should not happen normally; if frequent, increase `kPlayRingCap` (at the cost of equivalent heap).
- `WebSocket error, type=0/1` followed by `letting it auto-reconnect` — transient network jitter.
  Verified on hardware: disconnect → recording cleans up → client auto-reconnects → re-handshakes → conversation continues,
  with no reboot or user intervention required.

---

## 3. Architecture: Single-Owner Control Task

```text
Button task (3072 stack) ──post──┐
                                 ├─► xzg_ctl (control task, 6KB stack)
WebSocket task (5KB stack) ─────┐│     * Sole caller of Protocol::Start/Stop/Trigger*
   └ Callback does only 2 things:││     * Sole caller of AudioService Start*/Stop*
       · Push event to queue ───┘│     * Sole caller of ui_*
       · Push Opus to ring buf ──┘     * Sender of recorded frames (drain_audio_tx)
                                             │
xzg_ota (temp, 12KB stack) ── OTA HTTPS handshake, self-deletes when done
xzg_audio (persistent, 20KB stack) ── record encode / play decode (half-duplex, shared stack)
```

Key points:

- **Never do blocking work inside WebSocket callbacks** (no decoding, no I2S writes, no blocking locks).
  The old implementation called `PlayAudioFrame()` (decode + blocking I2S write) directly inside the callback,
  forcing the network task to do audio work.
- **`Protocol` is a function-local static object and is never destroyed**, eliminating "callback accesses destroyed object" at the root.
- **`xzg_audio` is created when the app starts**: heap is still fresh and contiguous (largest block 50KB+), guaranteeing the 20KB contiguous stack succeeds; waiting until the user presses talk hits a fragmented heap (largest block only 7KB) after TLS/OTA and fails every time.
- **`Deinit()` returns the persistent thread and buffers to the heap on exit**: after leaving Xiaozhi, `free heap` recovers to 80KB so Radio / Codex and other apps are not starved.
- **Persistent Opus encoder (2026-09-14 memory fix)**: the encoder needs ~25KB contiguous memory (measured open failure `ret:-7` when `largest=22528/23552`), whereas mid/late-session `largest` drops to 4–9KB—opening on demand inevitably fails on a fragmented heap. Now `Init()` calls `EnsureEncoder()` to keep it persistent, and `StopRecording()` no longer closes it; if the decoder cannot open during playback, the encoder is temporarily dropped (`enc_dropped_for_playback_`) and immediately restored in `StopPlayback()/AbortPlayback()`. If decoder teardown is not confirmed idle, the handle is retained (the old code nulled it out = permanent ~13KB leak).
- **Accompanying global memory freeing** (otherwise the persistent encoder starves the TLS handshake with `Dynamic Impl: alloc(3778) failed`): home screen `s_portrait_a8` (14.4KB A8 portrait buffer) and boot chime `s_note` (3.2KB) moved from `.bss` to allocate-on-use/free-on-done; free heap during a Xiaozhi session rose from ~30KB to ~48KB. Verified on hardware: 3 turns of record/play succeeded, exiting recovered to `free=99.5KB/largest=51.2KB` with no leak (`_diag/xz_memfix4.log`).

---

## 4. File Responsibilities

| File | Responsibility |
| --- | --- |
| `app_xiaozhi.cc` | Single-owner control task, state machine, timeout fallbacks, button events, recording frame TX |
| `xiaozhi_protocol.{h,cc}` | WebSocket v3: request headers, `hello` handshake, `session_id`, fragment reassembly, message parsing |
| `xiaozhi_audio.{h,cc}` | ES8311 half-duplex audio: persistent worker thread, ring buffer, bounded waits, memory gate |
| `xiaozhi_ota.{h,cc}` | Official backend OTA/activation: exchanges for `websocket{url,token,version}`, displays activation code |
| `xiaozhi_store.{h,cc}` | NVS config read/write (namespace `xiaozhi`, compatible with official `websocket`) |
| `xiaozhi_ui.{h,cc}` | LVGL UI; every entry point re-validates widget pointers under the lock |

---

## 5. Configuration Keys

NVS namespace `xiaozhi` (can be written via `nvs_flash` tools or a future serial command):

| Key | Default | Description |
| --- | --- | --- |
| `ws_url` | empty | For self-hosted server, set `ws://192.168.x.x:8000/xiaozhi/v1/` |
| `token` | empty | Usually empty for self-hosted servers; written automatically by OTA for official backend |
| `version` | 3 | Protocol version |
| `ota_url` | `https://api.tenclass.net/xiaozhi/ota/` | Change this for a self-hosted server |
| `client_id` | auto-generated on first boot | Persistent UUIDv4; **do not edit manually** (changing it changes device identity) |

Priority: **OTA response > `xiaozhi` namespace > official `websocket` namespace > built-in defaults**.
Cached for 10 minutes; re-fetched after 3 consecutive connection failures.

### Official Backend (xiaozhi.me)

On first connect, the device POSTs to the OTA endpoint:

- If `activation{code,message}` is returned → screen displays "Pending activation, binding code XXXXXX";
  add this device's MAC in the xiaozhi.me console. It retries automatically every 30 seconds after binding, **no reboot needed**.
- If `websocket{url,token,version}` is returned → already bound; connects automatically and starts chatting.

The device MAC is shown directly on the Xiaozhi app UI (first line below the top bar: `Device MAC: xx:xx:...`).

### Self-Hosted Server (xiaozhi-esp32-server)

Point `ota_url` in NVS to your self-hosted server's OTA endpoint, or write `ws_url` + `version` directly.

---

## 6. Buttons

| Button | State | Action |
| --- | --- | --- |
| OK single-click | Disconnected | Retry connection immediately |
| OK single-click | Idle | Start speaking |
| OK single-click | Listening | Stop speaking, upload and wait for reply |
| OK single-click | Replying | Interrupt (stop audio first, then notify server) |
| OK single-click | Thinking | Ignored (25-second timeout fallback) |
| Volume+ / Volume− | Any | Volume ±10% |
| Long-press OK | Any | Return to launcher (handled globally) |
