# Hollowkin (GEF engine)

A standalone keyboard-only, turn-based monster duel built on the GEF engine (memory-pool
allocation, event-driven rules). It is its own project, buildable on its own: it has its own sources, tests and build tree and shares only the GEF engine with the other games.

Hollowkin is a keyboard-only duel against the Warden. Build it with the pinned
engine, or pass `-DGEF_ENGINE_DIR=/path/to/GEF_engine` at configure time to use a
local engine checkout with allocator support.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGAME_BUILD_TESTS=ON
cmake --build build --target hollowkin
./build/hollowkin
./build/hollowkin --heap --seed 42   # heap allocation instead of the pool, fixed RNG seed
```

- Use Up and Down to move the cursor. Enter picks a spirit, locks the draft
  after the third pick, or confirms a move or switch. Esc undoes your last
  draft pick or returns from the party menu.
- Tab toggles the party and move menus when choosing an action. A fainted
  active spirit forces you to choose a living replacement. You can choose
  again after the last battle log line appears.
- R returns to the draft and rewinds the RNG. The default seed is 481.

Draft three distinct spirits. The Warden takes the other three in table order,
and the first spirit in each party leads. All spirits are level 50 and have
a signature move plus Quick Tap, a Normal move with power 40 and priority 1.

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
descending Speed. Signature moves have priority 0. The Warden picks the
move with the highest estimated damage against your current lead, preferring
its signature on ties. Matching the attacker's type multiplies damage by 1.5.
The matchup and a seeded roll from 217/255 to 255/255 also affect damage.
The critical-hit chance is half the attacker's Speed, rounded down, out of 256.

Poison applies on a damaging hit if the target survives. It lasts for the
duel and applies once per turn while the spirit is active, including the turn
it was poisoned. Each tick costs one eighth of max HP, rounded down with a
minimum of 1. The Warden automatically sends out its first living reserve
after a faint. Forced replacements are free. Exhausting the opposing party
with a direct hit ends the duel immediately. If both parties are exhausted
in the same poison batch, the result is a draw.

The default allocation mode uses one engine pool with six slots, one for each
combatant. The HUD shows `POOL KIN 6/6` when the draft is locked. With `--heap`,
it shows `HEAP KIN 6` during the duel and uses heap allocation.

Build the tests and run the Hollowkin suites:

```sh
cmake --build build
ctest --test-dir build --output-on-failure
```

### Source comparison

The diff report compares normalized C++ source across the three standalone game
repositories and reports each game's pinned engine line count and share of the
combined game and engine source. Pass the pinned checkouts with
`--engine-platformer`, `--engine-invaders`, and `--engine-hollowkin`. Each
defaults to `--engine`. In JSON, `engine_lines_by_game` lists the per-game
counts and `engine_lines` gives the count for `--engine`.
The platformer and Space Invaders game repositories default to
`../robot-factory-escape` and `../space-invaders-gef`. Pass `--platformer` and
`--invaders` to point elsewhere.

```sh
python3 tools/diff_report.py --engine ../GEF_engine \
  --engine-platformer /path/to/GEF_engine-at-603154b --json diff-report.json
```

The audited platformer pin (`603154b`) has 5,841 counted engine lines and a
74.20% share of the platformer's combined source count.

The report trims whitespace, drops blank lines, keeps comments, and combines
the C++ files in relative-path order. For each pair, the percentage different
is 100 times the added and deleted line count divided by the two streams'
combined length. The unordered normalized line-text overlap across all three
games counts identical normalized text irrespective of order, including many
lines that are only `}` or `};`, so it does not measure reused logic.

### Battle sprites

During battle, the player's active spirit shows its back view and the Warden's
shows its front view. If a sprite file is missing or unreadable, the spirit
still has its type-coloured chip. The art is CC0 by isaiah658.
[Sprite credits](assets/hollowkin/CREDITS.md)

### Backgrounds

The draft and battle screens use separate 1280×720 CC0 1.0 backgrounds. The
battle background stays through the result screen. If a background is missing
or unreadable, its screen uses the plain backdrop and the app logs a warning.
[Background credits](assets/hollowkin/CREDITS.md#background-credits)

To regenerate the PNGs, install Pillow and run the script with the extracted
`combat_bgs` directory and the original menu `bkg.png`. The script crops both
images to fit the window and darkens the battle art for text contrast.

```sh
python3 tools/prepare_hollowkin_backgrounds.py /path/to/combat_bgs /path/to/bkg.png
```

### Look and feel

Draft cards show each spirit's stats, type, and pick order. The preview follows
the gold focus, and the three party slots show your picks. In battle, name
plates show HP and poison status. HP bars are green above 50%, yellow from 20%
through 50%, and red below 20%. The command buttons follow keyboard focus, and
the result banner shows how to redraft.

The original UI PNGs and their size manifest live in `assets/hollowkin/ui/`.
Install Pillow and regenerate them with the pinned engine's Super Bouncer font.
The script finds the font in a sibling `GEF_engine` checkout by default.

```sh
python3 tools/make_ui_assets.py
# With a different engine checkout location:
python3 tools/make_ui_assets.py --font /path/to/GEF_engine/examples/hello_entity/assets/SuperBouncer.ttf
```

Missing or unreadable UI art falls back to text and simple HUD shapes. The
startup log reports the number of UI textures loaded and their directory.
