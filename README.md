<p align="center"><img src="docs/logo.png" alt="Alice 3D" width="420"></p>

<p align="center"><b>A 3D platformer tech demo for Game Boy Advance</b><br>
Version 0.1 · a homebrew by GBA Revive Project</p>

> **This is a tech demo, not a finished game.** It contains a single test level, made to try out the 3D engine and the controls. Free and not for sale. Not affiliated with or endorsed by Nintendo. All trademarks belong to their respective owners.

<p align="center">
<img src="docs/titolo.png" width="400" alt="Title screen">
<img src="docs/prato.png" width="400" alt="Alice jumping in the meadow">
</p>

## Features

- Textured polygonal 3D world, with perspective-correct textures
- One open test level to explore freely
- Alice, a 3D model pre-rendered in 32 directions
- Free camera that follows the player and avoids walls
- Double jump, wall jump, long jump, spin, crawling, ledge climbing and swimming
- 4 golden keys and 8 red rubies to find
- A cannon, a rotating bridge and warp pads
- Animated 3D title screen
- Music and sound effects
- Two graphics settings: Fast and Detailed

In-game text is in Italian.

## The test level

### Meadow
The starting point, with a warp pad and a wooden bridge over the river.

<img src="docs/prato.png" width="400" alt="The meadow"> <img src="docs/ponte.png" width="400" alt="The wooden bridge">

### Castle
A walled courtyard with a keep in the middle. A spiral ramp climbs around it, up to the tower.

<img src="docs/castello.png" width="400" alt="The castle"> <img src="docs/torre.png" width="400" alt="The top of the tower">

### River and waterfall
Water surrounds the castle. Alice can swim, and beaches lead back to dry land.

<img src="docs/cascata.png" width="400" alt="Swimming by the waterfall">

### Fort and floating island
Past the rotating bridge there is a fort with a cannon: the only way to reach the floating island.

<img src="docs/forte.png" width="400" alt="The cannon in the fort"> <img src="docs/isola.png" width="400" alt="The floating island">

### Spiral hill
A path winds around the hill, up to the flag.

<img src="docs/collina.png" width="400" alt="View from the spiral hill"> <img src="docs/chiave.png" width="400" alt="A golden key on the hilltop">

## Goals

Find the **4 golden keys**:

| Key | Where |
|---|---|
| 1 | At the top of the castle tower |
| 2 | At the top of the spiral hill |
| 3 | On the floating island |
| 4 | Appears south of the castle once you have all 8 red rubies |

The pause screen shows the keys you already have. Progress is not saved: it resets when you power off the console (or close the emulator).

<img src="docs/pausa.png" width="400" alt="Pause screen">

## Controls

| GBA | Action | Default key in mGBA |
|---|---|---|
| D-pad | Move / aim the cannon | Arrow keys |
| L / R | Turn the camera | A / S |
| A | Jump / swim stroke / fire the cannon | X |
| A in the air | Double jump | X |
| A against a wall, in the air | Wall jump | X |
| B | Crouch and crawl / enter or leave the cannon | Z |
| B in the air | Spin | Z |
| B + A while running | Long jump | Z + X |
| START | Pause | Enter |
| SELECT | Fast / Detailed graphics | Backspace |
| L + R + A, while paused | Restart | A + S + X |

## How to play

1. Download `alice3d.gba` from the [Releases](../../releases) page, or build it yourself (see below).
2. Install [**mGBA**](https://mgba.io/downloads.html), the recommended emulator (Windows, macOS, Linux).
3. In mGBA choose **File → Load ROM** and open `alice3d.gba`.

The demo has only been tested in an emulator. It is not verified on original hardware: the ROM header does not contain the Nintendo logo required by the BIOS.

## Known limitations

- One test level only: no enemies, no bosses, no save.
- The frame rate changes with the scene, from about 6 to 26 fps in mGBA. The wooden bridge is one of the slowest spots.

## Building from source

Graphics and audio are already converted (`data/` and `src/splashdata.c`), so you only need the compiler and Python.

### Linux (Ubuntu or Debian) and Windows with WSL

```sh
sudo apt update
sudo apt install git clang lld llvm python3 python3-numpy python3-scipy
git clone https://github.com/slumpolo76/alice-3d.git
cd alice-3d
sh build.sh
```

The result is `alice3d.gba` in the project folder. On Windows, install WSL by running `wsl --install` in PowerShell, then run the commands above in the Ubuntu terminal.

### macOS (untested)

```sh
brew install llvm lld python numpy scipy
export PATH="$(brew --prefix llvm)/bin:$(brew --prefix lld)/bin:$PATH"
git clone https://github.com/slumpolo76/alice-3d.git
cd alice-3d
sh build.sh
```

## Project layout

| Folder or file | Contents |
|---|---|
| `src/` | Game code in C and ARM assembly: `render.c` is the 3D engine, `game.c` the rules and physics |
| `data/` | Graphics, title animation and music converted for the GBA |
| `tools/` | Level (`level.py`), 3D models of Alice (`alice.c`, `face.c`), graphics/audio conversion and test tools |
| `docs/` | Logo and screenshots used on this page |
| `build.sh` | Builds the ROM |

The original art sheets and the MP3 music are not part of the repository. The conversion scripts (`art.py`, `intro.py`, `music.py`, `splash.py`) need them, so don't run them without those files: `build.sh` uses the converted data. Code comments are in Italian.

## Credits and license

- **Project:** GBA Revive Project
- **Graphics and music:** created with Google Gemini
- **Code and 3D models:** developed with the help of Claude (Anthropic)

The **source code** is released under the [MIT license](LICENSE). The license does **not** cover graphics, audio, logo or screenshots (`src/splashdata.c`, `data/`, `docs/`) and grants no rights over third-party trademarks.
