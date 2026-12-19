# Cardputer ADV Soundboard Studio

[English](README.md) · [日本語](README_JA.md)　 |　 [Web Studio](https://kariagepompadour.github.io/Cardputer-ADV-Soundboard/) · [GitHub Releases](https://github.com/kariagepompadour/Cardputer-ADV-Soundboard/releases)



| **Web Studio v8.0.3 · Firmware v8.0.3 · Wi-Fi + USB edition · Development preview** | <a href="./poster.png"><img src="./poster.png" width="240" alt="Cardputer ADV Soundboard overview"></a> |
|:---|:---:|

## What's new in v8.0.3

The Web Studio reels work without USB. Match the local date, time and UTC offset on both devices to see the same reel positions. Clock drift and rendering can affect timing. Edited artwork appears in the browser. Export the pack and rebuild to update the hardware.

Try your luck is a browser demo. Browser sound and the device chime default to OFF independently. Press **F** in clock settings to toggle the device fanfare. When enabled, it also plays at midnight.

**Three Wi-Fi locations** — Press **1 / 2 / 3** in device settings to choose a slot, **W** to configure it and **X** to delete just that slot. In Studio, connect first and choose **LOCATION**. An existing network occupies slot 1 if NVS is preserved. Auto-sync tries visible saved networks, preferring the last NTP success. It tries another candidate if Wi-Fi or NTP fails. The auto-sync switch applies to all slots.

If visible networks fail, other saved networks are tried too. Damaged slots are skipped. Silent slots retain artwork and key assignments. Re-export any older headers with fewer than 36 slots using this Studio.

In Clock Settings press **R Connect & Sync** to try saved networks automatically, or **1–3 then Enter** to try only that slot. Wi-Fi turns off after sync.

## Play it. Leave it. Watch it.

Turn your M5Stack Cardputer ADV into a pocket soundboard with 36 sounds and animated 16×16 pixel characters. Make a dog bark, set off a siren or draw a two-frame animation for a sound you recorded yourself.

**Set it on your desk when you’re done.** Once you’ve set the time, the Reel Clock appears after 30 seconds of inactivity with playback stopped. The same characters you just played tumble down three reels as the seconds tick by.

When three match, the background changes color and all three characters animate in sync. Look for **MATCH!** between hours, analog dials on the hour (usually **TRIPLE!**) and **JACKPOT!** at noon.

No SD card or Wi-Fi required. Leave the time unset and the soundboard stays on screen.

*A soundboard for the kids. A little nostalgia for the grown-ups.*

<br clear="all">

## Set the Reel Clock

### Sync from your computer

1. Start v8.0.3 on your Cardputer ADV. Connect a USB data cable and close any serial monitor.
2. Open [Web Studio](https://kariagepompadour.github.io/Cardputer-ADV-Soundboard/) in desktop Chrome. Check the date, time and time zone in the **PC time → Cardputer** panel directly below the simulator.
3. Click **Sync Clock via USB** and select the device port. When you see **Synced**, press **Tab** on the Cardputer to check the time.

USB sets the PC time and saves a changed UTC offset. Enable **Auto-sync USB on page load and reconnect** to try again with exactly one permitted matching port. Disconnect other ESP32 boards. Close the tab before flashing. Use the button if permission expires or a reboot does not reconnect USB. Charging alone cannot set the time.

### Configure Wi-Fi in Web Studio over USB

1. Use firmware v8.0.3 and Web Studio v8.0.3. Return to the grid, connect a trusted PC with a USB data cable and close the serial monitor.
2. In desktop Chrome open the included `index.html`. Expand **Wi-Fi setup via USB** under the clock, click **① Connect Cardputer via USB** and select its USB port. Once verified, click **② Scan Wi-Fi**. The Cardputer scans for 2.4 GHz networks.
3. Choose a network or type its SSID (1–32 UTF-8 bytes). Enter the password (8–63 printable ASCII characters) and click **Connect & save**. Credentials are stored on the device after obtaining an IP. Check clock sync separately on the device.
4. **Read settings** displays the saved SSID and Wi-Fi auto-sync state. Toggle **Auto-sync** or use **Forget Wi-Fi**. The USB auto-sync checkbox is independent.

Studio never reads back passwords or writes them to browser storage or JSON. USB messages are not encrypted. Use trusted hardware and pages and decline password-manager prompts as needed.

### Wi-Fi on startup

Press **Tab** (again if the clock opens). Check **Z** for your UTC offset. Use **W** to scan up to 20 network names. Use Up/Down and Enter to select, R to rescan or M to type a 2.4 GHz SSID and confirm with Enter. Press Del to erase one character or hold Fn to reveal the password. Then type the password (8–63 printable ASCII characters) and press Enter. The top-left key cancels. Credentials are saved to NVS after obtaining an IP. Wait for **NTP synced**, then press Enter.

**N** toggles automatic Wi-Fi (default on), **R** retries, **X** forgets credentials. Treat NVS and backups as unencrypted. Forgetting is not a secure erase. Wipe flash before transferring ownership.

Power loss clears the clock. With Wi-Fi auto-sync enabled, saved Wi-Fi starts after about 4.5 seconds even if USB has supplied the time. USB time survives Wi-Fi or NTP failure. Getting an IP alone never changes the clock. Successful NTP sync protects time and offset against USB updates until a sync failure or disabling Wi-Fi auto-sync. The radio turns off after sync. Resync runs every six hours. With no time, failures retry after 5, 15, 60 and then 360 minutes. Manual time pauses automatic Wi-Fi for this session. The clock stays hidden until time is set.

Automatic sync resumes after an interrupted scan or failed network trial once you leave setup. If NTP time is protected and the PC offset differs, Studio displays a warning. Check **Z** in the device settings. After three idle minutes, settings discard unfinished input and return to the clock or grid, except during setup attempts or on save errors.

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

- When **v8.0.3 WiFi-USB** is available in [Releases](https://github.com/kariagepompadour/Cardputer-ADV-Soundboard/releases), download `Soundboard-v8.0.3-WiFi-USB.merged.bin` and `SHA256SUMS.txt` to the same folder. On macOS run `shasum -a 256 -c SHA256SUMS.txt` there and check for `OK`.
- In M5Burner, search for `Cardputer ADV Soundboard Studio`. Check the device and version before selecting **Burn**. The clock is absent from v7.8.
- To keep M5Launcher, prefer a new slot through its WebUI. Allow about 3.38 MiB for the app plus alignment space. Stop if prompted to move or delete other apps or if space is insufficient. Installation through Launcher is unverified for v8.0.3.

### Build in Arduino IDE

**Choose Partition Scheme → Custom** with the included partitions.csv. Huge APP is too small.

Keep these five files directly inside `Cardputer-ADV-Soundboard/`. Install the M5Stack board package and the `M5Cardputer` library, then open the sketch.

| File | Purpose |
|---|---|
| `Cardputer-ADV-Soundboard.ino` | Main sketch, controls and playback |
| `reels.h` | Reel Clock, settings and USB sync |
| `opening.h` | Startup artwork |
| `partitions.csv` | Required partition layout |
| `sound_pack.h` | 36 sounds, sprites and animation timing |

| Arduino IDE | v8.0.3 WiFi-USB |
|---|---|
| Board | `M5Cardputer` |
| Flash Size | `4MB (32Mb)` |
| **Partition Scheme** | **`Custom`** |
| USB CDC On Boot | Enabled |
| USB Mode | Hardware CDC and JTAG |
| M5Cardputer / M5Unified / M5GFX | 1.1.1 / 0.3.1 / 0.3.1 |

**Before flashing** Back up first. Directly flashing the merged image clears the launcher, Wi-Fi credentials, UTC offset and automatic display/sync preferences.

**Web Studio v8.0.3** Clip length is capped at 10 seconds or the space available after replacing the current sound, whichever is shorter. Adjust start and speed, preview the green section and save to the slot. Cut ends fade out over up to 15 ms. Source files and existing JSON files stay intact.

**Sound budget** The included Studio allows 2,700,000 WAV bytes (about 84.3 seconds across 36 slots, 12.8 seconds beyond stock). Save JSON and shorten clips if over budget. Regenerate older headers in this version to enable the guard. Other changes also affect size. Before flashing, export the compiled binary and check the app-only .ino.bin is at most 4,063,232 bytes.

**Input and sync** On the device, backtick and tilde are reserved for Esc and cannot be entered in the SSID or password. USB waits 4 seconds in auto mode or 12 seconds in manual mode. Close Studio before flashing.

App binary 3,541,776 bytes. The actual partition limit is 4,063,232 bytes despite the 16 MB reported by Custom. M5Stack ESP32 3.3.10.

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

[MIT](LICENCE) · Kariage POMPADOUR Entertainment Corporation
