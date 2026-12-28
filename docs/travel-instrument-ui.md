# Passport: travel instrument UI

Base: main `d19caf6439bfa64441d458927a83fccc67526634`. The previous functional fixes remain in place. The device now keeps both refined visual directions as selectable themes.

## Dual Themes

- **Classic Green Phosphor**: Restores the previous near-black green background, phosphor green text, and more pronounced terminal borders.
- **Retro Travel Instrument**: Charcoal black, warm white, and amber, using more open title and content typography.
- Both themes share all pages, fonts, images, and display buffers, storing only two 10-color palettes and one active theme value. "Appearance Theme" in Settings switches immediately, persists the choice to NVS across reboots, and factory reset restores Travel Instrument.
- The user has verified the Travel Instrument build on real hardware and reported no runtime or display issues. Classic Green Phosphor and the new switching flow still need to be re-verified on hardware with the final firmware.

## Visual Rules

- Charcoal `#181B1C` for background, warm white `#EEE7D6` for body text, and amber `#DDB36C` for focus, gauges, and key information. Gray-beige is used for secondary text, and soft green is reserved strictly for success states.
- Titles use open typography with a single bottom rule; descriptions, subtitles, and dialog body text do not use closed boxes. Input fields, risk warnings, and actual game playfields retain necessary borders.
- Chinese body text mainly uses the existing 16px font, while page titles keep the existing 20px subset; English and numbers use the existing Montserrat 14/20px fonts. No new font files are introduced; the dot-matrix clock is the sole large-gauge exception. Existing Chinese subsets are not forcibly merged yet to avoid missing glyphs or adding a full font.
- Body letter-spacing is 0; title letter-spacing is 1px. Long Xiaozhi replies use 4px line spacing and 12px paragraph spacing so pixel text does not crowd together. Fixed-width names and app subtitles use ellipsis truncation.

## Page Sync

| Scope | Implementation |
| --- | --- |
| Boot | `PASSPORT OS / TRAVEL INSTRUMENT`, keeping the bounded title reveal |
| Home | Passport identity tag, photo profile, dot-matrix clock; profile area switched to a bottom divider line, smaller temperature font, travel artwork in amber; removed duplicate text shadow |
| Drawer | `PASSPORT / TOOLS` catalog, open icons and titles, unboxed English subtitles, thin page-number ticks; removed eight corner-bracket objects |
| Settings | 16px list body text, left-side selection marker, unified title and action hint |
| AI Voice (all states) | Open title, unboxed content panel, descriptions unified at 16px; removed boxes from ready/send instructions while keeping emphasis on risks and primary actions |
| Xiaozhi | Unboxed status line, divider above body text, wider reading area, increased line and paragraph spacing |
| Radio and settings/provisioning subpages | Unified palette, keeping tuning scale and amber needle; removed generic panel boxes, clock returned to secondary size, body text reuses Chinese 16px font |
| Both games | Synced system palette and hints, thin top/bottom rules on result screens, keeping functional game-object colors; volume track and fill remain distinct |
| Mobile profile/provisioning & success pages | Matching palette, open titles and cards, inputs and buttons keep interactive borders; uses device-local fonts with no web fonts |

## Resource Constraints and Verification

No new font bitmaps, image assets, full-screen offscreen buffers, or persistent background animations were added. Home removed one duplicate label and added one identity label; the drawer deleted eight decorative objects and added one catalog label. Other pages reuse existing widgets, mainly changing styles and layout. The number of persistent page objects did not grow due to decoration; strings and style properties can still alter memory slightly, so object counts cannot be converted directly into measured heap savings.

Dual-theme commit `b5dd137fba4754c16c9d9a63dd1a8ab29243c323` passed full ESP-IDF 5.5.3 compilation, image merge, and partition protection verification. The app is 3,038,992 bytes, an increase of 1,008 bytes over the single Travel Instrument version; the 4 MiB app partition still has ~28% free. The two palettes themselves occupy 80 bytes of read-only data, plus one active theme state value and one NVS key. Screen buffers, hardware pins, and the partition table are unchanged.

See [GitHub Actions 34987914612](https://github.com/manchunx7-bit/passport-os/actions/runs/34987914612) for the build and firmware artifacts.

Host regression tests passed. Real-hardware acceptance still requires: checking 240×320 page by page for long names/SSIDs/mixed CJK-Latin text, all voice states and long replies, and readability at minimum brightness; switching across all apps in a loop while recording minimum free heap and largest contiguous block. Without hardware measurements, do not claim peak RAM, power consumption, or rendering across all pages is verified.
