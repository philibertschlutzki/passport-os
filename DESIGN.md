---
name: Passport OS shared UI
description: Record of the approved 2026-10-05 full-device visual redesign for the 240×320 LVGL display
colors:
  travel-bg: "#181B1C"
  travel-surface: "#202526"
  travel-surface-alt: "#303738"
  travel-border: "#59605D"
  travel-text: "#EEE7D6"
  travel-text-dim: "#B3B2A5"
  travel-accent: "#DDB36C"
  travel-danger: "#F09B87"
  travel-on-accent: "#181B1C"
  travel-success: "#9DB89A"
  classic-bg: "#03120B"
  classic-surface: "#091E14"
  classic-surface-alt: "#122E20"
  classic-border: "#37694B"
  classic-text: "#A8EDBB"
  classic-text-dim: "#80AF90"
  classic-accent: "#8CF5A6"
  classic-danger: "#FF9585"
  classic-on-accent: "#03120B"
  classic-success: "#8CF5A6"
  classic-warning: "#F2CA6D"
  travel-warning: "#DDB36C"
  playful-bg: "#F5F7F6"
  playful-surface: "#E8EFEC"
  playful-surface-alt: "#D7E9E1"
  playful-border: "#7B8885"
  playful-text: "#252D30"
  playful-text-dim: "#56635F"
  playful-accent: "#A5315B"
  playful-danger: "#AE302E"
  playful-on-accent: "#FFFFFF"
  playful-success: "#286B59"
  playful-warning: "#805710"
  playful-secondary: "#28648B"
  playful-tertiary: "#A64B29"
  neon-bg: "#0A0B10"
  neon-surface: "#17151F"
  neon-surface-alt: "#252B32"
  neon-border: "#596373"
  neon-text: "#F4F4F6"
  neon-text-dim: "#A4AFC0"
  neon-accent: "#38E8E1"
  neon-danger: "#FF747D"
  neon-on-accent: "#10131A"
  neon-success: "#AAEE6D"
  neon-warning: "#FFD45A"
  neon-secondary: "#FF78CA"
  neon-tertiary: "#FFB75E"
typography:
  body:
    fontFamily: "Source Han Sans SC"
    fontSize: "16px"
    lineHeight: "20px"
    letterSpacing: "0px"
  title:
    fontFamily: "Source Han Sans SC"
    fontSize: "20px"
    lineHeight: "24px"
  numeric-label:
    fontFamily: "Montserrat"
    fontSize: "14px"
  numeric-display:
    fontFamily: "Montserrat"
    fontSize: "32px"
rounded:
  pixel: "0px"
spacing:
  panel-inset: "7px"
components:
  travel-top-bar:
    backgroundColor: "{colors.travel-surface}"
    rounded: "{rounded.pixel}"
    width: "240px"
    height: "26px"
  travel-panel:
    backgroundColor: "{colors.travel-surface}"
    rounded: "{rounded.pixel}"
    padding: "{spacing.panel-inset}"
---

# Design System: Passport OS shared UI

## Overview

This revision implements the visual redesign based on an on-device review and a 13-page interactive preview. The user explicitly requested keeping the original home screen layout while removing its outer boxes; other pages follow the page-by-page plan. Implementation stays within the boundaries of the existing physical buttons, real device state, audio, and game logic.

The shared layout retains Travel Instrument and Classic Green, and adds "Pixel White" (renamed from "Colorful Pixel" in rc.25): a neutral light canvas with soft gray-green surfaces, paired with berry red, lake blue, orange, and mint green functional accents. The home screen uses a dark-scene variant in the same hue family. rc.26 adds the high-saturation multicolor dark theme "Neon Black". All four themes share layout, fonts, and images. At runtime, code should use the `UI_*` semantic roles, `ui_theme_color()`, and `ui_theme_color_on_dark()` as the source of truth; the values above record the existing palettes and must not be used to bypass the theme API.

**Key Characteristics:**
- Fixed small screen; text, status, and physical button hints take priority.
- Square geometry and flat color blocks; shared components do not rely on shadows for hierarchy.
- Individual apps may use local scene colors; these do not automatically become system-wide palette tokens.

