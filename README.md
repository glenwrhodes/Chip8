# Chip8

A CHIP-8 emulator for Windows with a retro handheld look and a built-in
debugger. It comes with six free games, a cartridge picker to choose them, and
a debugger that shows the registers, the code, the memory and the sprites while
a game runs, and can pause it and step through it one instruction at a time.

CHIP-8 is a tiny virtual computer from 1977: a 64×32 pixel screen, a 16-key hex
keypad, 4 KB of memory and 35 instructions. People still write games for it.

![Outlaw running inside the Chip8 Pocket handheld](docs/shell.png)

![The handheld with the debugger beside it: registers, code, memory, sprite and stack](docs/shell-debug.png)

## Download

**[Download chip8-windows.zip](https://github.com/glenwrhodes/Chip8/releases/latest/download/chip8-windows.zip)**
(Windows 10 or 11, 64-bit). No installer and no sign-in needed. All builds are on
the [releases page](https://github.com/glenwrhodes/Chip8/releases).

The zip holds `chip8.exe`, the `roms` folder with the games, and this README.
Nothing else needs installing.

## Play

1. Unzip `chip8-windows.zip` into a folder of its own (right-click, **Extract All**).
2. Double-click **chip8.exe**.
3. Choose a game with **W** and **S**, and start it with **E**.

![The cartridge picker](docs/picker.png)

A few things you may see:

- **"Windows protected your PC"**: the program isn't signed, so Windows
  SmartScreen may warn you the first time. Click **More info**, then **Run anyway**.
- **A console window** opens next to the game. It shows messages (which game
  started, breakpoints, errors). Closing it closes the game too.
- **Esc** quits. **F3** goes back to the list of games, **F2** restarts the game.

You can also drop any CHIP-8 ROM file (`.ch8`) onto the window to play it, or
drop a folder of ROMs to get a list of them.

## Keys

The CHIP-8 keypad has 16 keys, 0 to F. On your keyboard they are the block of
keys under 1 2 3 4:

| Keyboard | | | | | CHIP-8 keypad | | | |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **1** | **2** | **3** | **4** | → | 1 | 2 | 3 | C |
| **Q** | **W** | **E** | **R** | → | 4 | 5 | 6 | D |
| **A** | **S** | **D** | **F** | → | 7 | 8 | 9 | E |
| **Z** | **X** | **C** | **V** | → | A | 0 | B | F |

Most games use **W A S D** to move (keypad 5, 7, 8, 9) and **E** (keypad 6) to
fire or select. Each game's own keys are listed under [The games](#the-games).
You can also click the keys on the handheld with the mouse.

| Key | What it does |
| --- | --- |
| **W / S** or **↑ / ↓**, then **E** or **Enter** | choose and start a game in the list |
| **F2** | restart the game |
| **F3** | back to the list of games |
| **Esc** | quit |
| **Space** or **F5** | pause / carry on |
| **N** or **F10** | run one instruction (pauses first) |
| **M** or **F11** | run to the end of the current frame (pauses first) |
| **F9** | breakpoint on / off at the current instruction |

## Views

The window opens in the handheld. Start it from a command prompt with `--view`
to see something else:

| View | What it shows |
| --- | --- |
| `shell` | the game inside the Chip8 Pocket handheld (the default in the window). Keys press in while they are down, and the SOUND light comes on when the game beeps. |
| `shell+debug` | the handheld with the debugger beside it (second picture above) |
| `debug` | the plain screen with the debugger: registers, code, memory, the sprite at I, the call stack and the keypad |
| `screen` | just the 64×32 screen |

```
chip8 roms --view shell+debug
chip8 roms\outlaw.ch8 --view debug
```

In the debugger, the amber bar is the next instruction to run, values that just
changed show in white on a green box, and the byte the I register points to is
boxed in amber. The word next to CODE says whether the game is RUNNING, PAUSED or
stopped at a BREAK point (breakpoints show as red squares).

## The games

Six plain CHIP-8 games by **John Earnest**, from his
[Chip8 Community Archive](https://github.com/JohnEarnest/chip8Archive). He
released them under **CC0 1.0** ("No Rights Reserved"), so anyone may use them
for anything.

| Game | Year | Keys |
| --- | --- | --- |
| Outlaw | 2014 | W A S D move, E fires. Hold W or S while firing for a shot that bounces. |
| Slippery Slope | 2018 | W A S D slide until something stops you. Reach the ring. E restarts the level. |
| Cave Explorer | 2014 | W A S D walk. In the cave levels E picks up or drops crates, Q restarts. |
| ChipWar | 2014 | W A S D move the cursor, E selects one of your territories (the outlined ones), W A S D aim, E attacks, Q ends your turn. |
| Fuse | 2016 | W A S D move a line piece, E lays it down. Keep the burning fuse going. |
| Knumber Knower | 2023 | W starts. Then A, W or D: is the top number greater than, equal to, or less than the bottom one? |

Each game has a settings file next to it (`outlaw.cfg` and so on) with the speed
and the small differences between CHIP-8 interpreters that it expects; the
emulator reads it automatically. [roms/README.md](roms/README.md) has where each
game came from, its checksum, and how its licence was checked.

## Command line

```
chip8                          the window, with the list of games in the roms folder next to chip8.exe
chip8 roms                     the list of games in a folder
chip8 roms\fuse.ch8            one game
chip8 GAME --check             run without a window and print a summary (for testing)
chip8 GAME --frames DIR        save every frame as a PNG picture in DIR (no window)
```

| Option | What it does |
| --- | --- |
| `--view V` | `shell`, `shell+debug`, `debug` or `screen` (see [Views](#views)); `--frames` uses `screen` unless you give one |
| `--input FILE` | play a keypad script (below) |
| `--break ADDR` | pause just before the instruction at ADDR (hex), e.g. `--break 2A4`; can be repeated |
| `--scale S` | size of one CHIP-8 pixel on screen (default 10) |
| `--count N` | stop after N frames (60 frames is one second) |
| `--speed N` | instructions per frame (default 12, or the game's settings file) |
| `--quirks vip\|octo` | which interpreter's behaviour to copy |
| `--quirk NAME=on\|off` | one behaviour: `logic-vf`, `shift-vy`, `loadstore-i`, `clip`, `jump-vx`, `display-wait` |
| `--seed N` | the random numbers to use; the same seed gives the same game |
| `--mute` | no sound |
| `--screenshot PNG` | with `--count`: save the window's last picture |
| `--demo NAME` | a built-in program: `digits`, `bounce`, `counter`, `ship` or `selftest` (tests all 35 instructions) |

### Scripts and recordings

A script presses keys and drives the debugger at set frames, so a run can be
recorded the same way every time:

```
frame 60: press 8              # keypad 8 down for 8 frames
frame 90: press 6 for 20       # keypad 6 down for 20 frames
frame 120: hold A              # down until released
frame 150: release A
frame 180: break 384           # breakpoint at 384
frame 200: step 12 every 15    # one instruction every 15 frames, 12 times
frame 400: step frame          # to the end of the frame
frame 450: run                 # carry on
frame 600: end                 # how long the run lasts
```

```
chip8 roms --input scripts\picker.txt --view shell --frames frames\picker
chip8 roms\outlaw.ch8 --input scripts\outlaw_debug.txt --view debug --frames frames\outlaw_debug
```

The `scripts` folder in the source code has a script for each game, one that
chooses a game in the list, and one that steps through Outlaw in the debugger.

## Build it yourself

You need Windows with:

- **Visual Studio 2022** (the free Community edition is fine) with the
  **Desktop development with C++** workload
- **CMake 3.24** or newer (Visual Studio's own copy works)
- an internet connection the first time: the build downloads SDL2 and the
  doctest test library into the `build` folder. Nothing is installed on your PC.

```
git clone https://github.com/glenwrhodes/Chip8.git
cd Chip8
cmake -S . -B build
cmake --build build --config Release
build\Release\chip8_tests.exe
build\Release\chip8.exe roms
```

`chip8_tests.exe` runs the unit tests, including playing every game's script and
checking where it ends up. The program is built with the C++ runtime inside it,
so `chip8.exe` runs on any 64-bit Windows 10 or 11 PC on its own.

Every push to `main` is built on a clean Windows machine by GitHub Actions
(`.github/workflows/build.yml`): it builds, runs the tests and the `--check`
runs, packs the zip, starts the program from the unzipped copy, and publishes
the zip as a new release.

### How the source is laid out

| Folder | What's in it |
| --- | --- |
| `src/core` | the CHIP-8 machine, the debugger, scripts and settings (no graphics) |
| `src/asm` | an assembler and disassembler for CHIP-8 code |
| `src/gfx` | the views (screen, debugger, handheld, list of games), the pixel font and PNG writing |
| `src/app` | the window, keyboard and sound (SDL2), the game list and `main` |
| `programs` | the self-test program, in CHIP-8 assembly |
| `roms` | the games, their settings files and the list (`catalog.txt`) |
| `scripts` | keypad scripts for recordings and tests |
| `tests` | the unit tests |

## Credits

- Games: **John Earnest**, CC0 1.0 (see [roms/README.md](roms/README.md)).
- Window, keyboard and sound: [SDL2](https://www.libsdl.org/), zlib licence.
- Tests: [doctest](https://github.com/doctest/doctest), MIT licence (not part of the download).

Copyright (c) 2026 Tiny Moosh Games Inc.
