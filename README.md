<p align="center"><img src="docs/banner.png" alt="Moonlight Shelf" width="100%"></p>

<p align="center"><b>Your PC game library on your PS4, as a shelf of box art.</b></p>

Moonlight Shelf streams games from a PC running [Sunshine](https://github.com/LizardByte/Sunshine) or [Apollo](https://github.com/ClassicOldSong/Apollo) to a jailbroken PS4 (GoldHEN). It keeps the streaming engine of Moonlight MP and replaces everything you look at: the library, the PC picker, the menus, the art and the error messages.

![The library](docs/screenshots/library.png)

| Game menu (△) | When something goes wrong |
|---|---|
| ![Game menu](docs/screenshots/menu.png) | ![Plain-words notice](docs/screenshots/notice.png) |
| **Your PCs** | **Games with no box art** |
| ![PC picker](docs/screenshots/hosts.png) | ![Fallback art](docs/screenshots/fallback.png) |

<sub>Screenshots are drawn by the app's own UI code on a PC (`tools/preview/run.sh`). The covers are made from screenshots of free and open source games; see <a href="docs/screenshots/CREDITS.md">credits</a>.</sub>

## What you get

- **Box art first.** Covers come straight from your PC's Sunshine/Apollo apps. The focused game is shown large, with its play count and whether it's running. Games without art get a drawn cover instead of a blank tile.
- **A game menu on △**: Play or Resume, add to Favorites, Quit the game on the PC.
- **Favorites, Recent and sorting.** L1/R1 switch between All, Favorites and Recent. L3 sorts by PC order, A-Z or most played. It's all remembered per PC on the console.
- **Errors in plain words.** If the PC refuses, Shelf says what the PC said and what to change. That covers Apollo permissions, a PC with no screen to capture, and lost pairings.
- **A new look**: an 80s moonset built from the Moonlight logo, with Fira Sans throughout. All of the art is drawn by code in [`tools/art`](tools/art/make_art.py).
- Everything Moonlight MP does: up to 4 controllers, rumble and light bar, motion and touchpad, mouse and keyboard, HEVC and 4K on PS4 Pro, automatic PC discovery, and hosts added by address or DDNS.

> **Status:** 2.00 is new. The streaming engine has been used on a real PS4 with Apollo, but the rebuilt menus have only been tested on a PC so far. Bug reports are welcome.

## Install

1. Download `moonlight-shelf-ps4_*.pkg` from [Releases](https://github.com/polygonstew/moonlight-shelf/releases).
2. Copy it to a FAT32 or exFAT USB drive, or send it by FTP to `/data/pkg/` on the console.
3. Install it with the **GoldHEN Package Installer**.

Shelf installs alongside Moonlight MP (title ID `MLSH00001`) and imports its pairings on first launch.

## If a game won't start

| Shelf says | Do this |
|---|---|
| *"… won't let this PS4 start games"* (Permission denied) | Apollo gives full rights only to the first device paired. Open `https://<pc-ip>:47990`, find this PS4 in the client list, and turn on **Launch apps** and **Quit apps**. |
| *"… started, but the picture never arrived"* | The PC has no screen to capture. Turn its monitor on, plug in an HDMI dummy plug, or use Apollo's virtual display. Also check that the PC firewall allows Sunshine/Apollo. |
| *"… doesn't recognize this PS4 anymore"* | The pairing was removed on the PC. In **Your PCs**, press △ on the PC to remove it, then pair again. |

Launch and stream logs are kept on the console at `/data/moonlight-shelf/stream.log`.

## Controls

| In the menus | |
|---|---|
| Move | D-pad / left stick |
| Play, connect | ✕ (or ○, following the console setting) |
| Back | ○ (or ✕) |
| Game menu | △ |
| Favorite | ▢ |
| All / Favorites / Recent | L1 / R1 |
| Sort | L3 |
| Add a PC by address | ▢ (in Your PCs) |
| Settings / Help | Options / touchpad click |

| While streaming | |
|---|---|
| Back to the menu | Hold Options + L3 for one second |
| PC's Guide / Steam overlay | L1 + R1 + Options |
| Select / View | Left half of the touchpad |
| Mouse mode on or off | Options + touchpad click (player 1) |

In mouse mode, the touchpad or left stick moves the cursor, ✕ left-clicks, ○ right-clicks, R3 middle-clicks, two fingers scroll, and R2 speeds up the cursor.

## Build

```bash
git clone --recursive https://github.com/polygonstew/moonlight-shelf.git
cd moonlight-shelf
docker build -t moonlight-ps4-builder -f Dockerfile.builder .
docker run --rm -v "$PWD:/workspace" -w /workspace moonlight-ps4-builder make all
```

On Windows, `.\build-docker.ps1` does the same. To build natively you need the [OpenOrbis toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) 0.5.4 with [OpenGNM](https://github.com/OpenOrbis/opengnm), Clang 18+, LLD and CMake 3.18+. Then run `make`.

### Working on the UI

| | |
|---|---|
| `tests/library_test.cpp` | favorites, recents and sorting |
| `tests/shelf_ui_test.cpp` | drives the menus like a controller: tabs, game menu, notices |
| `tools/preview/run.sh` | renders the real screens on a PC into `docs/screenshots/` |
| `tools/art/make_art.py` | redraws the icon, PS4 home backdrop, boot screen, background and banner |
| `tools/covers/make_covers.py` | rebuilds the sample covers from Wikimedia Commons |

The menus are in `src/ui/ShelfRenderer.cpp` (games), `src/ui/HostGridRenderer.cpp` (PCs) and `src/ui/ShelfDraw.cpp` (shared drawing). The controller logic is in `src/ui/UiManager.cpp`.

## Credits and license

Shelf is a fork of [Moonlight MP](https://github.com/natkokrasevac/moonlight-mp-ps4) by natko, which builds on [Moonlight DX](https://fourletterworkshop.com/projects/moonlight_dx_for_playstation_4) by Four Letter Workshop and [moonlight-common-c](https://github.com/moonlight-stream/moonlight-common-c). The font is [Fira Sans](https://github.com/mozilla/Fira) (SIL Open Font License). Licensed under the [GNU GPL v3](LICENSE). Not affiliated with the Moonlight project, LizardByte or Sony.
