# The Windows program: Trazere.exe

One 64 bit EXE for Windows 11 that contains INTRO, LBOOT, LEGPIC, SELECT, LEGGO, both sound drivers and all data files of the game.
It needs no DLL beside those of Windows. The C code is that of `src/`, the same files that Borland C++ 2.0 compiles to the DOS programs.

    python port/build.py                build/port/Trazere.exe
    python port/build.py --harness      also build/port/harness.dll, the same objects for check_port.py

Needs Visual Studio 2022. SDL 3.4.2 is in `port/third_party/sdl3` as a static library (another one: `SDL3_DIR`).

## Options

`--video vga|ega|cga|tandy`, `--sound opl3|mt32|speaker|none`, `--locator mouse|keyboard`, `--fullscreen` (also Alt+Enter), `--scale 1..8`, `--folder PATH`.
They replace SETUP.EXE, which is not included. A `LEGEND.CFG` of the original game in the folder is read, too; options win.

Sound, as option or as `SOUND=` in `LEGEND.CFG`:

| Setting | |
|---|---|
| `opl3` (or `adlib`), the default | the AdLib driver and instruments of the game on an emulated OPL3 chip |
| `mt32` (or `roland`) | the Roland music of the game on the built-in MT-32 emulation (Munt). Needs `MT32_CONTROL.ROM` and `MT32_PCM.ROM` (or `CM32L_...`) in the folder of the game; they are not included. Without them a MIDI output of Windows is used, but never the General MIDI synthesizer of Microsoft, which has other instruments. With neither the program says so and plays with `opl3` |
| `speaker`, `none` | |
Saved games (`LEGEND0n.SAV`, the format of the original) are in the folder of the program, or in that of `--folder`. A game file in this folder
(`PACS\A00.PAC` ...) is used instead of the one inside of the program.

## How it is built

| Part | What it does |
|---|---|
| `port/tools/gen.py` | writes `port/generated`: a namespace per program (`leggo`, `select` ...) with its variables as references into `pc::storage`, a wrapper that includes each module, the initial data, the table of functions |
| `port/include` | twins of `src/common/address.h`, `platform.h`, `dos.h`: the same names, made for 64 bit addresses |
| `port/src/memory.cpp` | the memory of the PC as one array; DOS memory blocks; copying |
| `port/src/clock.cpp` | timer, keyboard and mouse interrupts |
| `port/src/dos.cpp` | the calls of INT 21h, 10h, 13h, 16h, 33h that the programs use; one program starts the other |
| `port/src/video.cpp` | EGA/VGA planes with their registers, CGA and Tandy memory, palettes, page start |
| `port/src/sound.cpp` | runs the drivers; AdLib (Nuked OPL3), MT-32 (Munt), speaker |
| `port/src/host.cpp` | SDL3: window, sound output, keyboard, mouse, time |
| `port/src/assets.cpp` | the files inside of the EXE, options |

All variables stay at the offsets of the original, inside of `pc::storage`. The game depends on that: tables that are read behind their end, variables that share
memory, saves that are copies of memory. And the comparison with the original is a comparison of memory.

### Types

`int` has 32 bits here, so all integers of the sources have a type of `stdint.h`. Addresses have types of their own, see `src/PORTING.md`:
`Segment`, `NEAR_PTR(type)` (2 bytes in memory, a real pointer when used), `FAR_PTR(type)` (4 bytes). Places where the original relies on 16 bit wrap-around cast explicitly.

### Time

The programs wait by reading a variable that an interrupt changes; these are `POLLED(type)`. An interrupt that is due runs at exactly such a read. So the game
and its interrupts never run at the same time, there is only one thread, and a test can decide when a tick comes.

### Library functions

The original is assembly and calls no C library, so there is no library sort, random generator or formatting to imitate. What decides the course of the game is in `src/`:

