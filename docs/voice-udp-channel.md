# AI Voice · Wi-Fi UDP Channel Design (2026-09-12)

> This document is the **shared contract between the device and the companion app**. Changes on one side must be kept in sync on the other.

## 0. In One Sentence

Replace AI Voice's uplink transport from BLE to Wi-Fi UDP: the device and PC are on the same LAN, the companion broadcasts a beacon every second, the device hears it and learns the PC's IP, and then audio and events flow over UDP unicast; **the entire BLE layer is removed**.

---

## 1. Why Switch (Cost of the Previous BLE Setup)

| Cost | Evidence |
| --- | --- |
| Entering Voice kills Wi-Fi, disconnecting all other apps | `app_voice.cc` `suspend_wifi_driver()` → `StopStation()` + `esp_wifi_deinit()` |
| NimBLE controller stays resident at ~44.7KB, leaving only ~7KB largest contiguous block | Original comment in `ble_audio.c` |
| Raising TX stack 4096→5120 (+1KB) causes `ble_hs_start` to fail → **boot loop** | Same as above |
| RF interference caused ghost button presses | `app_state.c` stacked 5 groups of mV gates to fight this |
| Code size | `ble_audio.c` was 747 lines, nearly half of the voice transport layer |

**Historical fact**: This project originally had a Wi-Fi channel using **WebSocket + mDNS** (`ws_client.c` / `mdns_resolver.c` / `wifi_app.c`), which was completely removed during refactoring, and the git history was squashed (only 1 commit remains), so it is unrecoverable.
We are rebuilding on **UDP** because:

- No HTTP Upgrade / mTLS handshake; device-side code is roughly 1/3 the size of WS;
- UDP datagrams are naturally message-framed — one datagram is one audio block, **no fragment reassembly needed**;
- Each ADPCM block carries its own predictor/index header, so **dropping one packet only loses 100ms without losing sync**, matching UDP's loss model naturally; switching to raw PCM would misalign all subsequent samples on missing bytes;
- The endpoint already exists: home avatar upload already runs over Wi-Fi (real hardware `http://192.168.5.4`), so the Wi-Fi stack is a proven path.

---

## 2. Roles and Ports

| Side | Role | Behavior |
| --- | --- | --- |
| Companion (PC) | Server | `bind 0.0.0.0:33333`; broadcasts a beacon to `255.255.255.255:33333` every **1000ms** |
| Device (ESP32-C3) | Client | `bind 0.0.0.0:33333` (listen for beacon); after learning PC IP, unicasts to `<pc_ip>:33333` |

Port constant: `VOICE_UDP_PORT = 33333` (same port in both directions).

- The device **does not broadcast**: it only listens.
- The companion learns the device address from `recvfrom`'s source address, so the device needs no announcement protocol.
- The companion ignores all received `type==0x03` (beacon) packets — those are loopbacks of its own broadcast, not traffic from the device.

---

## 3. Packet Format

```
Each UDP datagram = [1B type][payload]
```

| type | Direction | payload | Total length (incl. 1B type) |
| --- | --- | --- | --- |
| `0x01` AUDIO | Device→PC | `[seq][0x80]` + 804B IMA ADPCM block | 807B |
| `0x02` EVENT | Bidirectional | UTF-8 JSON line (**with trailing `\n`**) | ≤ 513B |
| `0x03` BEACON | PC→Device | UTF-8 JSON `{"v":1,"role":"pc","port":33333}` | ~40B |
| `0x04` PING | Device→PC | Empty | 1B |

`0x04 PING` is a **keepalive-only** packet: while the Voice app is running, the device sends one every **2000ms**.
It is consumed directly in the `udp_transport.py` read thread (refreshing device address and timestamp) and **is not dispatched to `relay`**, so the relay core doesn't even know it exists. Without it, when the device is idle (not recording, no events), the companion cannot distinguish "device is still there" from "device exited the Voice app."

### 3.1 Why AUDIO Still Keeps the 2B Fragment Header

In the BLE era, the header was `[block seq][frag seq | 0x80 last]`, so a lost fragment only damaged that block without desynchronizing later blocks.
Under UDP, every block is always **single-fragment + last-fragment**, so the header degenerates to `[seq][0x80]`, **keeping it means not a single line of the companion's `reassemble_adpcm()` needs to change** — it still finalizes and decodes on "new seq + is_last."
`seq` increments `mod 256` per block; duplicate or late blocks are dropped by the companion's existing `last_seq` logic.

### 3.2 Why EVENT Includes `\n`

Matches BLE so the companion's `reassemble_event()` continues splitting lines on `\n` with zero changes.

---

## 4. Discovery and Link State

```
companion ──beacon(1s)──► device
                             │ record src_ip + timestamp
                             ▼
                     first / IP changed / >3s since last → send device.hello
                             │
device ──AUDIO/EVENT unicast──► companion (source IP is device IP)
```

