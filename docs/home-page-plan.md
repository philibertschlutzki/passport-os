# Home Page (Personal Dashboard) Redesign Plan & Handoff

> Goal: Add a "Home" app to Passport OS showing avatar, name, bio, Codex quota (tokens), date, and weather.
> Core constraint: ESP32-C3 single-core low RAM (~200–300KB free heap); stability comes first in every design choice.
> Handoff status: All 5 underlying modules + §5.1–§5.5 are complete (quota API, `app_home`, Launcher registration, CMake, boot to Home).
> **Not yet build-verified**: No ESP-IDF on the original authoring machine (historical builds ran in WSL `/opt/esp-idf`, and `wsl.exe` was blocked by security policy). Verify inside WSL per §5.6.
> Two intentional deviations from this doc are recorded in [§7](#7-deviations-from-this-doc).

---

## 1. Key Hardware & Framework Facts (Must-Read)

| Item | Value |
|---|---|
| Project directory | `F:/WORK/AI硬件/passport-os` (ESP-IDF ≥ 5.5.0, target=`esp32c3`) |
| Display | ST7789P3 240×320 portrait, LVGL 9, RGB565 |
| Flash / partitions | 8MB: `nvs` 0x6000 / `factory` 4MB / `cardid` (nvs) / **`storage` (SPIFFS) 2MB @`0x420000`** (previously unused; Home avatar stored here) |
| App framework | `passport_app_t` (`init`/`start`/`stop`/`on_key`), registered in `s_apps[]` in `main/launcher/app_registry.cc` |
| App switching | `app_registry_switch_to()`: loads transition screen → stops old app (frees memory) → starts new app. Long-press OK globally returns to Launcher |
| Launcher | Card carousel UI; `launcher_ui_hide()` deletes the entire UI to save RAM. New apps must follow the "delete screen on stop" pattern (see `launcher/settings.cc`) |
| Wi-Fi | `WifiManager::GetInstance()`: `IsConnected()/GetIpAddress()/GetRssi()/SetEventCallback()` (`components/esp-wifi-connect`) |
| Color byte order | LVGL internal little-endian RGB565, `esp_lvgl_port` `swap_bytes=true` out to SPI. **Web avatar encoder sends little-endian** (implemented accordingly) |
| Serial commands | `u`/`d`/`o`/`l` = up / down / OK / long-press OK; `'1'-'5'` = jump straight to app (`radio..settings`). `APP_ID_HOME=7` |
| Console | USB-Serial-JTAG (`GPIO18/19`), logs go here |

### Chinese Fonts (Important)
- `radio_font` (16px 4bpp): subsetted to fixed strings; **only enough for Launcher/Settings chrome, cannot render user-entered text**.
- `buddy_font_16` (`main/fonts/buddy_font_16.c`, 16px 1bpp): ~4360 common CJK characters + full-width punctuation + full ASCII; **used for all dynamic text on Home**.
- Regenerated to add `"圳浏"`, full-width punctuation, and ASCII `0x20-0x7E` (replaced in place; 1.3MB source, minimal flash cost).
- **2026-09-12**: Originally lived in `main/apps/codex/`; moved to `main/fonts/` when AI Device was removed (**moved, not deleted** — both Home and Radio depend on it). Declared centrally in `main/fonts/app_fonts.h`.
- Regeneration command if adding glyphs (Node 24 + `npx`):
  ```
  npx -y lv_font_conv@1.5.3 --no-compress --no-prefilter --no-kerning --bpp 1 --size 16 \
    --font managed_components/lvgl__lvgl/scripts/built_in_font/SourceHanSansSC-Normal.otf \
    --range 0x20-0x7e --symbols "<existing symbols + new glyphs>" --format lvgl \
    --lv-font-name buddy_font_16 -o main/fonts/buddy_font_16.c
  ```
  (Copy the existing symbol string from the `Opts` comment at the top of the file and append.)

### Time
- `main/apps/voice/time_sync.{c,h}`: stores timezone in NVS (`tz_hour`, default `+8`), read via `time_sync_tz_hour()`. PC can sync time over BLE/USB.
- **`time_sync_init()` was previously called only by Voice** (`app_voice.cc:211`). Home calls it once too (idempotent NVS read).

### Codex Quota Data Pipeline (Current State, Verified)
- PC `codex-buddy/tools/windows_buddy_controller/background_bridge.py` heartbeat includes `tokens` / `tokens_today` (over BLE).
- Device `buddy_protocol.c` parses → `buddy_state.c` reduces → static `s_codex_state` in `app_codex.cc`.
- `buddy_ui_snapshot_t` holds `tokens` and `tokens_today` (`buddy_types.h`).
- **Missing an external getter**, to be added in `app_codex` (see §5.1).

---

## 2. Overall Design (Low-Memory Strategy)

### Data Flow
```
Phone browser (same Wi-Fi as device)
   │  Open http://<device IP> (while upload mode is active)
   │  ├─ Image: browser crops 64×64 + encodes little-endian RGB565 → POST /api/avatar (8192B raw stream)
   │  ├─ City: browser queries Open-Meteo geocoding for lat/lon
   │  └─ Name/bio/city/lat/lon: POST /api/profile (JSON)
   ▼
Device (Home app)
   ├─ NVS "home_profile": name/signature/city/lat/lon + weather cache wtemp/wcode
   ├─ SPIFFS /storage/avatar.bin: 8192B raw frame (tmp stream write + atomic rename)
   ├─ SNTP ntp.aliyun.com (starts only while Home is active, stops on exit)
   ├─ Weather: GET api.open-meteo.com/v1/forecast?current=temperature_2m,weather_code (every 30 min)
   └─ Codex quota: reads static state from Codex app (mutually exclusive apps, no concurrency)
```

### Memory Rules (Must Be Preserved)
1. **Zero image decoding on device**: resizing/encoding happens in the browser; device only receives fixed 8192B.
2. **All network services on demand**: httpd runs only in upload mode (user-triggered, auto-closes after 10 min); SNTP runs only while Home is active; weather is a single GET with TLS buffers 1024/512.
3. **Clear everything on `stop`**: delete entire UI, join exiting tasks, stop SNTP/upload server (matches `settings.cc` + Codex stop pattern).
4. **Version counters instead of polling**: redraw UI rows only when `home_profile_version()` / `home_weather_version()` changes.
5. **IO outside critical sections**: NVS/SPIFFS writes run outside `portMUX` critical sections (single-core C3 blocks scheduling).
6. Stack budgets: Home task 4096; httpd 6144 (already in code).

---

## 3. Completed Files (Coded, Not Yet Compiled)

| File | Contents |
|---|---|
| `main/apps/app_base.h` | Appended `APP_ID_HOME` (=7, before `APP_ID_COUNT`) |
| `main/apps/codex/buddy_font_16.c` | Regenerated with added glyphs, full-width punctuation, and ASCII |
| `main/apps/home/home_profile.h/.c` | NVS profile R/W (`portMUX` + version counter); lazy SPIFFS mount (format once only if mount fails); avatar tmp streaming write + size check + atomic rename; API: `init/get/version/set_text/has_avatar/read_avatar/write_avatar_chunk`. Limits: name 32B, bio 96B, city 48B, lat/lon 16B (UTF-8 incl. NUL, rejects oversize rather than truncating) |
| `main/apps/home/home_clock.h/.c` | Idempotent SNTP start/stop; `home_clock_valid()` (epoch > 2023); `format_time/date/weekday` (uses `time_sync_tz_hour()`) |
| `main/apps/home/home_weather.h/.c` | Open-Meteo fetch (`esp_http_client` open/read small-response mode, TLS cert bundle); cJSON parse; NVS cache (shows last weather offline); WMO code→short text mapping (all glyphs verified in `buddy_font_16`) |
| `main/apps/home/home_upload.h/.cc` | On-demand httpd (`GET /`, `GET/POST /api/profile`, `POST /api/avatar` 512B chunked stream write); embedded webpage with browser canvas center-crop 64×64 → little-endian RGB565 → fetch upload; Open-Meteo geocoding on phone network; URL from `WifiManager::GetIpAddress()` |

Compile notes to watch for:
- `main/CMakeLists.txt` `REQUIRES` **lacks `esp_http_server`** — must be added for `home_upload`.
- `esp_sntp.h` in `home_clock.c` comes from `lwip` (usually transitive via `esp_wifi`); add `lwip` explicitly if missing.
- `esp_crt_bundle.h` in `home_weather.c` comes from `mbedtls` (already required).
- Verify the degree character glyph exists before rendering temperature (otherwise fall back to `"26C"`).

---

## 4. Upload Mode Interaction (Finalized Design)

- Pressing **OK** on Home enables upload mode: screen shows `http://<IP>`; connect phone on the same Wi-Fi to open config page; auto-closes after 10 min idle, or press OK again to close manually.
- Web save/upload increments device version counter → Home UI **refreshes live** without exiting.

---

## 5. Remaining Work (In Order)

### 5.1 Codex Quota Getter (`app_codex.cc/.h`)
```c
// Append to app_codex.h:
// Returns false if Codex app has not run this session (Home displays "--")
bool codex_app_get_usage(uint64_t *tokens_today, uint64_t *tokens_total);

// Implementation in app_codex.cc:
bool codex_app_get_usage(uint64_t *today, uint64_t *total) {
    static bool s_ready = false;           // set true inside codex_app_start
    if (!s_ready) { if(today)*today=0; if(total)*total=0; return false; }
    buddy_ui_snapshot_t snap;
    buddy_state_snapshot(&s_codex_state, &snap);
    if (today) *today = snap.tokens_today;
    if (total) *total = snap.tokens;
    return true;
}
```
Thread safety: apps are mutually exclusive via registry (Codex stops before Home starts), so snapshot reads have no race.

### 5.2 `app_home.cc` (Core UI, modeled on `settings.cc`)
Create `main/apps/home/app_home.cc` + `app_home.h` (exporting `g_home_app`):

**Static resources**
- `static uint8_t s_avatar_buf[8192];` (static allocation avoids fragmentation)
- `static lv_img_dsc_t s_avatar_dsc = { .header = {.w=64,.h=64,.cf=LV_IMG_CF_TRUE_COLOR}, .data = s_avatar_buf, .data_size = 8192 };`
- `LV_FONT_DECLARE(buddy_font_16);`
- System palette: bg `0x0A0F14` / card `0x121B22` / border `0x22323D` / text `0xF0F4F8` / muted `0x7E92A2` / accent `0xFFB74D`.

**Layout (240×320)**
```
y8    Left: "09/12 Sat" (buddy16)       Right: battery % (montserrat_14, optional)
y40   Avatar 64×64 (24,40); right x100: name y44 (buddy16), bio y72 single-line ellipsis (LV_LABEL_LONG_DOT)
y130  Large clock "12:34" centered (montserrat_20; "--:--" before sync)
y168  Weather line centered (buddy16): "Shanghai Cloudy 26°"; if no city, "Set city for weather"
y210  Codex card 208×34: left "Codex Tokens", right value (≥10k shown as "x.x万")
y252  Status line: URL (montserrat_14) in upload mode; otherwise Wi-Fi/offline hint
y300  Bottom hint (buddy16): "Up:Refresh Down:Details OK:Upload"
```
When no avatar is set: dark-fill `s_avatar_buf` + overlay 2 `lv_obj` shapes for a silhouette (no extra image asset).

**Background task** (`xTaskCreate`, 4096 stack, priority 4, 1s loop)
- Every second: format clock/date via `home_clock_format_*`
- On `home_profile_version()` change: read avatar (`home_profile_read_avatar(s_avatar_buf)`) **without holding LVGL lock**, then lock & invalidate
- On `home_weather_version()` change: refresh weather line
- Weather schedule: first fetch 15s after start, then every 1800s; only if `WifiManager::IsConnected()` (2–8s blocking HTTP acceptable in this task)
- Wi-Fi ready → `home_clock_start()`; disconnect → `home_clock_stop()`
- Auto-call `home_upload_stop()` after 10-minute upload timeout

**Buttons** (`on_key`, `BTN_EVT_CLICK` only; long-press OK owned globally by registry)
- UP: immediately reload avatar/profile + trigger weather refresh
- DOWN: toggle bottom detail row between "Codex today/total" and "weather code + cache time"
- OK: toggle upload mode (`home_upload_start()` / `home_upload_stop()`)

**Lifecycle**
- `init()`: `home_profile_init(); home_weather_init(); time_sync_init();` (idempotent)
- `start()`: build UI → start task
- `stop()`: stop task (atomic flag + wait for handle null) → `home_upload_stop()` → `home_clock_stop()` → delete screen
- `g_home_app`: `.id=APP_ID_HOME, .name="Home", .tag="Wi-Fi", .theme_color=0xFFB74D`

### 5.3 Launcher Registration (`launcher.cc`)
- `extern const passport_app_t g_home_app;` + add to `s_apps[]` (**first**, making it the default carousel card)
- Add `case APP_ID_HOME: return "Home";` in `app_chinese_name()` (glyphs verified in `radio_font`)
- Add geometric house icon in `draw_app_icon()` for `APP_ID_HOME`: 3 roof rects `(16,30,56,8)/(22,22,44,8)/(30,14,28,8)` r2 + body `(20,38,48,32)` r4 + door `(44,48,12,22)` r2 + window `(32,44,8,8)` r4
- `kMaxApps=8`; total is 7 cards, no limit bump needed

### 5.4 CMakeLists (`main/CMakeLists.txt`)
- `SRCS`: append `apps/home/home_profile.c`, `apps/home/home_clock.c`, `apps/home/home_weather.c`, `apps/home/home_upload.cc`, `apps/home/app_home.cc`
- `INCLUDE_DIRS`: append `"apps/home"`
- `REQUIRES`: append `esp_http_server` (and `lwip` if needed)

### 5.5 Boot to Home in `main.cc`
- After `app_registry_init();`, add `app_registry_switch_to(APP_ID_HOME);`
- Optional: map `'6'`/`'7'` in `serial_cmd_task` to `APP_ID_HOME` for debugging

### 5.6 Verification Checklist
1. `idf.py -B build build` (address compile notes from §3 first)
2. Check serial logs after flashing: `home_profile`/`home_clock`/`home_upload` and registry's `"Free heap after app stop"`
3. Functional: placeholder when unconfigured → mobile avatar/profile upload → live refresh → persists across power cycle → date/weather appear on Wi-Fi → Codex quota appears after connecting → long-press OK returns to Launcher and re-enter cleanly (repeat ×10, no heap leak)
4. Stress: drop Wi-Fi or abort upload midway (old avatar intact); SPIFFS formats once on first mount failure then works

---

## 8. Interaction Model Change: Home From "One Card" to "Base Layer" (2026-09-12)

Home originally sat inside Launcher's 7-card carousel. It is now the **base layer, with the app drawer one level below**:

```
        ┌── Home (APP_ID_HOME, base) ──┐
        │   OK short-press ↓           │
        │   App Drawer (Launcher, 6)   │
        └──────────────────────────────┘
   Long-press OK: from any screen (incl. drawer) → back to Home
```

Changes:

| File | Change |
|---|---|
| `app_registry.cc` | Removed `g_home_app` from `s_apps[]` (carousel 7→6 cards) |
| `app_registry.cc` | **Added `APP_ID_HOME` special case in `get_by_id()`** — without it, `switch_to(APP_ID_HOME)` fails to find the instance and shows a black screen |
| `app_registry.cc` | Changed long-press OK guard from `!= APP_ID_LAUNCHER` to `!= APP_ID_HOME`, capturing the drawer too |
| `app_home.cc` | OK short-press → `app_registry_switch_to(APP_ID_LAUNCHER)`; **long-press DOWN** → upload mode toggle |
| `app_home.cc` / `launcher.cc` | Two-line bottom hint documenting the new keys and return gesture |
| `main.cc` | Added serial key `'k'` = long-press DOWN (needed to test upload mode without physical buttons) |

Key rule: follows the project convention of "one key = single-click + long-press only," no double-click.
Home: UP=refresh, DOWN=cycle details, long-press DOWN=upload mode, OK=app drawer.

## 7. Deviations from This Doc

1. **Home task stack is 6144, not 4096.** It runs HTTPS for `home_weather_refresh()`; mbedTLS handshakes risk overflowing 4KB. Can shrink back to 4096 if weather moves to its own task.
2. **`buddy_font_16` wrapped in `extern "C"`.** `buddy_font_16.c` is C with no C++ guard; explicit wrapping avoids linkage mismatches in `app_home.cc`.
3. **Added `spiffs` and `lwip` to `REQUIRES`.** Needed for `esp_spiffs.h` (`home_profile.c`) and `esp_sntp.h` (`home_clock.c`).
4. **Weather and status lines force single-line ellipsis (`LV_LABEL_LONG_DOT`).** City names up to 47 bytes would otherwise wrap onto the Codex card below.
5. **Weather text buffer is 96 bytes** (not 40): worst case 47 (city) + 1 + 15 (phrase) + 6 (temp) would overflow.
6. `home_start()` loads profile and avatar **before** taking the LVGL lock — first SPIFFS mount can take tens of milliseconds.

## 6. Known Risks
- Codex tokens only populate after the PC background bridge connects over BLE; `"--"` otherwise is expected.
- Weather uses HTTPS (full cert bundle enabled); TLS peak takes ~40–60KB heap transiently on C3. Lower `buffer_size` to 512 if tight.
- Open-Meteo reachability from mainland China varies; failures retain the last cached value and retry naturally after 30 minutes (no retry storm).
- The 8192B static avatar buffer lives in `.bss` — if moved to heap, always free and null it on `stop`.

## 9. Home Visual Redesign (2026-09-12)

The first version worked, but read like stacked form rows: arbitrary y coordinates (`8/40/130/168/210/252`), uneven gaps (`32→90→38→42`), and only the Codex card had a background. The redesign established visual focus, unified card language, and clear hierarchy.

### Layout (240×320)

| Section | y range | Contents |
| --- | --- | --- |
| Status bar | 0–28 | Date, Wi-Fi status dot, mini battery (outline + SOC fill bar + %) |
| Identity card | 32–116 | Accent-bordered frame + 64×64 avatar (silhouette fallback), name, bio |
| **Large clock** | 120–192 | 48px HH / colon / MM, 3-part flex centered, colon breathes every second |
| Weather row | 192–216 | City (muted) + phrase (secondary) + temperature (accent 20px) |
| Codex twin cards | 226–282 | "Today" and "Total" 104×56 stat cards |
| Bottom row | 290–312 | 3-state cycle (DOWN): action hint / upload hint / IP + weather code |

### Key Changes

1. **Enabled `CONFIG_LV_FONT_MONTSERRAT_48`** (`sdkconfig.defaults` and `sdkconfig`). Font glyphs (~100KB) live in flash `.rodata` mapped via MMU, **zero SRAM cost** (measured free heap 132KB, only 3KB less than before). `line_height = 52`, so container height 72 prevents clipping.
2. **Grid-aligned layout**: anchored to `kMargin` / `kContentW` constants instead of hardcoded y offsets.
3. **Four text tiers** (`kText` / `kSub` / `kMuted` / `kFaint`); cards use `kCard` fill + 1px subtle `kLine` border.
4. **3-part clock** lets the colon breathe using `text_opa` instead of swapping text — keeps width constant so flex never jitters.
5. **Flex centering** for clock and weather row avoids fragile manual width math across glyph advances.
6. **3-state bottom row** folds upload hint into the cycle, freeing space for stat cards. Upload mode takes priority and refreshes every second (fixing blank `http://` before DHCP completes).
7. **Temperature rendered in `montserrat_20` as `24°`** (`0xB0` degree sign is in Latin-1), sharper than the CJK bitmap glyph.

### Interactions (Unchanged)

UP=refresh, DOWN=cycle bottom row, long-press DOWN=upload mode, OK=app drawer.

### Measurements

- Firmware `0x3010A0` ≈ 3.01MB; 25% of 4MB app partition free.
- Boot → Home 132KB; OK → Drawer 100KB; long-press OK → Home 87KB (matches pre-redesign `135→100→89KB`, no new leak).

## 10. System-Wide Pixel UI Polish (2026-09-13, Built)

Goal: address "solid pixel base, feels static/plain." All additions use **LVGL objects + low-frequency `lv_anim`**, no canvases, no image assets; animations are cleaned up automatically by LVGL when screens are deleted (`lv_obj_destructor` → `lv_anim_delete(obj, NULL)`, checked at `lv_obj.c:614`).

> **Build result** (WSL Ubuntu-24.04 `/opt/esp-idf`; default Ubuntu distro's `ext4.vhdx` was corrupted): firmware `0x2F0AA0` ≈ 3.08MB, **26%** app partition free, zero warnings (`_diag/build_ui_polish2.log`). Remaining checks are on hardware (§10.7).

### 10.1 Day/Night Theme (`ui_pixel.c/.h`)

- `ui_pixel_set_hour_theme(hour)`: night from 19:00–23:59 and 00:00–05:59; `hour<0` (unsynced) stays day; returns true on flip.
- `ui_pixel_theme_apply(scr)`: recolors the most recent screen built with `ui_pixel_background` using a 46-entry registry (`UI_BG_PARTS_MAX 64`).
- Night adjusts only ambient colors: sky `0x0D2144`, grass `0x2A5220`, clouds `0xA9BDD9`; paper cards and ink outlines stay unchanged.
- Added elements: 5 twinkling stars (night), 2 slow-drifting clouds (52s/68s), 2 flowers at grass edges (day, x=2 & x=229), 2×2 firefly cruising the grass below text (night, y=313).
- Wired into Home `create_ui` + 1s tick (for 19:00/06:00 crossings) and Launcher card updates. Other apps inherit the last theme.

### 10.2 Weather Pixel Icons + Spinner (`app_home.cc`)

- WMO code → block-drawn icons (`wicon_*`): clear (`0`), partly cloudy (`1,2`), overcast (`3`), fog (`45,48`), rain (`51-67,80-82`), snow (`71-77,85,86`), thunder (`≥95`) inside a 22×18 area left of the weather card.
- 4-dot spinner rotates once per second during fetch; clears on both success and failure.
- City/phrase fixed at 54/78px with `DOTS` truncation, `pad_left` 28 for the icon.

### 10.3 Other Home Tweaks

- Empty-avatar state uses the system mascot (`ui_pixel_mascot_create`, 38×48 blinking) instead of a gray silhouette.
- Weather row switched from rounded pill (`radius 9`) back to sharp-cornered paper card + hard shadow (`make_panel`); avatar ring `radius 4→0`.
- Added (+1,+1) ink hard shadow under footer white text (`footer_set` updates both labels).

### 10.4 Launcher

- `card_nudge(dir)` animation: card and hard shadow nudge 8px in the switch direction then spring back (70ms+110ms playback); icon hops (`16→11→16`). Pure `lv_anim`.
- Made `s_card_shadow` static for animation; cleared in `launcher_ui_hide`.
- Launcher now includes `apps/home/home_clock.h` (reads system time only, does not start SNTP).

### 10.5 `ui_pixel_hint_pill` Behavior Change

Hint text now renders two labels (ink shadow + white foreground). Launcher/Settings set text once at creation; **any future dynamic updates must update both labels** (noted in function comments).

### 10.6 `buddy_font_16` Upgraded to 2bpp

1bpp aliasing was a major reason text looked plain. Regenerated in place with `--bpp 2` using the same 13KB symbol set (`main/fonts/buddy_font_16.c`: 31k → 47.6k lines, ~+140KB flash). 1bpp backup saved at `/tmp/buddy_font_16_1bpp_backup.c`. If regenerating later from §1, change `--bpp 1` to `--bpp 2`.

⚠️ **Windows `npx` generates `#include "lvgl/lvgl.h"` in the `#else` branch**, which fails to compile because this project does not define `LV_LVGL_H_INCLUDE_SIMPLE`. Change that `#else` include to `#include "lvgl.h"` (WSL `lv_font_conv` emits `lvgl.h` on both branches). Fixed here.

### 10.7 Verification Checklist

1. ✅ `idf.py -B build build` passed, zero warnings (`_diag/build_ui_polish2.log`).
2. Boot Home: blue sky (day) / dark blue + stars + fireflies (night); day when unsynced.
3. Verify spinner rotates during weather fetch and swaps to the right icon.
4. Clear NVS `home_profile` to confirm mascot empty state; upload avatar to confirm override.
5. Rapidly tap UP/DOWN in Launcher: card nudge + icon hop, zero stuck offset.
6. Toggle Home/Launcher ×10 and confirm stable heap (+~2–4KB/screen).
7. Font edges should look noticeably smoother; roll back `/tmp/buddy_font_16_1bpp_backup.c` if 2bpp renders artifacts.

## 11. Green-Phosphor Lock-Screen Home (2026-09-13 Late Night, Built & Flashed)

Inspired by the user's retro terminal reference (green phosphor dot-matrix lock screen), Home switched entirely to **black background + monochrome phosphor green**. Other apps remain unaffected (`ui_pixel` day/night theme kept).

### 11.1 Layout (240×320)

| Region | Position | Contents |
| --- | --- | --- |
| Status bar | y0..24 | 3-bar Wi-Fi (left) + battery % (right), thin phosphor outline |
| Left card | x6 y28 104×180 | 96×120 portrait frame (recessed) + name + bio |
| Clock card | x114 y28 120×50 | Dot-matrix `HH:MM` (5×7 glyph, 4×4 lit dots per pixel, breathing colon) |
| Date card | x114 y82 120×44 | Date / pin icon + city |
| Weather card | x114 y130 120×78 | Monochrome icon + temp / phrase / divider / wind dir & level |
| Banner art | y212..320 full width | 240×108 A8 artwork, hint bar overlapping bottom edge |

### 11.2 Key Implementation Details

- **Artwork = A8 alpha map + `image_recolor` (phosphor green)**. LVGL SW renderer only has a fast "mask + solid color" path for A8 (`lv_draw_sw_img.c:233`); **I1 fails** because SW treats I1 as luminance (`0→black, 1→white`) without consulting the palette (`lv_draw_sw_blend_to_rgb565.c:460`).
- Two built-in banners (city night / mountain lake moonlight) generated procedurally by `tools/gen_band_art.py` using **Bayer ordered dithering** (`main/apps/home/band_art.c`, 25.9KB flash each, zero RAM). High-contrast poster style: solid black silhouettes, bright lamps/moon, ordered halftone sky only (Floyd-Steinberg blurred into noise and was dropped). Re-run the script to edit; do not hand-edit the C file.
- **Long-press UP = switch banner** (city → mountain lake). User-uploaded banner/portrait (96×140 1bpp) saved for next step.
- **Monochrome avatar**: upload stays 64×64 RGB565; device converts via luminance threshold in `convert_avatar_to_a8()` (4KB `.bss`).
- **Wind direction**: added `wind_direction_10m` to Open-Meteo query, NVS key `wdir`, 8-point text via `home_weather_wind_dir_text()`.
- Dot-matrix clock glyphs unchanged (`kDigitGlyphs`); rendering switched from merged blocks to individual lit dots.
- Palette: `kBg 0x03120B` / `kCardBg 0x051910` / `kPhos 0x8CF5A6` / `kPhosDim 0x3F8F5F` / `kPhosBorder 0x2E7C4E`. Home no longer calls the `ui_pixel` day/night theme.
- Firmware `0x2FDA70` ≈ 3.13MB, 25% app partition free (+52KB for two A8 banners).

### 11.3 Portrait Photo Upgrade (2026-09-13 Late Night Round 2, Built & Flashed)

Upgraded portrait from 64×64 square to **96×120 portrait** (filling Home's portrait frame), using **1bpp packed format** (cropped, thresholded, and packed in browser: only 1,440B; old 23KB RGB565 pipeline retired):

- Storage renamed to `portrait.bin` (old `avatar.bin` fails `8192 != 1440` size check cleanly; harmless on SPIFFS).
- Browser: aspect-fill crop to 96×120 → `luma >= 110` threshold → MSB row-packed.
- Device: `expand_portrait_to_a8()` expands to A8 (11.5KB `.bss`) → recolored phosphor green. Total `.bss` roughly matches the old setup (`1.4K + 11.5K ≈ 8K + 4K`).

### 11.4 Next Steps (Not Done)

1. Custom banner upload (240×108 1bpp dithered via the same browser pipeline; device needs ~26KB RAM for A8 expansion or row-by-row streaming render — measure heap headroom first).
2. Large-font display name: render as a 1bpp bitmap strip in the browser to bypass device font limits.
