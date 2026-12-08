<div align="center">

# SNES3D


https://github.com/user-attachments/assets/08ac65c2-d46a-4e91-8ca4-f7e4e25c5108


**Super Nintendo games in 3D, rebuilt in real time while you play.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![raylib](https://img.shields.io/badge/raylib-5.5-black)
![Snes9x](https://img.shields.io/badge/core-Snes9x-d62828)
![Platforms](https://img.shields.io/badge/Linux%20%7C%20macOS%20%7C%20Windows-444)

</div>

SNES3D runs a ROM with the **Snes9x** core, watches what the PPU does (tiles, layers, sprites, OAM) and builds a 3D scene from it: floors, walls, objects, player and enemies. The original game keeps running as the source of truth while the 3D view updates alongside it.

```
 ROM --> Snes9x --> PPU probe --> reconstruction --> 3D scene
                        |         (tiles, sprites,     (chunked meshes,
                        |          world map)           camera, particles)
                        +--> original view + debug inspector
```

## Features

- **Three views**: original, 3D or split screen.
- **First-person camera** from the player's eyes, with view-relative movement.
- **Free camera** for inspection (experimental) to fly around the scene.
- **Per-game profiles** in editable `.ini` files: how tiles and sprites are classified, heights, FOV, speed...
- **Automatic profile selection** from the ROM header title.
- **Inspector**: ROM header, tiles, OAM, layers and entities; left click to inspect, right click to assign the player.
- **Directional lighting, fog and particles** for fire and smoke.
- Gamepad support, ROM hot reload and frame stepping.

## Included profiles

| Profile | Game |
|---|---|
| `generic` | Generic top-down (starting point) |
| `zelda` | The Legend of Zelda: A Link to the Past |
| `smash_tv` | Smash T.V. |
| `the_firemen` | The Firemen |

## Requirements

You need `git`, `make` and a C++17 compiler. **Nothing else to download**: the `Makefile` clones raylib, raygui and Snes9x (pinned versions) into `third_party/` the first time.

| System | What to install |
|---|---|
| Linux | `g++`, `make`, `git` and X11/OpenGL headers (`libx11-dev`, `libgl1-mesa-dev`, `libxrandr-dev`, `libxinerama-dev`, `libxcursor-dev`, `libxi-dev`) |
| macOS | Xcode Command Line Tools (`xcode-select --install`) |
| Windows | MSYS2/MinGW-w64, or WSL (builds an `.exe` automatically) |

## Build

```bash
git clone https://github.com/YOUR_USERNAME/snes3d.git
cd snes3d
make
```

Useful variables:

```bash
make OPT=-O3            # optimization
make TARGET=windows     # cross-compile to .exe with MinGW
make clean
```

## Run

SNES3D **does not include any ROM**. You need your own legal copy of the game (`.sfc` or `.smc`).

```bash
./snes3d path/to/your_game.sfc
```

You can also drag the ROM onto the window. On Windows, the **Open ROM** button opens a file picker.

> Run the binary from the repository root: profiles are looked up in the `profiles/` folder next to the executable.

## Controls

| Action | Keyboard | Gamepad |
|---|---|---|
| D-pad | Arrow keys (or WASD in the 3D view) | D-pad |
| B / A / Y / X | `Z` / `X` / `C` / `V` | Face down / right / left / up |
| L / R | `Q` / `E` | L1 / R1 |
| Start / Select | `Enter` / `Backspace` | Start / Select |
| Look | Mouse | |

| Key | Function |
|---|---|
| `F1` / `F2` / `F3` | Original / 3D / split view |
| `F4` | Debug panel |
| `F5` | Reload ROM and profile |
| `F6` | Pause |
| `Tab` | Free camera |
| `Esc` | Settings / release mouse |

In free camera: `WASD` moves, `Space`/`Ctrl` goes up and down, `Shift` speeds up and `T` teleports to the player.

## Creating a profile for another game

Create `profiles/my_game/profile.ini`. The profile is picked when `title_contains` appears in the ROM header title; if none match, `generic` is used.

```ini
name = My game
title_contains = MYGAME
reference_layer = 2

tile = 2 * * * floor
tile = 1 * * 1 wall
tile = 1 * * 0 object

sprite = * 7 player
sprite = * 6 enemy solo

pixels_per_unit = 16
wall_height = 24
object_height = 8
```

| Rule | Format |
|---|---|
| `tile` | `layer tiles palette priority class` |
| `sprite` | `tiles palette role [solo]` |

- `tiles` accepts the wildcard `*`, numbers, ranges (`236-237`) and hexadecimal (`0x10C-0x10D`).
- Tile classes: `empty`, `floor`, `wall`, `object`. Sprite roles: `player`, `enemy`, `prop`, `ignore`.
- Rules are evaluated in order: the first match wins.
- Numeric parameters: `pixels_per_unit`, `wall_height`, `object_height`, `fov`, `eye_height`, `move_speed`, `max_step`, `tile_interval`, `min_opacity`...

Press `F5` to reload the profile without restarting. The debug panel (`F4`) and the inspector show the tile, palette and priority of everything on screen.

## Project structure

```
src/
├── app/             main loop and shortcuts
├── emulator/        Snes9x core wrapper
├── s9x/             PPU probe
├── inspector/       ROM header, tiles, OAM
├── reconstruction/  world map, entities, sprites, scene
├── renderer/        chunked meshes, camera, shaders, particles
├── graphics/        window and textures
├── input/           keyboard and gamepad -> SNES joypad
├── profile/         profile loading and selection
└── ui/              toolbar, settings, debug panels
profiles/            one .ini per game
```

## Legal

- This repository **contains no ROMs or third-party copyrighted material**, and the `.gitignore` excludes the common ROM extensions. Only use copies you have the right to use.
- Not affiliated with Nintendo.
- Dependencies are downloaded at build time and keep their own licenses; check the [Snes9x](https://github.com/libretro/snes9x) license in particular, which restricts commercial use.

## Credits

[Snes9x](https://github.com/libretro/snes9x) | [raylib](https://github.com/raysan5/raylib) | [raygui](https://github.com/raysan5/raygui)