## Colors

### Primary

`travel-accent` / `classic-accent` map to `UI_ACCENT`, used to emphasize state, titles, or actions; inverted text on top uses `UI_ON_ACCENT`. `UI_SUCCESS` and `UI_DANGER` are existing status roles; in Classic Green, success and accent share the same value.

### Neutral

All four themes maintain separate roles for background, surface, selected surface, border, primary text, and secondary text. The default theme is Classic Green. Waiting states use `UI_WARNING` accompanied by text. Values come from `ui_pixel.c::s_palettes`, and roles come from `ui_palette.h`.

### Pixel White

This is an additional theme and does not replace the original two themes. rc.24 replaced the previously large bright-yellow general surfaces with soft gray-green, used light mint for secondary tracks, and shifted the background to a neutral light tone without the previous blue-purple cast. Berry red is used for selected actions and the primary accent; lake blue for stopwatch and voice-related icons; orange for radio and its icon; and green for success and corresponding app icons. Primary and secondary text use neutral dark gray; the battery frame and network signal on the app selector also use body text color. Color is concentrated on content and state, while dividers and the top bar are desaturated; no decorative objects, fonts, or bitmaps are added.

The home screen's A8 portrait and night-scene assets store bright areas as opaque pixels, so a dark background is required to preserve their original contrast. The colorful home screen uses `#181B1C` dark background, `#F1EEE6` portrait, `#8DDFC5` backdrop art, `#86C9FF` clock, `#FFAD78` temperature, and `#F58FAA` weather phrase. Starting in rc.24, the top bar matches the dark page background, body text is `#E9EDEB`, secondary text is `#AFBDB7`, and dividers are `#53605D`; signal and battery frames use light colors, and battery fill shifts according to the dark-scene success, warning, and danger colors. Dark-scene roles are maintained centrally in `ui_pixel.c::s_playful_dark` and read via `ui_theme_color_on_dark()`, while original themes still return their original palettes from that API. The portrait and night-scene source images, layout, and uploaded data remain unchanged.

`UI_SECONDARY` / `UI_TERTIARY` are two supplementary accent roles; both Classic Green and Travel Instrument map them back to the primary accent. In the light theme, `UI_INK` is dark ink, distinct from the white `UI_ON_ACCENT` text used on selected items. Status colors retain their meanings for success, warning, and danger. Dark game scenes continue to use their own light instructions and flagpole colors rather than directly inheriting the light theme's dark body text.

The Settings page cycles through Classic Green → Travel Instrument → Pixel White → Neon Black. Pixel White remains `UI_THEME_PLAYFUL` internally; NVS values 0, 1, and 2 keep their original meanings, Neon Black is 3, and factory reset still restores Classic Green.

### Neon Black

A standalone dark theme added in rc.26. The near-black canvas extends across both the home screen and top bar, keeping the light portrait's original bright-area mask; the clock is electric cyan, the night scene is neon pink, temperature is amber, and the weather phrase is lime green. App icons use functional colors with dual-tone details, and the stopwatch's primary digits use neon pink. System-wide body text uses neutral white and cool gray.

Starting in rc.27, shared top-bar and bottom dividers use a uniform 1px continuous cool-gray line (`UI_BORDER`), removing the electric-cyan and neon-pink short segments that looked broken. The top-bar divider spans the full width of the screen, while the bottom divider retains 12px content margins on both sides. Staggered short strokes remain outside app icons, and the Settings selection bar cuts 6px stepped corners at the top-left and bottom-right. Icon and selection-bar rendering reuse the existing objects' draw callbacks without adding persistent animations, framebuffers, images, or fonts. The three existing themes retain their original colors, layouts, and rendering output. `ui_theme_is_multicolor()` applies only to the supplementary colors and app icons of the two colorful themes; Pixel White's dedicated dark-scene and dark-ink mappings remain independent.

### Daylight / Quiet Night

