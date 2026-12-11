# BASEBALL 9 — Linux Edition

A native **Linux fan port** of the mobile baseball game **BASEBALL 9** by
[Playus Soft](https://playussoft.com/), written from scratch in **C++17 + SDL2**.
It runs the original game's **sprites, UI panels, fonts, textures, music and
sound effects** extracted from the APK, re-arranged into a keyboard + mouse
desktop experience.

> **Personal, educational, non-commercial project.** This is not affiliated
> with, endorsed by, or supported by Playus Soft. The original game, artwork,
> UI, fonts and audio remain the property of Playus Soft. No APK is distributed
> and nothing here is sold. If you enjoy the original game, support the authors.

![Title screen](docs/screenshot-title.png)
![Gameplay](docs/screenshot-game.png)

## Features

- **Exhibition** mode: 3-inning game, you bat in the top half and pitch in the
  bottom half, with balls, strikes, outs, walks, base runners and scoring.
- **Home Run Derby**: 10 swings, chase the fences.
- **Original assets**: pose sprites, team logos, HUD panels, scoreboard,
  strike zone, cursors, baseball texture and the original Roboto UI font.
- **Original audio**: lobby/opening/home-run/win/lose/inning-change/pause BGM
  plus throwing, swing, hit, catch, miss, crowd and UI sound effects, decoded
  from WAV and OGG with `stb_vorbis`.
- **Keyboard + mouse**, resizable window, `F11` fullscreen, clean
  aspect-preserving scaling at a 1280×720 logical resolution.
- Settings for music, sound effects and fullscreen; pause and game-over menus.

## Controls

| Action | Batting | Pitching |
| --- | --- | --- |
| Aim | Mouse / Arrow keys | Mouse / Arrow keys |
| Swing / throw | `Space` or left click | `Space` or left click |
| Power swing | `Shift`+`Space` or right click | — |
| Pitch type | — | `1` `2` `3` `4` |
| Pause | `P` / `Esc` | `P` / `Esc` |
| Fullscreen | `F11` | `F11` |

## Download / run

Prebuilt binaries are attached to the
[Releases](https://github.com/vDaiki-dev/baseball9-linux/releases) page:

- `BASEBALL-9-Linux-x86_64.AppImage` — `chmod +x` and run. Bundles SDL2.
- `BASEBALL-9-Linux-x86_64.tar.gz` — extract and run `./baseball9`.
- `BASEBALL-9-Windows-x86_64.zip` — built by CI with MSYS2/MinGW (SDL2 DLLs
  included).

The game looks for assets through `BASEBALL9_ASSETS`, next to the executable,
`../share/baseball9/assets`, or `./assets`.

## Build from source

Requirements: a C++17 compiler, `make`, and SDL2 development headers.

```bash
# Debian / Ubuntu
sudo apt install build-essential libsdl2-dev

make -j2
./build/baseball9
```

Headless check:

```bash
make selftest
# assets 13/13 font=1 audio=19
# SELFTEST OK
```

CMake is also supported:

```bash
cmake -B build-cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-cmake -j2
```

### Package (AppImage + tar.gz)

```bash
make appimage
# dist/BASEBALL-9-Linux-x86_64.AppImage
# dist/BASEBALL-9-Linux-x86_64.tar.gz
```

## Project layout

```
src/common.h    SDL2 wrapper, asset loader (stb_image), TTF atlas
                (stb_truetype), WAV/OGG mixer (stb_vorbis)
src/game.h      App state machine, menus, team select, input, screens
src/play.h      Batting, pitching, field, HUD, pause, game over
src/main.cpp    SDL init, asset-root discovery, --selftest, --screenshot
assets/         original APK assets (sprites, UI, font, audio, stadium art)
third_party/    stb single-file public-domain libraries
scripts/        Linux packaging (AppImage + tar.gz)
.github/        CI: Linux and Windows builds, release publishing
docs/           GitHub Pages landing page and screenshots
```

## CI / releases

`.github/workflows/release.yml` builds on every `v*` tag:

- **Linux** — `make`, headless self-test, AppImage + portable tar.gz.
- **Windows** — MSYS2/MinGW `make`, zip with binary, assets and DLLs.
- **Android is intentionally not built or released.**

## Credits and licensing

- Original game, art, UI, fonts and audio: **Playus Soft**. All rights reserved.
- Port source code: **MIT** (see `LICENSE`).
- Bundled libraries: `stb_image`, `stb_truetype`, `stb_image_write`,
  `stb_vorbis` (public domain / MIT), SDL2 (zlib license).
- This fan port is distributed free of charge for personal and educational use.