| State | Condition |
| --- | --- |
| `link_up` | Peer IP learned **and** time since last received peer packet < `PEER_TIMEOUT_MS` (3000) |
| `link_up == false` | UI displays OFFLINE banner, **PTT disabled** (same semantics as BLE "EVENT not subscribed") |
| `connected` | Same as `link_up` (BLE had separate connected vs. subscribed states; UDP does not) |

The device-side public API maps 1:1 to the old `ble_audio_*` functions, so `mode.c` / `app_voice.cc` only needed renamed calls.

### 4.1 How Reconnection Works (Automatic on Device / Manual Restart on PC)

**Device side: fully automatic, no buttons or menus.**

- While the Voice app is running, the socket stays bound to `33333` listening for beacons (`rx_task` in `udp_audio.c`).
- On receiving a beacon → learns PC IP → immediately sends a `device.hello`. Log:
  `companion beacon from 192.168.x.x → link up`.
- If the PC stays silent past `VOICE_UDP_PEER_TIMEOUT_MS` (3000 ms = 3 beacon intervals) → `link_up=false`
  → UI shows "Disconnected from PC, reconnecting" banner and **disables PTT**.
- As soon as beacons resume, it reconnects automatically: `peer_accept_beacon()` detects that the peer disappeared and returned (gap > `PEER_STALE_US`, effectively 3 s) and **sends `hello` again** so the companion re-learns the device address.
- Exiting the Voice app clears peer memory (`udp_audio_deinit()` clears `s_peer_known`), so the next entry rediscovers from scratch.

**PC side: v1 does not auto-reconnect — relay must be restarted after disconnect.**

- The `udp_transport.py` class docstring literally states *"Wi-Fi UDP transport layer (single device; v1 does not auto-reconnect, matching BLE semantics)."*
- Device silent for `LINK_TIMEOUT` (6.0 s = 3 PING intervals) → triggers `on_disconnect`
  → `_handle_disconnect()` in `relay.py` sets `_stop` and pushes stop markers to both queues
  → `_drain()` exits → `run()`'s `finally` closes the session and calls `t.disconnect()`
  → **`run()` returns and the process exits**.
- So "reconnecting" means **running `python companion/relay.py` again on the PC**.

The PC-side channel is selected by `companion/config.local.json`:

```json
{ "channel": "wifi", "udp_port": "" }
```

(Leaving `udp_port` empty uses `33333`. `_build_transport()` in `relay.py` selects `UdpTransport` based on this.)

**Three prerequisites to connect** (if any fails, it stays OFFLINE forever):

1. Device and PC are on the **same subnet** (same router); the router must not enable **AP isolation**.
2. Companion is running on the PC with `channel` set to `wifi`.
3. Windows **firewall allows inbound UDP 33333** (click Allow on the first-run prompt).

**Log reference**:

| Symptom | Meaning |
| --- | --- |
| `UDP channel ready (port 33333), waiting for companion beacon` | Device is listening, has not heard the PC yet |
| `companion beacon from 192.168.x.x → link up` | Reconnected successfully |
| Stuck on the first line | PC isn't broadcasting / different subnet / blocked by firewall / AP isolation |

> Real-world pitfall encountered: the device connected to `ZTE-2302-5G` and got `192.168.5.4`, while the PC's only routable address at the time was `192.168.1.3` (Ethernet, with all Wi-Fi adapters disconnected) → different subnet, so beacons never reached the device.
> **The PC must be on the same Wi-Fi/router as the device**, not merely "able to reach the internet."

---

## 5. Session Sequence

```
Device                                          PC companion
 │  Hold UP → local chime → start capture
 │ ── EVENT voice.start(audio=ima_adpcm) ──►    start ASR stream
 │ ── AUDIO ×N (1 block every 100ms) ──────►    decode per block → feed Volcengine ASR
 │                                              └─ interim results → overlay / downlink transcript
 │  Release UP → drain ring → voice.end
 │ ── EVENT voice.end ─────────────────────►    send ASR finish
 │ ── EVENT status(drop=n) ────────────────►    reconcile against locally received frame count
 │ ◄─ EVENT agent.status(done) ────────────     device returns to DONE
```

Downlink (PC→device) carries only `type=0x02` EVENT messages: `transcript` / `agent.status` / `agent.approval_request` / `time.set`, all dispatched via `app_protocol_parse()`, identical to BLE.
The hotkey forwarder also sends `pc.status` (1s readiness heartbeat) and `pc.ptt` (see 5.1).

### 5.1 Hold PC Keyboard Hotkey to Open Mic (`pc.ptt`, 2026-11-21)

Holding the input-method hotkey on the PC opens the device microphone so the device acts as a PC mic; holding the device's UP button retains its original behavior.

```
PC companion                                   Device
 Hold hotkey for 0.2s (no other keys pressed)
 ── {"type":"pc.ptt","active":true} ──►         READY and link_up and pc_ready → open mic
                                                ◄── voice.start + AUDIO ×N
 Keepalive active:true every 0.5s ────►         refresh lease timestamp
 Release ── active:false ×2 ──────────►         close mic (drain) → voice.end
```