Two soft themes (`UI_THEME_DAY` = 5, `UI_THEME_NIGHT` = 6, `ui_theme_is_soft()`); the numbering, visuals, and defaults of the original five themes remain unchanged. The home screen uses a "business card" layout: a rounded portrait next to a two-line clock matching the portrait's height; name and signature on the left, date and weekday on the right; weather below. When the signature fits on one line, the weather area has two side-by-side blocks: the left block holds the weather icon, temperature, and "City Weather"; the right block holds three rows for humidity, wind, and PM2.5 with 22px row spacing, labels left-aligned, values right-aligned, and PM2.5 rounded to an integer. If city and weather do not fit on one line, they rotate every 4 seconds. When the signature wraps to two lines, weather merges into a single compact card that rotates readings every 4 seconds. When data is stale, hours-ago text replaces the weather phrase, and humidity and wind display `--`. The app drawer is a 3×3 grid, with the top bar showing the full name of the selected app. Other pages currently use solid rounded styling in the same palette (sharing shape rules with Obsidian Studio via `ui_theme_is_studio()`).

In these two themes, Xiaozhi is an orb (`apps/xiaozhi/orb_art.c`, generated by `tools/gen_soft_assets.py`, shared between day and night). The orb itself is static; `face::draw_orb()` draws only the white facial features, and expression changes redraw only the changed region. Idle, listening, thinking, and replies of up to two lines display the large orb with status text below, and text or the 13-segment volume meter inside a card. Longer replies switch to chat bubbles—user on the right, Xiaozhi on the left—with the orb shrunk into the status row. Page skeletons use `ui_soft_page()` and `ui_soft_footer()`, with no top-bar background fill or divider line. Switching themes by voice across the old/new theme groups rebuilds the page and restores the conversation. Legacy themes continue to use the original robot.

Backgrounds are interpolated by `ui_soft_fill.c` over a 31×41 color-point grid with ordered dithering, written directly into the 12-line display buffer without allocating a full-screen buffer. Color points and weather icons are generated by `tools/gen_soft_assets.py`. The brightness of Quiet Night's bottom glow is constrained by the text contrast floor in `tests/test_ui_soft.c`. Home screen time uses DM Serif Display (60px digit height), with hours in body text color and minutes in the accent color `ui_soft_accent_color()`; temperature uses Outfit 300; app icons use Phosphor Fill (licenses in `third_party/`).

## Typography

Chinese body text uses `buddy_font_16` and shared titles use `ui_font_20`; both are LVGL font subsets of Source Han Sans SC. The line heights above come from the actual font structures. They are not webfonts loadable directly in a browser. Default body letter spacing uses `UI_LS_BODY`; the shared title plate separately uses `UI_LS_TITLE` (1px). Sound Jump overlay panels do not call title plate and do not inherit that letter spacing.

Numeric labels use Montserrat 14px. The stopwatch's primary digits use 32px, shrinking to Montserrat 20px when the hour field widens. Do not extrapolate a full system-wide type scale from these app-specific usages. Any changes to Chinese copy must be checked against glyph coverage in the corresponding font subset.

## Layout

Shared components are positioned for a 240×320 screen, with a 26px-tall top bar. The battery percentage occupies x=160–201 and the icon occupies x=206–232; all other top-bar content ends by x=155, leaving at least a 4px gap. The app-selector clock uses a centered slot at x=92 with a width of 56px, aligned to screen center x=120. Top-bar text is vertically centered inside the 25px region above the divider via `ui_pixel_status_text_align()` based on font line height, and battery text aligns with the vertical center of the battery icon. Shared title plates and footers have a content width of 216px with 12px horizontal margins; stopwatch body content uses 16px margins on both sides. These are existing coexisting conventions rather than an abstracted uniform spacing grid or responsive breakpoint system.

The shared footer has two lines: primary action and secondary navigation. Sound Jump inherits this information order, positioned to match its scene height; its 189px playfield, progress, and charge bar are app-specific layout details documented in `docs/sound-jump.md`.

## Elevation & Depth

Inspected shared background, top-bar, panel, and stopwatch components establish hierarchy through surface color, thin borders, and whitespace, with no explicit shadow styles. Sound Jump uses geometric layering inside its scene to depict floating-island thickness; this is not registered as a general elevation token.

## Shapes