| Function | |
|---|---|
| `sort_draw_list` (582c), a cocktail sort, also for shop goods and armies on the map | the only sort. The key is the whole entry: low byte ascending, high byte descending. `python scripts/check_port.py sort`: 1000 random lists, 548 with equal entries, same as the original |
| `random_byte`, `seeded_random_byte`, the seeds from the timer | same sequence for the same number of polls and ticks |
| unpacking of .PAC and .TAP, `scale_8_8`, `divide_long`, `multiply` of S00 | `divide_long` and `multiply` were assembly: `port/generated/s00_entry.cpp` |

Borland's `movedata` (forward copy, words first, also for overlapping areas) is `pc::copy_forward`; between video pages `pc::copy_video` goes through the registers of the card.
`int86x`, `inportb`, `outportb`, `disable`, `enable`, `MK_FP` ... are in `port/include`.

## Comparison with the original

    python scripts/lockstep.py suite --b port --jobs 6                  all scenarios of LEGGO, original in the emulator and Windows code in step
    python scripts/lockstep.py suite --prog select --b port             the same for select, legpic, intro, lboot
    python scripts/check_port.py functions                              recorded calls of single functions: memory, results, port writes, DOS calls
    python scripts/check_port.py s00                                    sound drivers: every port access and all variables; also r42

`Trazere.exe --test` takes the place of the emulator for side B (see `port/src/harness.cpp`). It has the same memory layout and stops at the same places, so
`lockstep.py` compares everything it compares for the DOS rebuild (`lockstep.md`): all variables, both video pages, DOS calls, saves, errors made on purpose.

State of 2026-12-28, no difference anywhere:

| Check | Compared |
|---|---|
| scenarios | 275 LEGGO, 29 SELECT, 48 LEGPIC, 43 INTRO, 19 LBOOT |
| `check_port.py functions` | 37084 recorded calls; 486 left out (see below); `free_unused_spell_programs` and `alloc_program_slot` are only run by their callers |
| `check_port.py s00` | 64465 calls, 17 million port accesses (`-n 600`): all songs and effects for AdLib and Roland, made-up songs, faulty devices |
| `check_port.py r42` | 116288 calls of R42 and R41 |

In real time without a window (environment variable `TRAZERE_SCRIPT`, see `host.cpp`): title, menu, creation of characters, map, loading, town, inventory, saving, a dungeon; all four video types, OPL3 and speaker.

The program compared is the finished `Trazere.exe` itself (`--test`), not a separate test build.

`python port/tools/typecheck.py` lists declarations with a plain `int`, `long`, `unsigned` or `short`: none among 11684 variables, parameters, fields, results and typedefs.

`python port/tools/offsets.py` follows the addresses through assignments, arguments and results: no 16-bit integer that holds an address is left without the type `Offset`; 245 declarations have it. What is excluded, and why, is in `offsets.txt`.

`python port/tools/int16.py` looks for computations that give another result with 32 bit than with 16 bit integers. What it still lists is harmless: addresses, and the Sound Blaster.

What `check_port.py` leaves out, each with its reason in the source: states that only the recorder has made (a town function called in a dungeon, a window pointer that points
to doors, no army near), scratch variables of the sound driver, and `load_dest_segment:offset`, which must be the same address but may be written with another segment.

## Differences to the original

* SETUP.EXE is not included. INTRO's messages in text mode are not drawn; they concern a wrong configuration, which cannot happen here.
* Sound Blaster: not supported. The driver can play samples, but the game never asks for it and brings no samples.
* MT-32: the driver sends the bytes of the original (compared), but the sound of the emulation has not been tried with ROMs yet.
* Too little free memory, read errors, write protected disks: happen in the tests only.
* Closing the window ends the game at once, without a question.

## Licences

Nuked OPL3 (`port/third_party/nukedopl.*`) and mt32emu of Munt (`port/third_party/mt32emu`): LGPL 2.1 or later. They are linked statically: whoever passes the EXE on must also make it possible to link it again with a changed
version of them, for example by passing on `port/` and `src/`. SDL3: zlib licence (`port/third_party/sdl3/LICENSE.txt`). The data files belong to the owners of the game.
