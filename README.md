<div align="center">

[![English](https://img.shields.io/badge/Language-English-00d2ff?style=for-the-badge)](README.md)
[![日本語](https://img.shields.io/badge/言語-日本語-ff6b2b?style=for-the-badge)](README_JA.md)
[![Web Studio](https://img.shields.io/badge/Launch-Web_Soundboard_Studio-16e056?style=for-the-badge)](https://kariagepompadour.github.io/Cardputer-ADV-Soundboard/)
[![Download firmware](https://img.shields.io/badge/Download-Firmware_v7.8-007ACC?style=for-the-badge)](https://github.com/kariagepompadour/Cardputer-ADV-Soundboard/releases/tag/v7.8)
[![Install via M5Burner](https://img.shields.io/badge/M5Burner-Install-ff6b2b?style=for-the-badge)](#m5burner)


# 🎛️ Cardputer ADV Soundboard

**A kid-friendly 36-key soundboard & 16×16 pixel-art animation player for M5Stack Cardputer ADV — complete with a browser-based audio trimmer & pixel-art studio.**

</div>

---

<a href="./poster.png"><img src="./poster.png" align="right" width="34%" alt="Cardputer ADV Soundboard overview"></a>

## ✨ Features

* **36-Key Staggered Hardware Layout (`1–0`, `A–Z`):** Matches the exact 4-row staggered keyboard geometry of the M5Cardputer ADV (`A` sits directly under `W`, `Z` sits directly under `S`) with intuitive 2D arrow navigation and 16×16 IDLE pixel-art thumbnails in the Web Studio.
* **36 Built-in Sounds & 2-Frame Animations:** Includes emergency vehicles, trains, animals, musical instruments, buzzers, and 8-bit retro SFX ready out of the box. Sprites stay calm in their `IDLE` pose while browsing and animate cleanly while sound plays.
* **Press again to play.** Press T to select it, then tap T again to play the sound and animation. Holding the key does not repeat playback.
* **Icon grid and expanded view** — Press Esc to switch. After three seconds of inactivity, the grid returns to the selected icon.
* **Zero-Setup Web Studio (`index.html`):** Trim WAV/MP3 files, adjust speed/pitch and gain, draw 16×16 2-frame sprites (IDLE & PLAYING), undo mistakes (`↩ Undo`), save `.json` projects, and export ready-to-compile `sound_pack.h` files right in your browser.

<br clear="all">

---

## 🚀 Getting started with v7.8

**For the first Arduino IDE build, put all three files directly inside the `Cardputer-ADV-Soundboard/` folder.** To update sounds or sprites later, replace only `sound_pack.h`, then rebuild and upload.

| File | Purpose |
| --- | --- |
| `Cardputer-ADV-Soundboard.ino` | Main sketch to open in Arduino IDE. Handles keys, display and playback. |
| `opening.h` | Startup artwork. The original PNG is optional. |
| `sound_pack.h` | Audio, key assignments, names, two sprite frames and animation timing. The default pack contains 36 sounds. |

After upload, everything runs from internal flash. No SD card or computer connection is required.

### Download from GitHub Releases

Save both files from **Assets** on the [v7.8 release page](https://github.com/kariagepompadour/Cardputer-ADV-Soundboard/releases/tag/v7.8) in the same folder.

- `Cardputer-ADV-Soundboard-v7.8.merged.bin` — 4 MiB merged image for Cardputer ADV with the startup screen and 36 sounds
- `SHA256SUMS.txt` — SHA-256 checksum for the image

On macOS, run `shasum -a 256 -c SHA256SUMS.txt` in that folder and check for `OK`. Flash this merged image at `0x0`. Back up any existing launcher, firmware and settings first. Flashing the full image overwrites them.

<a id="m5burner"></a>

### A. Install with M5Burner

A prebuilt M5Burner release needs none of the three source files.

1. Search M5Burner for `Cardputer ADV Soundboard` and check the device and version.
2. Connect your Cardputer ADV via USB-C, select the port and click **Burn**. If the release is unavailable, use option B.

### B. Upload with Arduino IDE

To use the default 36 sounds, prepare the three files above and skip to step 4.

1. **Edit in the Web Studio:**
   Open the [Web Soundboard Studio](https://kariagepompadour.github.io/Cardputer-ADV-Soundboard/) (or open `index.html` locally in Chrome/Edge/Safari).
   * Click a key to select it. Click the selected key to play it.
   * Drop a `.wav` or `.mp3` file, trim the start/end, adjust pitch/gain, and click **`⚡ Save Audio to Current Slot`**.
   * Draw your 16×16 **IDLE** and **PLAYING** frames (or pick from the 36 built-in presets).
2. **Export `sound_pack.h`:**
   Click **`⬇ Export sound_pack.h`** in the top toolbar to download `sound_pack.h`.
3. **Update the sound pack**
   Save the export as `sound_pack.h` in the folder above. Keep the sketch and `opening.h` unchanged.
4. **Select `Huge APP` Partition & Upload via Arduino IDE:**
   * Open `Cardputer-ADV-Soundboard/Cardputer-ADV-Soundboard.ino` in **Arduino IDE**.
   * Select board **`M5Cardputer`** (ESP32S3) and install the **`M5Cardputer`** library via Library Manager if not already installed.
   * Go to **Tools → Partition Scheme** and select **`Huge APP (3MB No OTA/1MB SPIFFS)`** for the default 36 sounds. Longer clips may exceed the available space.
   * Click **Upload** to flash your custom soundboard onto the device.

> **⚠️ Important File Difference (`.json` vs `sound_pack.h`):**
> * **`Save (.json)`** saves your editable project so you can reload it later in the Web Studio (`Open (.json)`). **Do not put `.json` in the Arduino folder.**
> * **`Export sound_pack.h`** generates the C header file containing 16 kHz mono PCM audio and sprite arrays required by Arduino IDE to build the firmware.

---

## 🎮 Hardware Controls (Cardputer ADV)

At **PRESS ANY KEY TO START**, press and release any keyboard key. The first press opens the icon grid silently. Move with the cursor keys and press the selected letter or number, Enter, or Space to play. After three seconds without input, the selected icon expands silently. Esc toggles between the grid and the expanded view.

| Key / Shortcut | Action |
| :--- | :--- |
| **`1`–`0`**, **`A`–`Z`** | Select a different slot or restart playback if already selected |
| **`◀` / `▶`** (or `,` / `/`) | Previous / Next sound slot |
| **`▲` / `▼`** (or `;` / `.`) | Move Up / Down across the 4 physical keyboard rows |
| **`SPACE`** or **`OK ↵`** (`ENTER`) | Play selected sound & trigger 2-frame animation |
| **`+` / `-`** | Volume Up / Down (5 levels) |
| **`Fn` + `-`** | Toggle display language (**English** ↔ **Japanese Romaji**) |
| **Esc** | Switch between the grid and the selected icon |

---

## 📦 Building a merged image for M5Burner

1. Open the sketch with all three files in the same folder. Select **M5Cardputer** and **Huge APP (3MB No OTA/1MB SPIFFS)** under Partition Scheme.
2. Choose **Sketch → Export Compiled Binary** in Arduino IDE.
3. Locate `Cardputer-ADV-Soundboard.ino.merged.bin` in the build output and configure M5Burner to flash this merged image at `0x0`. Never flash the application-only `.ino.bin` at `0x0`.

The startup screen reads the sound count from `TOTAL_SOUNDS` in `sound_pack.h` and the release number from `FW_VERSION` in the sketch. Version changes require no artwork edits.

---

## 📄 License

MIT License — Developed by **KARIAGEPOMPADOUR**.
