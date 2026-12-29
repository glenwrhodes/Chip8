# Games in this folder

Three plain CHIP-8 games (not SUPER-CHIP or XO-CHIP), all by **John Earnest**,
from his [Chip8 Community Archive](https://github.com/JohnEarnest/chip8Archive).
Each one is released under **CC0 1.0** ("No Rights Reserved"), so anyone can use
it for any purpose.

| Game | File | Author | Released | Licence | Settings |
| --- | --- | --- | --- | --- | --- |
| Outlaw | `outlaw.ch8` (512 bytes) | John Earnest | 2014-07-17 | CC0 1.0 | `outlaw.cfg`: quirks octo, speed 15 |
| Slippery Slope | `slipperyslope.ch8` (2,482 bytes) | John Earnest | 2018-10-31 (Octojam 5) | CC0 1.0 | `slipperyslope.cfg`: quirks octo, speed 30 |
| Cave Explorer | `caveexplorer.ch8` (3,299 bytes) | John Earnest | 2014-06-22 | CC0 1.0 | `caveexplorer.cfg`: quirks octo, speed 20 |

## Where each one came from

The ROMs are byte-for-byte copies of the archive's files on its `master` branch,
downloaded on 2026-12-29.

| Game | ROM | Source code and readme | SHA-256 |
| --- | --- | --- | --- |
| Outlaw | [roms/outlaw.ch8](https://github.com/JohnEarnest/chip8Archive/blob/master/roms/outlaw.ch8) | [src/outlaw](https://github.com/JohnEarnest/chip8Archive/tree/master/src/outlaw) | `7e45f3eeeafd3cb825f150b51020df4a49212a556e095387382970636c6be0dc` |
| Slippery Slope | [roms/slipperyslope.ch8](https://github.com/JohnEarnest/chip8Archive/blob/master/roms/slipperyslope.ch8) | [src/slipperyslope](https://github.com/JohnEarnest/chip8Archive/tree/master/src/slipperyslope) | `9b41321353363bea616d51e1d63435e583c6ca8772ec78d6ceea33f21c89169d` |
| Cave Explorer | [roms/caveexplorer.ch8](https://github.com/JohnEarnest/chip8Archive/blob/master/roms/caveexplorer.ch8) | [src/caveexplorer](https://github.com/JohnEarnest/chip8Archive/tree/master/src/caveexplorer) | `45e7470121c0700d105e6149b53fecdeb467aebe19a9f39deb74f7b32adadf12` |

## How the licence was confirmed

- The archive's [Readme](https://github.com/JohnEarnest/chip8Archive/blob/master/Readme.md),
  section *Licensing*, says: "everything in this repository is placed under the
  [Creative Commons 0](https://creativecommons.org/share-your-work/public-domain/cc0/)
  'No Rights Reserved' license."
- That sentence is in the very first version of the Readme (commit `bee43968d6`,
  2019-04-09), so it applied from the day these games were added.
- All three games list John Earnest as their only author in the archive's
  `programs.json`, and he committed each ROM himself (2019-04-09 to 2019-04-14). So
  the CC0 statement comes from the author of these games, not from someone else
  submitting them.
- The games' own source files and readmes have no separate licence line. The
  archive-wide statement above is the licence.

Games by other authors in the archive were not used. The archive asks people to
submit only programs that are theirs to license, but checking each of those
submissions would need more evidence than the archive itself gives.

## Settings

All three were written in [Octo](https://github.com/JohnEarnest/Octo) and use its
default behaviour, which differs from the original COSMAC VIP in two places:
sprites wrap round the screen edges instead of being cut off, and OR/AND/XOR leave
VF alone. Each game's speed (instructions per frame) comes from the `tickrate` in
the archive's `programs.json`. The `.cfg` file next to each ROM holds these
settings, and the emulator reads it automatically. Without it, Outlaw's top border
is missing (it is drawn by a sprite that wraps off the bottom) and the games run 20
to 60% slow.

## Controls

The games use the keypad keys 5 / 7 / 8 / 9 for up / left / down / right, which on
a PC keyboard are **W / A / S / D**.

- **Outlaw:** W A S D move, **E** (keypad 6) fires. Hold W or S while firing for an
  angled shot that bounces off the top and bottom.
- **Slippery Slope:** W A S D slide until something stops you, **E** restarts the
  level. Reach the ring.
- **Cave Explorer:** W A S D walk the overworld, one tile per press. In the platform
  levels, **E** picks up or drops crates and **Q** (keypad 4) restarts the level.

## Cartridge picker

Give the emulator this folder instead of one ROM and it lists the games to
choose from:

```
chip8 roms/
```

**W / S** (keypad 5 / 8) or the arrow keys move the selection, and **E**
(keypad 6) or **Enter** starts the game. In the window, **F3** goes back to the
list, **F2** restarts the game, and dropping a ROM file (or a folder of them)
on the window loads it.

The list comes from `catalog.txt` (file, title, author, year, in the order
shown). Any other `.ch8` or `.c8` file in the folder is listed after them by
its file name. Each game still gets the settings from its `.cfg` file.

`../scripts/picker.txt` films the picker: the selection moves down to Cave
Explorer and back to Slippery Slope, which starts and plays its first moves.

```
chip8 roms/ --input scripts/picker.txt --frames frames/picker
```

## Recorded runs

Each game has an input script in `../scripts/` that plays it for a while:

```
chip8 roms/outlaw.ch8        --input scripts/outlaw.txt        --frames frames/outlaw
chip8 roms/slipperyslope.ch8 --input scripts/slipperyslope.txt --frames frames/slipperyslope
chip8 roms/caveexplorer.ch8  --input scripts/caveexplorer.txt  --frames frames/caveexplorer
```

- **Outlaw:** angled shots, and the outlaw is hit twice.
- **Slippery Slope:** solves levels 1 to 3 and stops on the LEVEL 4 card.
- **Cave Explorer:** the intro, then a walk across three screens of the overworld.

`tests/test_games.cpp` plays the same scripts and checks the result, so a change
that breaks one of these games fails the tests.
