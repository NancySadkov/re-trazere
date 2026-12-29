# Legend / The Four Crystals of Trazere: the programs in C

| Directory | Program | What it does |
|---|---|---|
| `intro` | INTRO.EXE | reads LEGEND.CFG, checks the machine, leaves the configuration at 0000:04F0 |
| `lboot` | LBOOT.EXE | loads the sound driver, owns the timer (54.6 Hz) and starts the other programs |
| `legpic` | LEGPIC.EXE | title pictures and animations, menu, loading of a saved game |
| `select` | SELECT.EXE | creation of the four characters |
| `leggo` | LEGGO.EXE | the game |
| `setup` | SETUP.EXE | configuration: writes LEGEND.CFG; also the installation, which the delivered program never starts |
| `s00` | PACS\S00.BIN | sound driver for AdLib, Roland MT-32 and Sound Blaster samples |
| `r42` | PACS\R42.BIN, R42.PAC, R41.PAC | sound driver for the PC speaker, with its songs and effects |
| `common` | - | code that is the same in several programs |

Rules for the code: `PORTING.md`. Comparison with the original programs: `../doc/lockstep.md`.

The same files are also compiled into one Windows program, `build/port/Trazere.exe` (`python port/build.py`): see `../doc/windows.md`.

## How the programs work together

TRAZERE.BAT runs `INTRO`, then `LBOOT`:

    INTRO    LEGEND.CFG -> 0000:04F0 ...; video type FFh when the check number (ROUTE=) belongs to another machine
    LBOOT    ends at once when the video type is FFh (bit 7)
             loads S00.BIN + music, or R42.BIN (speaker); allocates the save block (F00h paragraphs), first word = ABCDh
      LEGPIC   title, animations, menu: new game, or LEGEND0n.SAV into the save block
      SELECT   only when no game was loaded: the characters into the save block
      LEGPIC   only after SELECT: the block is no longer new, so just the first picture (the story)
             ends the music, gives the timer back, frees driver and music
      LEGGO    the game, with the party or the saved game in the save block
             ends with AL as EXEC has left it (not the exit code of LEGGO)

Memory that all programs share (`BiosCommArea bios_comm`, 0000:04F0):

| Address | Content |
|---|---|
| 04F0 | video type: 0 CGA, 2 Tandy, 6 EGA, 7 VGA (8 MCGA: LEGGO only), FF = check failed |
| 04F1 | pointer: 0 keyboard, 1 mouse |
| 04F2 | sound: 0 AdLib, 1 Roland MT-32, 3 speaker, 4 none (2: speaker instead of a card) |
| 04F3 | video mode before the start |
| 04F4 | segment of the save block |
| 04F6 | countdown that the timer interrupt of LBOOT brings to 0; LEGPIC waits for it |

## Build

    python scripts/build.py leggo          build/leggo/LEGGO.EXE + LEGGO.MAP
    python scripts/build.py select         the same for select, legpic, intro, lboot
    python scripts/build.py s00            build/s00/S00.BIN
    python scripts/build.py setup          build/setup/SETUP.EXE + SETUP.MAP, then compares its code with the original (`--full`: see below)
    python scripts/build.py r42            build/r42/R42.BIN (for LBOOT), R41.PAC and R42.PAC (dungeons and map of LEGGO)

`build.py` reports missing functions and compares the data of the new program with the original. The rebuilt programs can
replace the original ones one by one. They are larger; LBOOT finds the others by name in the current directory.

`types.h consts.h globals.h protos.h abi.json` and the data modules (`gamestat.c`, `fonts.c` ...: all that are neither A nor B in `modules.txt`) of each program were generated from the Ghidra project by
`scripts/gen_src.py KEY` (tables: `scripts/segs_KEY.txt`, `extra_KEY.names`, `abi_KEY.txt`). Do not edit them.
The code of the four small programs lies behind the data; `start.asm` fixes the order of the segments, so that all data has the
same distance from the program start as in the original.

