<div align="center">

# Parade

**A joyful first computer game for very small people — zero assets, zero fail states, 100% procedural graphics & sound.**

[![CI](https://github.com/fearjet44/wonder-clicks/actions/workflows/ci.yml/badge.svg)](https://github.com/fearjet44/wonder-clicks/actions/workflows/ci.yml)
![Version](https://img.shields.io/badge/version-0.2.0-brightgreen)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![Linux](https://img.shields.io/badge/Linux-Wayland%20%7C%20X11-orange)

<br>

<img src="docs/hero.png" alt="Parade main menu showing Vehicles, Princess Stage, and Dino Music worlds" width="100%">

</div>

---

Built in C++17 with [raylib](https://www.raylib.com/) for [Omarchy](https://omarchy.org/) (Arch Linux + Hyprland) and runs on any Linux desktop.

Every key press, click, drag, and mouse wiggle does something cheerful within a frame. Nothing can be broken, there are no menus to get lost in, and the only way out is to **hold** `Esc` — so a two-year-old can mash the keyboard safely while `Super+Q`, `Super+Space`, and desktop shortcuts stay locked inside the game.

## Three Worlds

<table>
  <tr>
    <td width="33.3%" align="center" valign="top">
      <img src="docs/road.png" alt="Vehicles world" width="100%"><br>
      <strong>Vehicles</strong><br>
      <sub>Road, railway, river &amp; sky — cars, buses, fire engines, tractors, trains, boats, planes, helicopters &amp; rockets with giant letters.</sub>
    </td>
    <td width="33.3%" align="center" valign="top">
      <img src="docs/stage.png" alt="Princess Stage world" width="100%"><br>
      <strong>Princess Stage</strong><br>
      <sub>Four dancing princesses, an LED concert wall, glow-stick crowd, and four procedurally generated pop tracks.</sub>
    </td>
    <td width="33.3%" align="center" valign="top">
      <img src="docs/dinos.png" alt="Dino Music world" width="100%"><br>
      <strong>Dino Music</strong><br>
      <sub>Eight roaring dinosaurs paired with rainbow scale keys, five octaves of synthesized roars, three scales &amp; a jungle beat.</sub>
    </td>
  </tr>
</table>

Typing a kid's name (see [Name celebrations](#name-celebrations)) spells it out huge with a fanfare in any world.

---

## Install

### Omarchy / Arch Linux (recommended)

Builds a local `pacman` package with native Wayland raylib linked in (for Super-key capture on Hyprland) and registers **Parade** in the app launcher (`Super + Space`):

```bash
git clone https://github.com/fearjet44/wonder-clicks.git parade
cd parade
./scripts/install-omarchy.sh
```

Afterwards launch **Parade** from `Super + Space` or run `parade` in a terminal.

> [!TIP]
> Parade opens fullscreen automatically. If you prefer pinning it with an explicit Hyprland window rule, see [`packaging/hyprland-parade.conf`](packaging/hyprland-parade.conf).

### Debian / Ubuntu

```bash
sudo apt update
sudo apt install -y cmake g++ pkg-config \
  libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
  libgl1-mesa-dev libasound2-dev libwayland-dev libxkbcommon-dev wayland-protocols

git clone https://github.com/fearjet44/wonder-clicks.git parade
cd parade
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
./build/parade
```

### Fedora

```bash
sudo dnf install -y cmake gcc-c++ pkgconf-pkg-config \
  libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel \
  mesa-libGL-devel alsa-lib-devel wayland-devel libxkbcommon-devel wayland-protocols-devel

git clone https://github.com/fearjet44/wonder-clicks.git parade
cd parade
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
./build/parade
```

To install system-wide on Debian/Ubuntu/Fedora after building:

```bash
sudo cmake --install build
```

> [!NOTE]
> CMake uses a system raylib (`>= 5.0`) when available, except on Wayland where it fetches and builds raylib 6.0 with native Wayland support so the game can hold onto the Super key.

---

## Controls for Grown-ups

| Key / action | Effect |
| --- | --- |
| Hold **Esc** 2 s | Leave the current world and return to the menu |
| Hold **Esc** 3 s on the menu | Quit |
| **Ctrl + Q** | Quit immediately |
| **F11** | Toggle fullscreen / window |
| **F1** | Show the hint bar again |
| **Super** & desktop shortcuts | Captured inside the game while focused |

### Command-line options

```bash
parade --windowed                   # start in a 1600x900 window
parade --size 1280x720              # custom window size (implies --windowed)
parade --scene road|stage|dinos     # skip straight to a world
parade --mute                       # run with no audio
parade --names FILE                 # custom TOML file of special names
parade --screenshot DIR             # render each world once to DIR/*.png and exit (works under Xvfb)
```

---

## Controls for Kids

### Vehicles
- **Any letter**: sends a random vehicle driving, sailing, or flying across the screen and pops the letter huge
- **Number keys `1–9` and `0`**: pick a specific vehicle (`1` car, `2` truck, `3` bus, `4` fire engine, `5` tractor, `6` train, `7` boat, `8` plane, `9` helicopter, `0` rocket)
- **Left / Right**: drive the red car · **Up / Down**: change lane · **Space / Enter**: honk
- **Click**: beep and boost any vehicle; click sky / river / road / track to summon something that fits there; click grass to plant a flower (sometimes launching a rocket!)

### Princess Stage
- **Left / Right** (or `A` / `D`): move the lead princess · **Up**: jump · **Down**: spin · **Space / Enter**: strike a pose
- **Any letter**: triggers a stage effect (hearts, stars, confetti, light shift) + xylophone note + giant letter
- **`1 2 3 4`**: switch between the four procedurally generated pop songs
- **Click a princess** (or **Tab**): hands her the microphone so she becomes the lead singer
- **Click anywhere else**: sparkles (clicking near the ceiling shifts the stage lights)

### Dino Music
- **`A S D F G H J K`** or **`1 2 3 4 5 6 7 8`**: roar each of the eight dinosaurs across the musical scale (`Do Re Mi Fa Sol La Ti Do`)
- **Any other letter**: maps left-to-right across the eight dinosaurs and pops the letter huge
- **Click or click-and-drag** across the dinosaurs or rainbow keys: play individual notes or glissando runs
- **Left / Right**: step down / up the scale · **Up**: dino jump arpeggio · **Down**: ground-shaking stomp
- **Space / Enter**: full dino chorus roar in harmony
- **`-` / `+`** (or `[` / `]`, `Page Down` / `Page Up`, or the `oct:` HUD pill): drop or raise the roar register across **five octaves** (`Mega -2` through `Baby +2`)
- **`9`** (or click the `scale:` pill): cycle **Major Scale**, **Pentatonic**, and **Dino Blues**
- **`Tab`** (or click the volcano / `beat:` pill): toggle the prehistoric jungle drum groove
- **`0`** (or click `play tune`): the dinosaurs roar a short melody together

If nobody touches anything for a while, all three worlds keep playing cheerfully by themselves.

---

## Name Celebrations

Typing any configured name (case-insensitive, extra keys in between ignored) throws a party in whichever world is open: the name pops in letter by letter with a rising run, then a finale of stars + rockets + convoy (`"stars"` theme) or hearts + candy vehicles + flowers (`"hearts"` theme), with the princesses and dinosaurs celebrating along.

To customize the names without rebuilding, copy [`packaging/names.toml`](packaging/names.toml) (installed to `/usr/share/parade/names.toml`) to `~/.config/parade/names.toml` (or pass `--names FILE`):

```toml
[names]
wyatt = "stars"
charlie = "hearts"
```

---

## Development & Tests

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DPARADE_WARNINGS_AS_ERRORS=ON
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
```

### Project layout

```text
src/main.cpp          command-line parsing
src/app.*             window, virtual 1920x1080 canvas, scene switching, Esc-hold, custom cursor
src/scene.hpp         Scene interface
src/menu_scene.*      three-world picker
src/road_scene.*      Vehicles world
src/stage_scene.*     Princess Stage world
src/dino_scene.*      Dino Music world
src/dino_scale.*      musical scale intervals, octave math, and keyboard-to-dinosaur mapping
src/dinosaurs.*       procedural drawing of the eight dinosaur species
src/vehicles.*        procedural drawing of the ten vehicle types
src/princess.*        procedural princess drawing and dance poses
src/particles.*       hearts, stars, confetti, sparkles, smoke, bubbles, notes, rings
src/big_text.*        giant fading letters
src/celebration.*     shared spell-your-name celebration
src/names_config.*    TOML special-names config loader and suffix matcher
src/audio.*           synthesized SFX, five-octave dinosaur roars, stage songs & jungle groove
src/shapes.*          palette, random helpers, star/heart/crown/cloud primitives, local-space painter
src/font.*            picks a bold system TTF so letters stay crisp at 300 px
tests/                headless CTest unit tests
packaging/            Arch PKGBUILD, desktop entry, icon, names.toml, Hyprland window rules
scripts/              install-omarchy.sh
```