Shared `block()`, backgrounds, and panels use zero border radius. Standard panels in Classic Green default to a 1px border, while Travel Instrument defaults to no border; callers may explicitly override this. The title plate has a full border in Classic Green and a bottom-only border in Travel Instrument. Do not treat borderless styling as a global ban.

## Components

- **Top bar:** `ui_pixel_top_bar()` uses surface color and a 1px bottom border to hold the app name and status indicators.
- **Panel:** `ui_pixel_panel_create()` uses the caller-supplied semantic surface color and shared inset padding; when selected and enabled, `ui_pixel_set_selected()` switches to the brighter surface and accent border.
- **Home screen:** Portrait, name, and signature on the left; clock, date, and weather on the right; original pixel art area preserved at the bottom. Outer frame and portrait inner frame are removed; long names/signatures truncate to one line, and weather descriptions get wider space. Do not move the portrait or profile into a new full-width layout.
- **App selector:** No large card or icon box; the center displays the current icon and name, neighboring app names peek above and below, and only a single position number is shown with no small subtitle text.
- **Button hints:** Tool pages place a bottom divider at 272px, the primary action at 276px, and the back hint at 298px. The voice page explicitly labels holding Up to speak and pressing Down for Enter. Hints refer to physical buttons, not touch controls.
- **Voice and Xiaozhi:** Voice body text is fixed to "AI语音输入" and updates with real connection status, recording state, and duration; when the audio channel is not ready, it displays the CABLE Output / CABLE Input selection path. Wi-Fi signal reflects actual station connection and RSSI, displayed separately from PC forwarder connection status. Xiaozhi uses the shared top bar and two-line button hints, centers idle prompts, and left-aligns conversation text while scrolling to the latest reply; the status row and body text have no outer frame, and Up/Down only adjust volume.
- **Radio and stopwatch:** Radio retains its dial scale and real audio level bars, with volume shown as brief feedback; the stopwatch emphasizes the main time, steps down hundredths of a second, and hides placeholder rows when no laps are recorded.
- **Games:** Sound Jump enlarges the Claude character on the ready screen while keeping gameplay collision bounds unchanged. The dog game auto-starts on entry and emphasizes score and retry on failure; Tetris preserves the full 20-row board while minimizing tutorial text and secondary stats.
- **Battery and signal:** Shared implementations use geometric blocks. Battery percentage is fixed single-line right-aligned with room for `100%`; levels 0–15 use danger, 16–35 use warning, 36–100 use success, and unknown displays `--`. Zero and unknown battery show no fill; do not decorate apps with fake measurements.
- **Settings focus:** The active row on the Settings page uses the accent fill with `UI_ON_ACCENT` text; the pending row for factory reset uses the danger color. Before confirmation, it states "Press OK again" ("再次确定" in the Chinese UI), and Up/Down cancels.
- **Interaction motion:** The app selector uses a 140ms, 6px vertical icon bounce while text stays still; Settings focus uses a 140ms background fade-in. Rapid inputs cancel the previous animation on the same object without stacking back-and-forth or looping animations.
- **Transitions:** Keep the previous screen visible until the target page is ready to display; do not add "Returning", "Opening", blank transition screens, or full-screen fade-outs.
- **Idle pages:** Battery, signal, and connection-dot colors update only when values change; the radio level bar retains 20Hz update opportunities, while clock and sleep-timer labels update at 1Hz.
- **Local game scenes:** Sound Jump reuses the background, top bar, panel, and fonts, while its character, platforms, notes, and trails are drawn with LVGL geometry. Fixed scene colors do not change with the system theme; this is an app boundary, not a new shared theme rule.

## Do's and Don'ts

### Do:
- **Do** read theme colors through the existing UI semantic roles, and preserve the differences across the three original themes.
- **Do** verify text coverage, truncation, and button hints in actual 240×320 rendering.
- **Do** keep game scene composition, colors, and animations scoped to their app documentation.

### Don't:
- **Don't** promote local stopwatch or game dimensions into system-wide layout rules.
- **Don't** treat font subsets as complete fonts capable of rendering arbitrary Chinese characters.
- **Don't** describe synthetic fixture renders as real-device interaction, microphone experience, or display verification.
