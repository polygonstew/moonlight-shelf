# Moonlight Shelf for PlayStation 4

**Your PC game library, on your PS4, looking like a library.**

Moonlight Shelf streams games from a PC running [Sunshine](https://github.com/LizardByte/Sunshine) to a jailbroken PS4, with a menu built around box art.

![Library screen](docs/screenshots/library.png)

<sub>Rendered by the app's own UI code on a PC (`tools/preview/run.sh`) with made-up box art.</sub>

> **Status: early.** It builds, and the library logic is unit-tested, but this release has not yet been verified on a console. Bug reports are welcome.

## What Shelf adds

- **Big box art** for the focused game, with its title, play count and running state
- **Favorites** (▢), marked with a star and kept in their own tab
- **Recently played** tab, newest first
- **Sorting** (L3): PC order, A-Z, or most played
- Remembered per PC, stored on the console
- The Shelf layout is the default; the classic crossbar is still in Settings

## What it inherits

Up to 4 controllers, rumble and light bar, motion and touchpad input, mouse and keyboard, HEVC and 4K on PS4 Pro, automatic PC discovery, and manual DDNS hosts. That work is by [natko (Moonlight MP)](https://github.com/natkokrasevac/moonlight-mp-ps4) and [Four Letter Workshop (Moonlight DX)](https://fourletterworkshop.com/projects/moonlight_dx_for_playstation_4), on top of [moonlight-common-c](https://github.com/moonlight-stream/moonlight-common-c).

Shelf installs alongside Moonlight MP (title ID `MLSH00001`) and imports its pairings on first launch.

## Installation

1. Download the latest `moonlight-shelf-ps4_*.pkg` from [Releases](https://github.com/polygonstew/moonlight-shelf/releases).
2. Copy the `.pkg` file to the root of a USB flash drive formatted as **FAT32** or **exFAT**.
3. Plug the drive into your PS4 and install via the **GoldHEN Package Installer**.
   *(Alternatively, upload via FTP to `/data/pkg/` on your console).*

---

## Building from Source

### Using Docker (Recommended for Windows, macOS, Linux)

A preconfigured Docker builder environment is included so you don't need to manually configure the PS4 cross-compilation toolchain.

**Windows (PowerShell):**
```powershell
.\build-docker.ps1
```

**Manual Docker command:**
```bash
# Build the builder image (one time)
docker build -t moonlight-ps4-builder -f Dockerfile.builder .

# Compile and package the PKG
docker run --rm -v "${PWD}:/workspace" -w /workspace moonlight-ps4-builder make all
```

### Native Toolchain (macOS / Linux)

Prerequisites:
- [OpenOrbis Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) v0.5.4 (`$OO_PS4_TOOLCHAIN`)
- [OpenGNM](https://github.com/OpenOrbis/opengnm) installed into the toolchain sysroot
- Clang 18+, LLD, CMake >= 3.18

```bash
git clone --recursive https://github.com/polygonstew/moonlight-shelf.git
cd moonlight-shelf
make
```

---

## Controls

### Navigation & Menus

| Action | Control |
|---|---|
| **Navigate UI** | D-Pad / Left Stick |
| **Select / Enter** | ✕ Cross (or ○ Circle based on console setting) |
| **Back / Cancel** | ○ Circle (or ✕ Cross based on console setting) |
| **Favorite / unfavorite** | ▢ Square (game library) |
| **All / Favorites / Recent** | L1 / R1 |
| **Change sort** | L3 |
| **Open Settings Overlay** | Options (in menus) |
| **Open Help & Shortcuts** | Touchpad Click (in menus) |
| **Toggle Hostname / IP** | ▢ Square (in Add Host modal) |

### In-Stream Controls (Normal Gamepad Mode)

| Action | Control |
|---|---|
| **Game Pause / Start** | Options |
| **Select / View / Back** | Touchpad Click (Left half) |
| **Native DualShock 4 Touchpad Button** | Touchpad Click (Right half) |
| **Host PS / Guide Button / Steam Overlay** | `L1 + R1 + Options` |
| **Exit Stream to Menu** | Hold `Options + L3` for 1 sec (any controller) |
| **Toggle Mouse Emulation Mode** | `Options + Touchpad Click` (Player 1) |

### Mouse Emulation Controls (when Mouse Mode is ON)

| Action | Control |
|---|---|
| **Move Cursor** | 1 finger drag on Touchpad or Left Stick |
| **Left Click** | 1-finger Touchpad click or ✕ Cross |
| **Right Click** | 2-finger Touchpad click or ○ Circle |
| **Middle Click** | R3 (Right stick click) |
| **Scroll (Vertical & Horizontal)** | Drag 2 fingers on Touchpad |
| **Accelerate Cursor** | Hold R2 while moving |

---

## Development

```bash
g++ -std=c++17 -Isrc tests/library_test.cpp src/moonlight/GameLibrary.cpp -o /tmp/t && /tmp/t
tools/preview/run.sh   # re-render the screenshots
```

## Credits & license

Shelf is a fork of [Moonlight MP](https://github.com/natkokrasevac/moonlight-mp-ps4) by natko, itself based on Moonlight DX by Four Letter Workshop. Released under the [GNU GPL v3](LICENSE). Not affiliated with the Moonlight project or Sony.