- `active` must be a JSON boolean; missing or other types are dropped.
- If the device does not receive a renewal within `APP_PC_PTT_TIMEOUT_MS` (1500 ms), it automatically closes the mic so a lost stop frame or frozen PC app cannot leave the mic stuck open.
- `pc.ptt` is ignored during a device-button session; releasing the device's UP button does not interrupt a PC-triggered session. If `pc.status` becomes not ready or the link drops, the session cancels as usual.
- After hitting the 10-minute cap, `active:false` (releasing the hotkey) must be received before opening the mic again.
- Companion defaults to `pc_trigger=hotkey`: the user holds the IME hotkey directly, so the IME is triggered by the real keypress and stops on release with no injection from companion (hold mode only).
  Optional `pc_trigger=space` (global hook intercepts long-press Space and companion injects the hotkey) proved less reliable in testing. Device-side protocol is identical for both.

---

## 6. Packet Loss and Reconciliation

- Each audio datagram = one 100ms block; each block carries its own predictor/index header → **dropping one packet only loses that 100ms without losing sync**.
- The companion's `_finalize_adpcm_block()` already implements miss counting and zero-fill pacing; this change **does not modify it**.
- The device's `audio_streamer_take_drops()` continues reporting in the `status` frame after `voice.end`, preserving two-sided reconciliation.
- New relative to BLE: UDP has no retransmits, so **packet loss shows up directly in transcription** (BLE hid it via link-layer retransmission). On a LAN, measured loss should be near 0.

---

## 7. Removal List / Untouched List

**Removed**

- `main/apps/voice/ble_audio.c` / `ble_audio.h` (747 lines) + entry in `main/CMakeLists.txt` and `bt` dependency
- `suspend_wifi_driver()` / `resume_wifi_driver()` in `app_voice.cc` (entering Voice no longer stops Wi-Fi)
- Half-finished USB branch in `mode.c` (`mode_channel_up(USB)` was always false and never usable)

**Untouched**

- `app_protocol.c` / `audio_streamer.c` / `adpcm.c` / `app_state.c` / `app_ui.c` / `app_events.c`
  — all of these are transport-agnostic and were not modified.

---

## 8. Open Issues / Risks (Good to Know)

1. **LAN prerequisite**: Device and PC must be on the same subnet. If the router enables **AP isolation (client isolation)**, broadcasts never reach the device → permanently OFFLINE. Home routers disable this by default.
2. **No encryption, no authentication** (⚠️ the sole **security regression** of this change): BLE used pairing encryption against eavesdropping and injection; UDP is plaintext with no identity verification — any host on the same subnet can spoof a beacon or inject downlink JSON. Currently accepted for a personal device on a home LAN. To harden later: include a shared key in the beacon and HMAC the UDP payload.
3. **First-run firewall prompt**: Windows blocks inbound UDP 33333 until allowed in the popup (or added manually).
4. **Single-device assumption**: Port 33333 is fixed, so two devices on the same gateway will conflict. This version is designed for a single device.
5. **Needs hardware confirmation**: ESP32-C3 heap headroom with resident Wi-Fi + LVGL + audio capture running simultaneously (the old BLE design relied on `esp_wifi_deinit()` to free memory; now Wi-Fi stays up and must be measured).

---

## 9. Measured Results (2026-09-12)

| Item | Before | After |
| --- | --- | --- |
| Firmware size | 3,108,096 B | **2,870,416 B (−232 KB)** |
| App partition free | 26% | **32%** |
| Transport code | `ble_audio.c` 747 lines + `mode.c` 55 lines | `udp_audio.c` 348 lines + `mode.c` 56 lines |
| NimBLE symbols in ELF | Present | **Zero** (`nm` finds no `ble_audio*` / `nimble_port*` / `ble_gap_*` / `ble_gatts*`) |
| Wi-Fi when entering Voice | `StopStation()` + `esp_wifi_deinit()` | **Completely untouched** |

Build: `BUILD_EXIT=0` (WSL + ESP-IDF 5.5.3).

> The size drop came primarily from the `bt` component no longer being linked — simply deleting source files wouldn't save 232KB; the whole NimBLE stack dropped out of the link. This also shows that as long as nothing references it, `CONFIG_BT_ENABLED=y` does not pull code into the firmware.
>
> Correction to an earlier optimistic estimate: we previously wrote "voice 4.4k lines → ~1.5k lines." Measured size of the voice directory (including headers, UI, state machine) is still 4,865 lines — what was actually cut was ~400 lines of transport code and the NimBLE dependency; UI / state machine / protocol rightly stayed and shouldn't have been counted as removable.
>
> Follow-up cleanup (2026-09-12 re-check): `ble_audio.c` (747) / `ble_audio.h` (128), slated for removal in §7, were still sitting in the workspace (not in CMakeLists, not included anywhere) and have now been deleted. The voice directory dropped from 4,865 → **3,991 lines** (`_diag/elf_verify2.log`), with no change to firmware size or symbol table (`_diag/build_udp2.log`: still `0x2bcc90` / 32% free).
