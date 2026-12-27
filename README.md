<p align="center"><img src="docs/logo.png" alt="POP! Around the World" width="420"></p>

<p align="center"><b>A bubble-popping arcade game for Game Boy Advance</b><br>
Version 0.5 · a homebrew by GBA Revive Project</p>

> **Unofficial fan game, free and not for sale.** A tribute to Pang (also known as Buster Bros.), with its own code, graphics, levels and music. Not affiliated with or endorsed by Mitchell Corporation, Capcom or Nintendo. All trademarks belong to their respective owners.

<p align="center">
<img src="docs/titolo.png" width="400" alt="Title screen">
<img src="docs/asia.png" width="400" alt="Popping bubbles at Angkor Wat">
</p>

## Features

- 50 levels in 17 famous places, across 5 continents
- 4 bubble sizes: every hit splits a bubble in two, and the smaller it is, the faster it moves
- 4 weapons: harpoon, double harpoon, sticky hook and machine gun
- Power-ups: stopwatch, hourglass, shield, dynamite and star
- Combos of up to ×8, food, gems and flying bonuses
- Ladders, platforms and breakable crystals, with hidden 1-Ups
- 5-letter passwords to restart from each continent
- 3D animated intro
- **Stunning 3D ending**, with its own music
  <details>
  <summary>Spoiler: how to watch it</summary>

  Clear all 50 levels, or choose **PASSWORD** in the menu and enter **SPLAT**.
  </details>
- Two music tracks and sound effects
- HOW TO PLAY and INFO screens

## World tour

### Asia · levels 1-18
Mt. Fuji, Mt. Keirin, Emerald Temple, Angkor Wat, Taj Mahal and Petra.

<img src="docs/asia.png" width="400" alt="Asia, Angkor Wat">

### Africa · levels 19-21
The Giza Pyramids.

<img src="docs/africa.png" width="400" alt="Africa, the Giza Pyramids">

### Europe · levels 22-39
Acropolis, Colosseum, Eiffel Tower, Big Ben, Brandenburg Gate and Sagrada Familia.

<img src="docs/europe.png" width="400" alt="Europe, the Colosseum">

### Americas · levels 40-47
Chichen Itza, Machu Picchu and the Statue of Liberty.

<img src="docs/americas.png" width="400" alt="Americas, the Statue of Liberty">

### Oceania · levels 48-50
Sydney Opera House.

<img src="docs/oceania.png" width="400" alt="Oceania, the Sydney Opera House">

## 3D ending
After level 50, the journey closes with a 3D animated scene. You can also watch it with the password **SPLAT**.

<img src="docs/ending-1.png" width="400" alt="3D ending, flying over the Giza Pyramids and the Taj Mahal"> <img src="docs/ending-2.png" width="400" alt="3D ending, the final scene">

## Rules

Pop every bubble before the time runs out. Touching a bubble or running out of time costs a life. You start with 3 lives.

### Power-ups
| Item | Effect |
|---|---|
| Double harpoon | Two shots at a time |
| Sticky hook | Stays attached to the ceiling and to platforms |
| Machine gun | Rapid fire |
| Stopwatch | Stops the bubbles for 5 seconds |
| Hourglass | Halves the speed of the bubbles for 7 seconds |
| Shield | Absorbs one hit |
| Dynamite | Splits all bubbles down to the smallest size |
| Star | 8 seconds of invincibility: bubbles pop on contact |

### Score
| Action | Points |
|---|---|
| Bubbles, from largest to smallest | 50, 100, 150, 200 |
| Same size in a row | ×2, ×4, then ×8 |
| Crystal | 500 |
| Food | From 500, worth more in every new place; half if you shoot it |
| Flying bonuses | Bird 2,000, cash 5,000, astronaut 10,000 |
| Time left | 100 per second |

Extra lives come at **20,000** and **100,000** points, and from hidden 1-Ups.

## Passwords

A new password appears each time you reach another continent. Choose **PASSWORD** in the menu to restart from there, with 3 lives and a score of zero.

| Password | Destination |
|---|---|
| **STEPS** | Africa, level 19 |
| **PASTA** | Europe, level 22 |
| **STATE** | Americas, level 40 |
| **LEAPS** | Oceania, level 48 |
| **SPLAT** | The 3D ending |

Change a letter with ↑ ↓, move with ← →, confirm with **START** (**B** goes back).

## Controls

| GBA | Action | Default key in mGBA |
|---|---|---|
| ← → | Run | Arrow keys |
| ↑ ↓ | Climb ladders; ↓ on the ground ducks | Arrow keys |
| A or B | Shoot | X or Z |
| L or R | Slide | A or S |
| START | Pause | Enter |

A or START also skips the opening logo, the intro and the ending.

## How to play

1. Download `pop_world.gba` from the [Releases](../../releases) page, or build it yourself (see below).
2. Install [**mGBA**](https://mgba.io/downloads.html), the recommended emulator (Windows, macOS, Linux).
3. In mGBA choose **File → Load ROM** and open `pop_world.gba`.

The game has only been tested in an emulator. It is not verified on original hardware: the ROM header does not contain the Nintendo logo required by the BIOS.

## Building from source

Graphics and audio are already converted (`data/` and `src/splashdata.c`), so you only need the compiler and Python.

### Linux (Ubuntu or Debian) and Windows with WSL

```sh
sudo apt update
sudo apt install git clang lld llvm python3
git clone https://github.com/slumpolo76/pop-world.git
cd pop-world
sh build.sh
```

The result is `pop_world.gba` in the project folder. On Windows, install WSL by running `wsl --install` in PowerShell, then run the commands above in the Ubuntu terminal.

### macOS (untested)

```sh
brew install llvm lld python
export PATH="$(brew --prefix llvm)/bin:$(brew --prefix lld)/bin:$PATH"
git clone https://github.com/slumpolo76/pop-world.git
cd pop-world
sh build.sh
```

## Project layout

| Folder or file | Contents |
|---|---|
| `src/` | Game code in C and ARM assembly; `splashdata.c` holds the opening logo |
| `data/` | Graphics, 3D animations and music converted for the GBA |
| `levels/` | The 50 levels, in `levels.json` |
| `tools/` | Python scripts: levels (`level.py`, `world.py`) and graphics/audio conversion; `finale.c` renders the 3D ending |
| `docs/` | Logo and screenshots used on this page |
| `build.sh` | Builds the ROM |

The original art sheets, the MP3 music and the menu font are not part of the repository. The conversion scripts (`art.py`, `music.py`, `finale.py`) need them, so don't run them without those files: `build.sh` uses the converted data. Code comments are in Italian.

## Credits and license

- **Project:** GBA Revive Project
- **Graphics:** created with Google Gemini; the 3D scenes are rendered by the scripts in `tools/`
- **Music:** "One More Life" and "Save Point at Midnight"
- **Menu font:** Fredoka (SIL Open Font License)
- **Code:** developed with the help of Claude (Anthropic)

The **source code** is released under the [MIT license](LICENSE). The license does **not** cover graphics, audio, logo or screenshots (`src/splashdata.c`, `data/`, `docs/`) and grants no rights over third-party trademarks.