SETUP is an ordinary program: small model, linked with Borland's `C0S.OBJ` and `CS.LIB` (`scripts/setup_build.py`), no fixed addresses.
The original was made with the same compiler (options `-G -O -Z -y`), so most functions compile to the same bytes. After it was compiled, somebody changed
four places in the original to turn the installation into a configuration program (`run_configuration`, `configure_options_full`, `check_original_disk`,
`write_config_file`). The build does the same as the changed program; `--full` (`FULL_INSTALL` in `setup.h`) builds the installation as it was before,
into `build/setup_full`. The original code under the change in `run_configuration` is partly lost, so there it is a reconstruction.
`shared.asm` holds the variables whose order matters, because the original writes behind the ends of two tables.

The sound drivers are raw binaries: one segment for code and data, no relocations, entry at offset 0. The callers reserve a fixed size,
2F8h paragraphs for S00 (12160 bytes, all used in the original too) and 18Dh for the speaker driver (6352 bytes, 6350 used). `scripts/build_driver.py`
places the segments as `modules.txt` says: the data at the offsets of the original, the code in the gaps between them. When a gap is too small it says by how much;
then move a module in `modules.txt`. The rebuilt files have the lengths of the original ones and can replace them one by one.

## Checking

    python scripts/check.py all                              each function of LEGGO against the original on recorded calls (needs `build.py leggo -t`)
    python scripts/check_driver.py s00                       sound driver against the original in Unicorn: same calls, same port accesses and variables; also r42
    python scripts/magic.py                                  numbers without a name in the C sources (0-9 are not counted, nor the files with only tables listed there); should be 0
    python scripts/lockstep.py suite --jobs 3                all scenarios of the game, original and rebuild in step
    python scripts/lockstep.py suite --prog select --jobs 3  the same for select, legpic, intro, lboot
    python scripts/setup_code.py                             SETUP: machine code of each function against the original (-v: listing of the differences)
    python scripts/setup_check.py                            SETUP: all scenarios, screens, DOS calls, files and exit code of both programs
    python scripts/setup_check.py --units                    SETUP: the functions that were assembly, on made-up machines and data
    python scripts/setup_cover.py                            SETUP: which functions of the original the scenarios run
    python scripts/lockstep.py cross                         each program loads the saves of the other
    python scripts/content.py report                         which triggers, rooms, monsters, items, spells, scenes... the scenarios have tried, against the lists in the data of the game

After a change of the save format, the level store or the town pages run `suite` with `save_*`, `load`, `story_*` and `cross` first:
they start from the saves of the key moments in `scripts/scenarios/saves`. What the scenarios do not reach: `../doc/coverage.md`.

State of 2026-12-28, all with the same code: 275 of 275 LEGGO scenarios, 29 SELECT, 48 LEGPIC, 43 INTRO and 19 LBOOT scenarios CLEAN; 24 saves
loaded crosswise; `check.py all` 37351 of 37351 calls equal. 8 functions have no comparable recorded call (listed at its end); scenarios run them.

Sound drivers: `check_driver.py` S00 152908 calls (7088 of them to the functions that nothing calls) with 27 million port accesses, R42 and R41 68159 calls each, no difference (all songs and effects of the
game, made-up songs and sample banks, random calls, faulty devices); all 275 LEGGO scenarios with `lockstep.py --driver-b` CLEAN.

Known difference: `load_file` tries again after a read or close error; the original jumps to a random address there.

SETUP: 123 of the 135 functions of the program have the same code as the original, 126 with `--full`. The others are the four changed ones, C versions of assembly
(`machine.c`, `route.c`, `video.c`), `port.c` (another compiler), `count_loops_per_tick` and `choose_install_drives` (one load more in the original).
All 172 scenarios and all function tests are equal. Its errors are kept and marked "original bug" in the sources. The most important one: after the check number is
computed, int 24h points to the video BIOS, so a write-protected disk is not reported; and "configuration file has been updated" appears even when writing failed.
The installation runs in both programs too: 111 of the scenarios (`full_*`), from the original with the four changes taken back (`scripts/setup_full.py`)
and with archives made for the test, because the real installation disks are missing. All scenarios together run 142 of the 152 functions of the original
(`scripts/setup_cover.py`). The others: `implode` with its 6 helpers, which nobody calls (function tests only), and three empty interrupt handlers.

