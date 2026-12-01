# Hollowkin (GEF engine)

A standalone, keyboard-only, turn-based monster duel built on the GEF engine
(memory-pool allocation, event-driven rules). It is its own project: it has its
own sources, tests and build tree, and shares only the GEF engine with the
other course games (robot-factory-escape, Space Invaders).

## Quick start

**Build the game from this repository. No separate engine clone, sibling folder,
or edit to the engine is required.** CMake downloads the engine automatically,
pinned to the immutable commit `906d395ea0db7906c4016bd0b0a64f55a001de46`
(`main` right after GEF_engine PR #28, the memory-pool merge — the same tree as
commit `cbcc806` this game was built against), and its third-party dependencies.

The commands below use a **Linux shell and Ninja**. Linux is the validated
platform; macOS and Windows builds have not been verified for this game. Do not
copy a Linux executable to another OS and expect it to run — build the source on
the destination machine.

### 1. Check prerequisites

- Git, Ninja, and a C++20 compiler (GCC or Clang).
- CMake: the project declares **3.28+**; the documented build here is verified
  with **CMake 4.3.0, Ninja 1.13.2, and GCC 16.2.1** on Fedora Linux.
- Linux development libraries for an SDL desktop backend. For an X11/Xwayland
  build, example prerequisite commands are:

  **Ubuntu/Debian:**
  ```sh
  sudo apt-get update
  sudo apt-get install build-essential git cmake ninja-build pkg-config libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxkbcommon-dev
  ```

  **Fedora:**
  ```sh
  sudo dnf install gcc-c++ git cmake ninja-build pkgconf-pkg-config libX11-devel libXext-devel libXrandr-devel libXcursor-devel libXi-devel libXfixes-devel libXScrnSaver-devel libxkbcommon-devel
  ```

  These are X11-focused examples, not a full native-Wayland/audio/GPU dependency
  list or a clean-OS installation test. See the
  [pinned engine's Linux setup](https://github.com/ShounakDeshmukh/GEF_engine/blob/906d395ea0db7906c4016bd0b0a64f55a001de46/README.md#linux)
  for its broader dependency list.
- Internet access for the first configure/build (GitHub downloads the engine and
  its own dependencies — SDL3, GLM, fmt, spdlog, nlohmann/json, cppzmq/ZeroMQ).
- A graphical desktop to run the game window.

### 2. Obtain the game

```sh
git clone --branch main --single-branch https://github.com/SuyeshJadhav/hollowkin-gef.git
cd hollowkin-gef
```

The sprites, backgrounds, and UI art already ship in `assets/hollowkin/`; no
extra asset download is needed.

### 3. Configure and build

Run from the **game directory**. Use a fresh `build` directory when changing
compiler, generator, or source location.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAME_BUILD_TESTS=OFF
cmake --build build --target hollowkin --parallel 2
```

The first build downloads and compiles the engine and its dependencies, so it
can take several minutes. `build/hollowkin` must be produced. Dependencies are
downloaded into `build/_deps/`. **Keep the game source/assets and build
directory in place after building** — the executable is not a standalone
portable binary.

### 4. Run

From the same game directory:

```sh
./build/hollowkin
./build/hollowkin --heap --seed 42   # heap allocation instead of the pool, fixed RNG seed
```

A game window should open.

## Controls

| Key | Action |
| --- | --- |
| Up / Down | Move the cursor |
| Enter | Pick a spirit / lock the draft on the third pick / confirm a move or switch |
| Esc | Undo the last draft pick, or return from the party menu |
| Tab | Toggle the party and move menus while choosing an action |
| R | Return to the draft and rewind the RNG (default seed 481) |

## Gameplay

Draft three distinct spirits. The Warden takes the other three in table order,
and the first spirit in each party leads. All spirits are level 50 and have a
signature move plus Quick Tap, a Normal move with power 40 and priority 1.

| Spirit | Type | HP | Attack | Defense | Speed | Signature (power) |
|---|---|---:|---:|---:|---:|---|
| Cindrel | Fire | 140 | 110 | 85 | 105 | Ember Lash (80) |
| Brookel | Water | 155 | 95 | 105 | 80 | Tide Ram (80) |
| Sparkit | Electric | 125 | 100 | 80 | 120 | Arc Bolt (80) |
| Thornet | Grass | 150 | 95 | 100 | 75 | Venom Thorn (70, poisons) |
| Craggol | Ground | 160 | 105 | 110 | 60 | Quake Slam (80) |
| Mimkin | Normal | 170 | 90 | 90 | 95 | Hollow Bite (70, poisons) |

| Move type / Target type | Fire | Water | Electric | Grass | Ground | Normal |
|---|---:|---:|---:|---:|---:|---:|
| Fire | ½ | ½ | 1 | 2 | 1 | 1 |
| Water | 2 | ½ | 1 | ½ | 2 | 1 |
| Electric | 1 | 2 | ½ | ½ | 0 | 1 |
| Grass | ½ | 2 | 1 | ½ | 2 | 1 |
| Ground | 2 | 1 | 2 | ½ | 1 | 1 |
| Normal | 1 | 1 | 1 | 1 | 1 | 1 |

Both sides commit before either acts. Voluntary switches go first and the
incoming spirit takes the attack. Moves go in descending priority, then
descending Speed. Signature moves have priority 0. The Warden picks the move
with the highest estimated damage against your current lead, preferring its
signature on ties. Matching the attacker's type multiplies damage by 1.5. The
matchup and a seeded roll from 217/255 to 255/255 also affect damage. The
critical-hit chance is half the attacker's Speed, rounded down, out of 256.

Poison applies on a damaging hit if the target survives. It lasts for the duel
and applies once per turn while the spirit is active, including the turn it
was poisoned. Each tick costs one eighth of max HP, rounded down with a
minimum of 1. The Warden automatically sends out its first living reserve
after a faint. Forced replacements are free. Exhausting the opposing party
with a direct hit ends the duel immediately. If both parties are exhausted in
the same poison batch, the result is a draw.

The default allocation mode uses one engine pool with six slots, one for each
combatant. The HUD shows `POOL KIN 6/6` when the draft is locked. With
`--heap`, it shows `HEAP KIN 6` during the duel and uses heap allocation.

During battle, the player's active spirit shows its back view and the
Warden's shows its front view; if a sprite file is missing it still has its
type-coloured chip. The draft and battle screens use separate backgrounds; if
one is missing the screen uses the plain backdrop and the app logs a warning.
Draft cards show each spirit's stats, type, and pick order; in battle, name
plates show HP and poison status, with HP bars green above 50%, yellow from
20% through 50%, and red below 20%.

## Optional: use a local engine checkout

```sh
cmake -S . -B build-team -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DGEF_ENGINE_DIR="/absolute/path/to/GEF_engine" \
  -DGAME_BUILD_TESTS=OFF
cmake --build build-team --target hollowkin --parallel 2
./build-team/hollowkin
```

The checkout must contain `include/engine/memory/objectAllocator.hpp` (GEF_engine
PR #28 or later) and `examples/hello_entity/assets/SuperBouncer.ttf`. Change the
engine path if it is elsewhere; return to automatic download with a fresh build
directory and `-DGEF_ENGINE_DIR=`.

## Optional: regression tests

```sh
cmake -S . -B build-tests -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAME_BUILD_TESTS=ON
cmake --build build-tests --parallel 2
ctest --test-dir build-tests --output-on-failure
```

The headless app smoke test (`hollowkin_app_smoke`) needs
`SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software`; `ctest` sets these for its
own tests automatically through the test's registration.

### Source comparison

The diff report compares normalized C++ source across the three standalone
game repositories and reports each game's pinned engine line count and share
of the combined game and engine source. Pass the pinned checkouts with
`--engine-platformer`, `--engine-invaders`, and `--engine-hollowkin`; each
defaults to `--engine`. The platformer and Space Invaders repositories default
to `../robot-factory-escape` and `../space-invaders-gef`; pass `--platformer`
and `--invaders` to point elsewhere.

```sh
python3 tools/diff_report.py --engine ../GEF_engine \
  --engine-platformer /path/to/GEF_engine-at-603154b --json diff-report.json
```

The report trims whitespace, drops blank lines, keeps comments, and combines
the C++ files in relative-path order; the unordered normalized line-text
overlap it reports counts identical normalized text irrespective of order
(including lines that are only `}` or `};`), so it does not measure reused
logic.

### Regenerating art (optional, not needed to build or play)

```sh
python3 tools/prepare_hollowkin_backgrounds.py /path/to/combat_bgs /path/to/bkg.png
python3 tools/make_ui_assets.py --font /path/to/GEF_engine/examples/hello_entity/assets/SuperBouncer.ttf
```

## Troubleshooting

- **Wrong working directory / executable not found:** run commands from the
  game source directory. Check that configuration and compilation both
  finished successfully, then check the executable path in step 3.
- **Missing compiler, Ninja, or old CMake:** install/check the prerequisites
  before configuring. A generator/compiler mismatch needs a new build
  directory, not an edit to the game's CMake files.
- **Download or Git failure:** the initial build needs working access to
  GitHub. Resolve the network/Git error and reconfigure.
- **Missing engine / allocator headers / HUD font:** use the default empty
  `GEF_ENGINE_DIR`, or supply a complete, compatible local engine checkout. Do
  not point it at the game, an older engine release without PR #28, or just
  the engine's `include/` directory.
- **No window / `wayland not available`:** use a terminal in your graphical
  desktop, not a headless SSH session. On a desktop with Xwayland, try
  `SDL_VIDEODRIVER=x11 ./build/hollowkin`, or
  `SDL_VIDEODRIVER=x11 SDL_RENDER_DRIVER=software ./build/hollowkin` if that
  still fails. Install desktop development dependencies before configuring;
  use a fresh build directory afterward.

## Verification scope

Verified on Linux (Fedora, GCC 16.2.1, CMake 4.3.0, Ninja 1.13.2) from a fresh
clone of this repository with the default `GEF_ENGINE_DIR` (no local override),
building `-DCMAKE_BUILD_TYPE=Release` and the full test suite: **100% tests
passed, 0 failed out of 25**, including the headless `hollowkin_app_smoke` test
that runs the real game binary through a full draft-to-result playthrough.
Engine source was fetched over the network for real; the project's other
third-party dependencies (SDL3, GLM, fmt, spdlog, nlohmann/json, cppzmq/ZeroMQ)
were supplied from a local cache of the same upstream sources to avoid
re-downloading several hundred megabytes, which does not change what gets
built or tested. A manual on-screen playthrough, balance/feel, macOS, and
Windows are not verified.

## Credits

- Requirements: CSC 481/581 HW5 (Section 4) course brief.
- Engine: [GEF_engine](https://github.com/ShounakDeshmukh/GEF_engine), by The
  Deadlock Engine Authors, under its
  [MIT license](https://github.com/ShounakDeshmukh/GEF_engine/blob/906d395ea0db7906c4016bd0b0a64f55a001de46/LICENSE).
- Sprites, backgrounds, and font: see
  [`assets/hollowkin/CREDITS.md`](assets/hollowkin/CREDITS.md) for full
  attribution (isaiah658's CC0 monster pack, the CC0 battle/draft backgrounds,
  and the HUD font's freeware terms).
- Supporting libraries: SDL3/image/ttf, GLM, fmt, spdlog, nlohmann/json, and
  cppzmq/ZeroMQ, fetched by the engine under their respective upstream
  licenses.
