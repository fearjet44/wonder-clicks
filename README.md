
# Parade

A first computer game for very small people, written in C++ with [raylib](https://www.raylib.com/).
Built for [Omarchy](https://omarchy.org/) (Arch Linux + Hyprland), runs on any Linux desktop.

Parade has three worlds picked from a giant three-button menu:

- **Vehicles** – a road, a railway, a river and a sky. Every key sends a vehicle across the screen
  (car, truck, bus, fire engine, tractor, train, boat, plane, helicopter, rocket) and shows the
  letter you pressed, huge. Arrow keys drive the red car, Space honks, clicking a vehicle makes it
  beep and zoom, clicking the sky / river / road summons something that fits there.
- **Princess Stage** – four princesses dance in sync to a procedurally generated pop loop in front
  of a LED wall and a glow-stick crowd. Arrow keys move the lead singer, Up jumps, Down spins,
  Space strikes a pose, letters fire hearts / stars / confetti / light changes, keys 1-4 switch songs,
  clicking a princess hands her the microphone so she becomes the one you control.
- **Dino Music** – eight colourful dinosaurs (T-Rex, Brontosaurus, Triceratops, Stegosaurus,
  Ankylosaurus, Parasaurolophus, Pterodactyl and a baby hatchling) lined up behind giant rainbow
  scale keys. Hit scale keys `A S D F G H J K` or `1-8` (or click and drag across the keys and
  dinosaurs) to make music with their pitched roars. Switch between Major, Pentatonic and Dino
  Blues scales, toggle a jungle groove beat on the volcano, or let the band perform a tune.

Typing a kid's name (see [Easter egg](#easter-egg)) spells it out huge with a fanfare in any world.

Every key, click and mouse move does something within a frame, nothing can be "broken", and the
only way out is to **hold** Esc (so a two-year-old can't accidentally land on the desktop).
While the game is focused it asks the desktop to hand over the Super key and other shortcuts,
so Super+Q, Super+Space and the rest stay inside the game.
All graphics and sounds are generated in code; there are no asset files.

## Running it on Omarchy

```bash
git clone https://github.com/fearjet44/wonder-clicks.git parade && cd parade
./scripts/install-omarchy.sh
```

The script builds a pacman package and installs it. The package links raylib into
the `parade` binary and adds a launcher entry. Afterwards search for **Parade** in the
Omarchy launcher (Super + Space) or run `parade` in a terminal.

The game opens fullscreen on its own. If you want Hyprland to pin that with a window rule,
see [`packaging/hyprland-parade.conf`](packaging/hyprland-parade.conf).

## Running it anywhere else (Linux)

You need CMake >= 3.16, a C++17 compiler and the usual windowing/audio development headers.
If a system raylib (>= 5.0) is installed it is used, except on Wayland: the game then
builds raylib 6.0 with a native Wayland window so it can hold onto the Super key.
Otherwise CMake downloads and builds raylib 6.0 as part of the project.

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
| **Super** and other desktop shortcuts | stay inside the game while it is focused |

Command line options:

```
parade --windowed              start in a 1600x900 window
parade --size 1280x720         custom window size (implies --windowed)
parade --scene road|stage|dinos  skip the menu
parade --mute                  no audio
parade --names FILE            TOML file of special names (default ~/.config/parade/names.toml)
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
- click a princess: she twirls and becomes the lead singer (Tab also cycles through them); the
  choice is remembered until the game is closed
- click anywhere else: sparkles; click the ceiling: change the lights

**Dino Music**

- `A S D F G H J K` or `1 2 3 4 5 6 7 8`: roar each of the eight dinosaurs on the musical scale
  (Do Re Mi Fa Sol La Ti Do)
- any other letter: maps left-to-right across the eight dinosaurs and pops the letter huge
- click or drag across the dinosaurs or rainbow scale keys: roar individual notes or play a glissando
- Left / Right: step down / up the scale; Up: dino jump arpeggio; Down: ground-shaking stomp
- Space / Enter: full dino chorus roar in harmony
- `9` (or click the scale pill): cycle Major Scale, Pentatonic and Dino Blues
- `-` / `+` (or `[` / `]`, Page Down / Page Up, or the octave pill): drop or raise the dinosaur
  roar register across five octaves (Mega `-2` through Baby `+2`)
- `Tab` (or click the volcano / beat pill): toggle the prehistoric jungle drum groove
- `0` (or click the play tune pill): the dinosaurs roar a short melody together

If nobody touches anything for a while all three worlds keep playing by themselves.

## Easter egg

Typing **WYATT**, **JUSTIN**, **CHARLIE**, **CHARLOTTE**, **COURTNEY**, **NANA**, **CONNIE**,
**BOOGER** or **WINGS** (any case, other keys in between are ignored) throws a party in whatever
world is open: the name pops in letter by letter with a rising xylophone run, then a cheer and
confetti. Wyatt and Justin get stars, a vehicle convoy and three rockets; Charlie, Charlotte,
Courtney, Nana, Connie, Booger and Wings get hearts, candy-coloured vehicles and a field of flowers.
On the stage the princesses jump or spin along and strike a group pose at the end.

To customize the names without rebuilding, copy `packaging/names.toml` (installed to
`/usr/share/parade/names.toml`) to `~/.config/parade/names.toml` (or pass `--names FILE`). The
built-in fallback list lives in `defaultSpecialNames()` in `src/names_config.cpp`.

## Project layout

```
src/main.cpp          command line parsing
src/app.*             window, virtual 1920x1080 canvas, scene switching, Esc-hold, custom cursor
src/scene.hpp         Scene interface
src/menu_scene.*      world picker
src/road_scene.*      Vehicles world
src/stage_scene.*     Princess Stage world
src/dino_scene.*      Dino Music world
src/dino_scale.*      musical scale intervals and keyboard-to-dinosaur mapping
src/dinosaurs.*       procedural drawing of the eight dinosaur species
src/vehicles.*        procedural drawing of the ten vehicle types
src/princess.*        procedural princess drawing and poses
src/particles.*       hearts, stars, confetti, sparkles, smoke, bubbles, notes
src/big_text.*        giant fading letters
src/celebration.*     the spell-your-name easter egg shared by all worlds
src/names_config.*    TOML special-names config loader and suffix matcher
src/audio.*           synthesized sound effects and the four generated songs
src/shapes.*          palette, random helpers, star/heart/crown/cloud primitives, local-space painter
src/font.*            picks a bold system TTF so letters stay crisp at 300 px
packaging/            pacman package, launcher entry, icon, optional Hyprland window rules
scripts/              install-omarchy.sh
```

## Tweaking

- Colours live in `palette` inside `src/shapes.hpp`; princess outfits in `princessStyle()` in
  `src/princess.cpp`; vehicle colours in `vehicleRandomColor()` in `src/vehicles.cpp`.
- Songs are described by the `kSongs` table in `src/audio.cpp` (tempo, key, chord progression,
  lead waveform, random seed). Change a seed and you get a new melody.
- The Esc hold times are `kEscToMenu` / `kEscToQuit` at the top of `src/app.cpp`.
- Special names can be customized in `~/.config/parade/names.toml` (see `packaging/names.toml`);
  built-in defaults live in `defaultSpecialNames()` in `src/names_config.cpp`.