## Modules

`common`: `calls.asm` interrupts with a register structure, `dos.c` DOS and BIOS calls, `pac.c` .PAC files, `picture.c` XOR frames,
conversion for CGA and Tandy, text, `vga.c` page start and display status. The modules are compiled with the `program.h` of the
program, because the tables they use are variables of that program.

`intro`: `intro.c` configuration, Roland set-up, messages; `machine.c` check number of the machine.

`lboot`: `lboot.c` everything but EXEC, which is in `start.asm` (it must keep SS:SP in the code segment).

`legpic`: `legpic.c` order of the pictures, menu, loading, text; `tap.c` animations; `screen.c` output for each video type.

`select`: `select.c` main loop and buttons; `portrait.c` portrait, name, weapon, scrolling; `rename.c` line editor; `stats.c` values;
`pointer.c` mouse, keys; `cursor.c` pointer picture, page change, wait for the screen; `screen.c` pictures and text.

`leggo`: the first lines of each module say what is inside; the link order is in `leggo/modules.txt`.

`setup`: `setup.c` start, menus, directories, copying of files; `romcode.c` its encrypted routines; `texts.c` texts, menus and tables of disks and files (`tables.h`); `drives.c` drives and requests for disks; `shared.asm` variables in a fixed order;
`dialog.c` menus, keys, input; `screen.c` text boxes, text panel, critical errors; `window.c` windows and line breaks; `progress.c` colours, copy window; `expand.c` `$variables$` in texts;
`config.c` LEGEND.CFG; `route.c` check number of the machine; `machine.c`, `speed.asm`, `video.c` machine, speed, video cards. For the installation: `archive.c` .TZF files,
`rules.c` what to do with each file, `label.c` volume labels, `explorer.c` Tandy desktop, `protect.c` protected track, `explode.c` `implode.c` `pktables.c` PKWARE library
(`implode` is not used). `port.c` is not used either.

`s00`: `entry.asm` entry (function in AH), own stack, a tick that comes while a function runs, arithmetic; `api.c` the 14 functions; `songs.c` stop and query of songs;
`midi.c` sequencer for MIDI files, also packed ones; `adlib.c`, `roland.c` the events of a song on each device; `opl.c` voices, `oplslot.c` registers of the
operator slots, `oplvoice.c` their parameters at the start,
`oplport.c` frequencies and port, `oplinit.c` search and reset of the AdLib card; `mpu.c` MIDI interface; `effects.c` scripts for samples and `sb.c`
Sound Blaster (the game has no samples); `unused.c` functions that nothing calls, in the original either (one more is `opl_set_slot_param` in `oplslot.c`); all of them are
in the BIN and in the test. Variables: `apidata.c songdata.c opldata.c oplstate.c scales.c sbdata.c bankdata.c`. Only tables: `timbres.c` AdLib timbres of the start, `notes.c`
frequency numbers, `rates.c` sample rates.
The song that is being played is passed in SI (`midi.h`).

`r42`: `entry.asm` tick at offset 0, init at 4; `mailbox.c` the bytes 8 to 0Bh with which the game asks for songs and effects; `player.c` requests, tempo,
choice of the voice that sounds; `music.c` opcodes of the songs, envelope, slides, arpeggio; `effects.c` opcodes of the effects; `speaker.c` ports.
Variables: `state.c`, `voices.c`. Only tables: `notes.c` arpeggios and timer divisors, `instrum.c` instruments; `songs.asm` songs, `sounds.asm` effects. R41 and R42 are the same but for the song table.
The voice is passed in SI.
