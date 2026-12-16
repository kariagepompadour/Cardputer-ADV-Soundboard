# Cardputer ADV Soundboard Studio

[English](README.md) · [日本語](README_JA.md)　 |　 [Web Studio](https://kariagepompadour.github.io/Cardputer-ADV-Soundboard/) · [GitHub Releases](https://github.com/kariagepompadour/Cardputer-ADV-Soundboard/releases)

**Web Studio v7.9h-M · Firmware v7.9h-M · USB edition · Development preview**

<a href="./poster.png"><img src="./poster.png" align="right" width="34%" alt="Cardputer ADV Soundboard overview"></a>

## Play it. Leave it. Watch it.

Turn your M5Stack Cardputer ADV into a pocket soundboard with 36 sounds and animated 16×16 pixel characters. Make a dog bark, set off a siren or draw a two-frame animation for a sound you recorded yourself.

**Set it on your desk when you’re done.** Once you’ve set the time, the silent Reel Clock appears after 30 seconds of inactivity with playback stopped. The same characters you just played tumble down three reels as the seconds tick by.

When three match, the background changes color and all three characters animate in sync. Look for **MATCH!** between hours, **TRIPLE!** on the hour and **JACKPOT!** at noon.

No SD card or Wi-Fi required. Leave the time unset and the soundboard stays on screen.

*A soundboard for the kids. A little nostalgia for the grown-ups.*

<br clear="all">

## Set the Reel Clock

### Sync from your computer

1. Start v7.9h-M on your Cardputer ADV. Connect a USB data cable and close any serial monitor.
2. Open [Web Studio](https://kariagepompadour.github.io/Cardputer-ADV-Soundboard/) in desktop Chrome. Check the date, time and time zone in the **PC time → Cardputer** panel directly below the simulator.
3. Click **Sync Clock via USB** and select the device port. When you see **Synced**, press **Tab** on the Cardputer to check the time.

Sync sends the computer’s date, time and current UTC offset. Your sounds and artwork stay intact. Unplugging is fine while the device stays powered. **Set the time again after restarting.** The open tab attempts to resync when the same port reconnects. Charging alone won’t set the clock. Close the tab before flashing.

### Set it on the device

1. Press **Tab** from the soundboard. If the clock appears, press **Tab** again for settings.
2. The default offset is `UTC+09:00`. To change it, press **Z** first, adjust with **− / +** in 15-minute steps and press **Enter** to save. Daylight saving changes are manual.
3. Press **M** and enter 12 digits in 24-hour format, `YYYYMMDDHHMM`. For example, `202612171159` means December 17, 2026 at 11:59. Press **Enter** to start at 00 seconds.

In settings, **A** toggles automatic display. Once the time is set, **Enter** opens the clock and **Esc** returns to the soundboard. To see the noon animation quickly, set the time to 11:59 and wait one minute.

## 🎮 Hardware Controls (Cardputer ADV)

Press and release any key at startup to open the grid silently. Browse with the arrows, then press Enter or Space to enlarge and play.

- **Time set and Auto clock ON** — The grid stays open without expanding. Either view goes directly to the clock after 30 seconds of inactivity. Playback delays the transition.
- **Time unset or Auto clock OFF** — After three idle seconds, the grid silently expands the selected character. The clock does not open automatically.

| Key / Shortcut | Action |
| :--- | :--- |
| **1–0, A–Z** | From the grid, enlarge silently even if highlighted. Tap the same key again to play or restart. A different key switches silently. |
| **`◀` / `▶`** (or `,` / `/`) | Previous / Next sound slot |
| **`▲` / `▼`** (or `;` / `.`) | Move Up / Down across the 4 physical keyboard rows |
| **`SPACE`** or **`OK ↵`** (`ENTER`) | Play selected sound & trigger 2-frame animation |
| **`+` / `-`** | Volume Up / Down (5 levels) |
| **`Fn` + `-`** | Toggle display language (**English** ↔ **Japanese Romaji**) |
| **Esc** | Return to the grid or stay there |
| **Tab** | Stop playback and open the clock, or settings if unset. From the clock, open settings. |
| Wake from clock | Arrows open the grid and move one step. Letters and numbers enlarge that character. Enter or Space enlarges the previous selection. Esc opens the grid. |

Tab and Esc play the same soft cue as the cursor when they change screens. Automatic transitions stay silent. The two README links beside the Web Studio version open in new tabs.

## Installation

> **Back up your device before flashing.** Writing the merged image directly at `0x0` overwrites the first 4 MiB, including the launcher and default NVS settings. Other apps may become inaccessible. Clock sync alone requires no flashing.

### Use a prebuilt image

- When **v7.9h-M USB** is available in [Releases](https://github.com/kariagepompadour/Cardputer-ADV-Soundboard/releases), download `Soundboard-v7.9h-M-USB.merged.bin` and `SHA256SUMS.txt` to the same folder. On macOS run `shasum -a 256 -c SHA256SUMS.txt` there and check for `OK`.
- In M5Burner, search for `Cardputer ADV Soundboard Studio`. Check the device and version before selecting **Burn**. The clock is absent from v7.8.
- To keep M5Launcher, prefer a new slot through its WebUI. Allow about 2.82 MiB for the app plus alignment space. Stop if prompted to move or delete other apps or if space is insufficient. Installation through Launcher is unverified for v7.9h-M.

### Build in Arduino IDE

**Choose Huge APP under Tools → Partition Scheme.** The default partition is too small for the 36 sounds and causes `text section exceeds available space in board`.

Keep these four files directly inside `Cardputer-ADV-Soundboard/`. Install the M5Stack board package and the `M5Cardputer` library, then open the sketch.

| File | Purpose |
|---|---|
| `Cardputer-ADV-Soundboard.ino` | Main sketch, controls and playback |
| `reels.h` | Reel Clock, settings and USB sync |
| `opening.h` | Startup artwork |
| `sound_pack.h` | 36 sounds, sprites and animation timing |

| Arduino IDE | v7.9h-M USB |
|---|---|
| Board | `M5Cardputer` |
| Flash Size | `4MB (32Mb)` |
| **Partition Scheme** | **`Huge APP (3MB No OTA/1MB SPIFFS)`** |
| USB CDC On Boot | Enabled |

The M5Stack ESP32 3.3.10 build used 2,956,507 of 3,145,728 bytes. Longer clips may exceed this limit. Check the settings and choose **Upload** for direct installation.

## Make your own sounds and sprites

1. **Edit in the Web Studio:**
   Open the [Web Soundboard Studio](https://kariagepompadour.github.io/Cardputer-ADV-Soundboard/) (or open `index.html` locally in Chrome/Edge/Safari).
   * Click a key to select it. Click the selected key to play it.
   * Drop a `.wav` or `.mp3` file, trim the start/end, adjust pitch/gain, and click **`⚡ Save Audio to Current Slot`**.
   * Draw your 16×16 **IDLE** and **PLAYING** frames (or pick from the 36 built-in presets).
2. **Export `sound_pack.h`:**
   Click **`⬇ Export sound_pack.h`** in the top toolbar to download `sound_pack.h`.
3. Replace only `sound_pack.h` in the sketch folder. Rebuild and upload to use your edits on the device. USB clock sync transfers no sounds or sprites.

**Keep editable sets as JSON.** Save a set of 36 slots with **Save (.json)** and restore it with **Open (.json)**. Try keeping separate animal and instrument sets. Export JSON before switching between a local copy and GitHub Pages.

## Build a distribution image

Use **Sketch → Export Compiled Binary** in Arduino IDE. The merged file ends in `.ino.merged.bin`. Never write the app-only `.ino.bin` at `0x0`.

## License

[MIT](LICENCE) · KARIAGEPOMPADOUR
