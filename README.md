# Parade

A first computer game for very small people, written in C++ with [raylib](https://www.raylib.com/).
Built for [Omarchy](https://omarchy.org/) (Arch Linux + Hyprland), runs on any Linux desktop.

Parade has two worlds picked from a giant two-button menu:

- **Vehicles** – a road, a railway, a river and a sky. Every key sends a vehicle across the screen
  (car, truck, bus, fire engine, tractor, train, boat, plane, helicopter, rocket) and shows the
  letter you pressed, huge. Arrow keys drive the red car, Space honks, clicking a vehicle makes it
  beep and zoom, clicking the sky / river / road summons something that fits there.
- **Princess Stage** – four princesses dance in sync to a procedurally generated pop loop in front
  of a LED wall and a glow-stick crowd. Arrow keys move the lead singer, Up jumps, Down spins,
  Space strikes a pose, letters fire hearts / stars / confetti / light changes, keys 1-4 switch songs,
  clicking a princess makes her twirl.

Every key, click and mouse move does something within a frame, nothing can be "broken", and the
only way out is to **hold** Esc (so a two-year-old can't accidentally land on the desktop).
All graphics and sounds are generated in code; there are no asset files.

## Running it on Omarchy

```bash
git clone <this repo> parade && cd parade
./scripts/install-omarchy.sh          # system-wide into /usr/local
# or
./scripts/install-omarchy.sh --user   # into ~/.local without sudo for the install step
```

The script installs `raylib`, `cmake` and `gcc` with pacman, builds, installs the `parade`
binary plus a launcher entry, and prints the controls. Afterwards search for **Parade** in the
Omarchy launcher (Super + Space) or run `parade` in a terminal.

The game opens fullscreen on its own. If you want Hyprland to pin that with a window rule,
see [`packaging/hyprland-parade.conf`](packaging/hyprland-parade.conf).

## Running it anywhere else (Linux)

You need CMake >= 3.16, a C++17 compiler and the usual windowing/audio development headers.
If a system raylib (>= 5.0) is installed it is used; otherwise CMake downloads and builds
raylib 5.5 as part of the project.

```bash
# Debian / Ubuntu example
sudo apt install cmake g++ libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
                 libgl1-mesa-dev libasound2-dev libwayland-dev libxkbcommon-dev wayland-protocols

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/parade
```

## Controls for grown-ups

| Key / action | Effect |
| --- | --- |
| Hold **Esc** 2 s | leave the current world and go back to the menu |
| Hold **Esc** 3 s on the menu | quit |
| **Ctrl + Q** | quit immediately |
| **F11** | toggle fullscreen / window |
| **F1** | show the hint bar again |

Command line options:

```
parade --windowed              start in a 1600x900 window
parade --size 1280x720         custom window size (implies --windowed)
parade --scene road|stage      skip the menu
parade --mute                  no audio
parade --screenshot DIR        render each world once to DIR/*.png and exit (works under Xvfb)
```

## Controls for kids

**Vehicles**

- any letter: a random vehicle drives, sails or flies by; the letter appears huge
- number keys 1-9 and 0: a specific vehicle (1 car, 2 truck, 3 bus, 4 fire engine, 5 tractor,
  6 train, 7 boat, 8 plane, 9 helicopter, 0 rocket)
- Left / Right: drive the red car, Up / Down: change lane, Space / Enter: honk
- click a vehicle: beep and zoom; click sky / river / road / track: plane, boat, car, train;
  click grass: plant a flower (sometimes a rocket launches)

**Princess Stage**

- Left / Right (or A / D): move the lead princess, Up: jump, Down: spin, Space / Enter: pose
- any letter: a stage effect plus a xylophone note and the letter in sparkly text
- 1 2 3 4: switch between the four songs
- click a princess: twirl; click anywhere else: sparkles; click the ceiling: change the lights

If nobody touches anything for a while both worlds keep playing by themselves.

## Project layout

```
src/main.cpp          command line parsing
src/app.*             window, virtual 1920x1080 canvas, scene switching, Esc-hold, custom cursor
src/scene.hpp         Scene interface
src/menu_scene.*      world picker
src/road_scene.*      Vehicles world
src/stage_scene.*     Princess Stage world
src/vehicles.*        procedural drawing of the ten vehicle types
src/princess.*        procedural princess drawing and poses
src/particles.*       hearts, stars, confetti, sparkles, smoke, bubbles, notes
src/big_text.*        giant fading letters
src/audio.*           synthesized sound effects and the four generated songs
src/shapes.*          palette, random helpers, star/heart/crown/cloud primitives, local-space painter
src/font.*            picks a bold system TTF so letters stay crisp at 300 px
packaging/            .desktop entry and optional Hyprland window rules
scripts/              install-omarchy.sh
```

## Tweaking

- Colours live in `palette` inside `src/shapes.hpp`; princess outfits in `princessStyle()` in
  `src/princess.cpp`; vehicle colours in `vehicleRandomColor()` in `src/vehicles.cpp`.
- Songs are described by the `kSongs` table in `src/audio.cpp` (tempo, key, chord progression,
  lead waveform, random seed). Change a seed and you get a new melody.
- The Esc hold times are `kEscToMenu` / `kEscToQuit` at the top of `src/app.cpp`.
