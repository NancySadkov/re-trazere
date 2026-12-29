# Legend / The Four Crystals of Trazere: reconstructed source code

*Legend*, sold in the USA as *The Four Crystals of Trazere*, is an isometric fantasy role-playing game for MS-DOS from 1992.
You lead four heroes through dungeons, mix your own spells from runes and reagents, and fight a war on the map outside.

This repository contains

* the programs of the game in C, **reconstructed** from the DOS executables, for the original compiler (Borland C++ 2.0), and
* a **Windows port** of the same sources: one 64-bit EXE on SDL3, with AdLib (OPL3) or Roland MT-32 sound.

It is not the source code of the developers, which was never published. Names and comments come from reverse engineering.

## The game is not included

You need your own copy of the game. The repository has no game files, and the pictures, fonts, texts, animations, music and level tables that the
original keeps inside its programs are taken out of the sources: such a table is `{GAME_DATA}` in a `.c.in` file. `scripts/assets.py` puts them back from your copy.
Short labels, file names and the tables of the rules (items, weapons, statistics) are still there, because the code cannot be understood without them.

## Building the Windows port

You need Windows, Visual Studio 2022, Python 3 and a static build of SDL 3 (made with 3.4.2).

1. Copy the files of the game into `game/`, so that there are `game/LEGGO.EXE`, `game/PACS/`, `game/ROOMS/`, `game/SPIT/`.
   The version used here has a `LEGGO.EXE` of 89540 bytes. Another version will not fit.
2. Build SDL 3 as a static library with the static C runtime, for example:

       cmake -S SDL -B SDL/build -DSDL_STATIC=ON -DSDL_SHARED=OFF -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded -DCMAKE_INSTALL_PREFIX=port/third_party/sdl3
       cmake --build SDL/build --config Release --target install

   Or set `SDL3_DIR` to an install directory that has `include/SDL3` and `lib/SDL3-static.lib`.
3. Put the data back and build:

       python scripts/assets.py
       python port/build.py

The result is `build/port/Trazere.exe`. It contains the game files, so do not pass it on.

### Options

| Option | |
|---|---|
| `--sound opl3`, `mt32`, `speaker`, `none` | `opl3` (AdLib) is the default. `mt32` needs `MT32_CONTROL.ROM` and `MT32_PCM.ROM` in the folder of the game; they are not included |
| `--video vga`, `ega`, `cga`, `tandy` | |
| `--locator mouse`, `keyboard` | |
| `--fullscreen`, `--scale 1` to `8` | Alt+Enter switches, too |
| `--folder PATH` | where the saved games are |

A `LEGEND.CFG` in the folder is read as well. More: [doc/windows.md](doc/windows.md).

## What is where

| Folder | |
|---|---|
| `src/` | the game: `intro`, `lboot`, `legpic`, `select`, `leggo` (the main program), `setup`, the sound drivers `s00` and `r42`. Start with [src/README.md](src/README.md) |
| `port/` | the Windows port: `src` platform code, `include` twins of the DOS headers, `tools` code generator and checks, `third_party` |
| `scripts/` | DOS build, comparison with the original, test scenarios, `assets.py` |
| `ghidra/` | scripts, names and types for the Ghidra project |
| `doc/` | how the comparison works, what it covers, a walkthrough, the Windows port |

## How close is it?

The rebuilt programs run in step with the original, and their memory is compared at every step. State of December 2026, no difference in any of them:

| Check | Windows port |
|---|---|
| scenarios of all five programs | 414 |
| recorded calls of single functions | 37084 (486 more were left out, see `doc/windows.md`) |
| AdLib and Roland driver | 64465 calls, every port access |

The DOS programs built from the same sources pass the scenarios, too. Known differences and what the scenarios do not reach are in `src/README.md` and [doc/coverage.md](doc/coverage.md).
MT-32 sound has not been tested with real ROMs.

To repeat the comparison you also need things that are not here: Borland C++ 2.0, a DOSBox-X with a control interface for the tests, and
saved games from which some scenarios start. So the build of the Windows port works from this repository alone, the DOS build and the comparison do not.

## Rights

The game, its name and its data belong to their owners. This is a hobby project for preservation and study, and is not connected with them.
Third-party code keeps its own licence: Nuked OPL3 (`port/third_party/nukedopl.*`) and Munt (`port/third_party/mt32emu`) are under the LGPL 2.1 or later,
see [port/third_party/LGPL-2.1.txt](port/third_party/LGPL-2.1.txt); SDL is under the zlib licence and not included.
