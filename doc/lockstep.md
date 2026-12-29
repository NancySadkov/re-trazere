# Lockstep comparison of original and rebuild

`scripts/lockstep.py` runs two programs, each in its own headless DOSBox-X, with the same scripted input and compares all
game data at every frame. The first difference is reported with the variable name.

## Use

    python scripts/lockstep.py pair boot --b build/leggo/LEGGO.EXE      one scenario; the MAP must be beside the EXE
    python scripts/lockstep.py suite --b build/leggo/LEGGO.EXE --jobs 3 all scenarios of scripts/scenarios
    python scripts/lockstep.py pair boot --b original --fresh --cycles 100000 --cycles-b 6000    test of the harness itself
    python scripts/lockstep.py suite --b port --jobs 6                 the Windows build (build/port/Trazere.exe) in place of side B, see windows.md; also with --prog
    python scripts/lockstep.py cross [SCENARIO..]                      saves of each program loaded by the other one
    python scripts/lockstep.py run boot --side a|b                     one program alone, recorded
    python scripts/lockstep.py compare DIR_A DIR_B                     two recorded runs (directories with record.pkl)
    python scripts/lockstep.py sites --side b --b EXE                  clock and input stops found in a build
    python scripts/lockstep.py suite fight town --cover                collect code coverage of the original (see below)
    python scripts/lockstep.py cover [LO-HI|FUNCTION] [--missing|--by-scenario]
    python scripts/lockstep.py selftest                                check sums and memory transfer

Exit code 0: CLEAN and all `expect` hold; 1: difference, crash, hang or failed `expect`; 2: wrong use or missing file.
Without `--b` the rebuild is `build/leggo/LEGGO.EXE`.

`scripts/slots.py` limits the load of the machine: over all processes at most 3 scenarios run at the same time
(`TRAZERE_EMULATOR_SLOTS`), at idle priority. More `--jobs`, or a second suite, only wait for a slot, so use long timeouts.

| Option | Meaning |
|---|---|
| `--keep-going` | report each variable once and go on (a difference that comes back later is not reported again) |
| `--fresh` | run the original again instead of using its recording in `tmp/ls/cache` |
| `--at f,g` | log calls of these functions as events in both programs |
| `--present` | compare at every `present_screen` too |
| `--cycles N`, `--cycles-b N` | emulator speed of both sides, of side B |
| `--video N` | use this video type instead of that of the scenario |
| `--verify` | check at every stop, with full dumps, that the check sums missed no change (slow) |
| `--driver-b DIR` | side B gets the sound drivers of DIR (`build/s00`, `build/r42`) in place of the original files; both sides are compared as always, only the code of the driver and its scratch variables are left out |
| `--cover` | collect code coverage of the original |
| `--out DIR`, `--keep` | output directory (default `tmp/ls/NAME`, `tmp/ls/suite/NAME`), keep the drive directories |

The output directory has `report.txt`, and in `out/` the pictures and, after a difference, the memory blocks of both sides.
When another process uses the directory, `_2`, `_3` ... is added. `game/` is only read.

## Scenario language

One command per line, `#` starts a comment. Numbers are decimal or 0x. `print` shows hexadecimal numbers. Variables have the
names of `src/leggo` with fields and indexes: `heroes[1].hp`, `party_mob.x`, `var+3`.

| Command | Meaning |
|---|---|
| `set load FILE` | start with this save file; also found in `scripts/scenarios` and by name in `scripts/scenarios/saves` |
| `include NAME` | the commands, files and options of another scenario, at this place |
| `set video N`, `set sound N`, `set locator N` | 0 CGA, 2 Tandy (the machine type is set by itself), 6 EGA, 7 VGA, 8 MCGA (default); 0 AdLib (default), 1 Roland, 3 speaker, 4 none; 0 keyboard, 1 mouse |
| `set party PICTURE HOME..` | new party with this fourth picture byte and four home places, or `NAME/REST:HOME` |
| `set at F..`, `set stop KIND..`, `set every N`, `set cycles N`, `set timeout SECONDS` | log functions; also stop at site, present, sound, dos; compare every N frames |
| `file NAME FILE` | put a file into the drive |
| `wait N`, `wait idle`, `wait exit` | N frames (ends early when the game waits for input); until the game waits for input; until it ends |
| `until VAR OP VALUE [max N]` | run until it holds. OP: `== != < > <= >= & !&` |
| `expect VAR OP VALUE` | must hold on both sides |
| `key NAME..`, `hold KEY TICKS` | `a` `1` `f1` `esc` `enter` `space` `capslock` `lalt` `rshift` `kpstar` `numlock` ... |
| `key 0xNN..`, `press KEY..`, `release KEY..` | by scan code; down only; up only |
| `buttons N X Y` | mouse to this place with the buttons N held: 0 none, 1 left, 2 right, 3 both |
| `click X Y`, `click AREA[n] [DX DY]`, `move ...` | screen place, or centre of (or place in) a click area such as `town_regions[4]` |
| `poke VAR = VALUE..` | on both sides; `@VAR2` copies a variable |
| `pokeb VAR = VALUE` | on side B only: proves that a difference is found |
| `call FUNCTION arg=value..` | call a routine from the wait loop, also one that does not return |
| `town N`, `dungeon D [LEVEL ROOM CELL]` | party to site N; start dungeon D (0-6) |
| `savefile FILE [KEEP]` | at the end the game must have written FILE (`LEGEND01.SAV`); the one of the original is kept as `saves/KEEP.sav` |
| `shot NAME`, `snap NAME`, `print VAR..`, `every N`, `repeat N` ... `end` | PNG; memory blocks; values; compare every N frames; loop |

### Failing DOS calls

| Command | Meaning |
|---|---|
| `fail OP [FILE] [skip N] [times N] [HOW]` | from now on calls of this kind fail on both sides. OP: `open create close read write delete free alloc disk` (`disk` = INT 13h). FILE: the name without extension; its last four letters are compared, for calls with a name. `skip N` calls go well first, then `times N` fail (1; 0 = always). HOW: `code N` DOS error (default), `short N` at most N bytes are done, `sectors N` free sectors are reported, `critical` INT 24h is called first |
| `fail off` | no more failures |
| `missing FILE..` | opening these files fails |
| `diskfull [SHORT [SECTORS]]` | every write comes back short and that many sectors are free |
| `set fail ...` | the same before the program starts |

A scenario fails if a `fail` command was never used by the game. Failed calls have bit 7 set in the event list.
Scenarios with these commands use another build of the gate (`/dFAULT`), all others the old one.

## What is compared

All data segments, the variables in the code segment (by name, through the MAP), the BIOS cells the game uses, the allocated
blocks (save block, work buffer, sound driver, music), 256 KB video memory, the palette, the sequence of events (frames,
presents, DOS calls, sound driver commands, each with its tick) and all files the game writes.
`scripts/lockstep_ignore.txt` lists what is not counted, with reasons.

## How both sides stay in step

`LSGATE.COM` (`scripts/scenarios/lsgate.asm`) loads the game and stays resident. No hardware interrupt reaches the game. Time
passes only when the game asks for it: an INT 3 sits on every instruction that reads `tick_countdown` or `page_flip_pending`
(one read = one timer tick) and `last_scancode` or `pointer_button_state` (16 reads = one tick; 32 without input = the game
waits for input). The gate then calls the timer interrupt of the game and delivers keys and mouse. So the emulator speed and the
speed of the code do not matter. DOS memory comes from a fixed area, so both sides have the same segments.

At each stop the gate computes a check sum of every 4 KB page; only changed pages are fetched.
`selftest` tries 800000 small changes of pages, then runs the game with pokes and compares full dumps at every stop. The stack
is left out there, because the gate uses it after it has made the sums.

## Code coverage

With `--cover` the gate puts an INT 3 on the start of every basic block of the original (1000:0000-ca2f, 4963 blocks from
`ghidra/out/LEGGO.asm`: function heads, labels, the instruction behind a jump or return). It is removed at the first hit.
Left out: data in the code segment, and 74b0, an instruction that the program patches. Blocks that begin with a stop of the
harness are counted there.

`suite --cover` runs only the original; `pair --cover` compares too, without reading or writing the recording. The hits go to
`build/cover.json` with the names of the scenarios. A run replaces the earlier hits of its scenario, or only adds to them when
it did not reach its end. Several processes may write at the same time.

`cover` gives the percentage of each function and the total, `--missing` the blocks that never ran (address, first instruction,
comment of the function), `--by-scenario` the blocks of each scenario and how many only it reaches. Scenarios outside
`scripts/scenarios` count only with `--all`. Executed does not mean checked: only a `pair` compares.

## What the rebuild must provide

* `LEGGO.MAP` beside the EXE with public names. No special exports, also not for `restart_at` or `program_loop`.
* `tick_countdown`, `page_flip_pending`, `last_scancode`, `pointer_button_state` in S1000, `volatile`, read through
  `MOV AX,seg / MOV ES,AX / op ES:[..]` (Borland C does this) and read as often per loop as in the original. One read more or
  less shows as a different tick.
* Data segments at the original distances from the program start.
* A name that is a view into another variable: `#define name (*(T far *)((T far *)&base + N))` in `globals.h`.

A function without a body is INT 3 / RETF; the report then names the stub. For a crash or a hang it gives registers, function,
possible callers and the last events.

## The other programs

Scenarios in `scripts/scenarios/select`, `legpic`, `intro`, `lboot` run these programs:

    python scripts/lockstep.py pair select/rename
    python scripts/lockstep.py suite --prog select --jobs 2
    python scripts/lockstep.py sites --prog legpic --side b

`scripts/lsprog.py` describes each program: arena, video mode before the start, where it waits. `lsgate.asm` is assembled
with `/dMULTI` for them; without it nothing changes for LEGGO. Differences that do not count: `lockstep_ignore_KEY.txt`.
INT 10h calls are compared too (event VIDEO).

| Program | Clock | Notes |
|---|---|---|
| SELECT | one tick per `update_screen` | |
| LEGPIC | one tick per read of 0000:04F6, which the gate counts down in the place of LBOOT | |
| INTRO | none, compared at every DOS and BIOS call | the check number belongs to the emulated machine (`ROUTE` in lsprog.py) |
| LBOOT | that of the program it has started | DOS memory is real, the stops of each program are set when LBOOT starts it |

`--cover` works for SELECT, LEGPIC and INTRO (`build/cover_KEY.json`, code segment 1000 only), not for LBOOT.

While a program started by LBOOT runs, its own variables are not compared (they have other places), but the save block, video
memory, palette, shared BIOS cells and events are.

| Command | Meaning |
|---|---|
| `set config LINE..` | write LEGEND.CFG; `ROUTE=ok` is the right number |
| `set missing FILE..`, `remove FILE` | the drive does not have these files; a file disappears now |
| `set machine NAME` | machine type of the emulator |
| `set rebuilt PROGRAM..` | LBOOT: side B starts the rebuilt version of these programs, otherwise the original |

## Limits

* `--driver-b`: the code of the drivers has another layout, so only their data are compared, at the offsets of the original (`DRIVER_CODE` in `lockstep.py`).
  `unpac_*` is left out too, since the rebuilt R41.PAC and R42.PAC are packed in another way. The port accesses are compared by `scripts/check_driver.py`, not here.
* Real interrupts in the middle of drawing, loading or the sound driver never happen here.
* The memory allocation is that of the gate. Too little memory is tested only by `fail alloc`.
* When a read or close error is repeated the original leaves a word on the stack and later jumps to a random place (see the comment at
  `load_file`). This cannot be compared; the rebuild tries again as intended.
* Overflow of the stack is not looked for; the stack is not compared.
* Tandy (video 1 to 3) runs in the emulator with `machine=tandy`; the pictures are made from B800. Pictures for video 6 and 7 have approximate colours; the
  comparison uses the raw memory.
* In the scenarios of LEGGO the gate takes the place of INTRO, SELECT and LBOOT, with the party BERT, LILY, SLIM, ZOG.
* The check sums could miss a change in theory (32 bits per page).
* AL is not compared for the driver commands 3 (stop all) and 0Ah (close), which do not use it (S00: 0225, 0397), nor for INT 13h function 0 (reset).
* Recordings are made again when scenario, options, original or gate change. After a change of `lockstep.py` itself that alters
  the recorded data, raise `VERSION`.

## Scenarios

`boot` map running alone, `walk` map and a town, `town` pages and shops, `dungeon` walking, map, commands, `fight` battle with an
army, `inventory`, `mixing`, `save` (and load), `load` (`town1.sav`, written by the original), `vga16` (video 7, Roland),
`cga` (video 0, speaker), `ega` (video 6). Others: see the first line of each file. Groups by name:
`disk_` failing DOS calls, disk requests, too little memory; `sound_`, `video_` the same tour with every driver and display;
`input_` keys, pointer, names; `boss_` the bosses fought to their death; `play_` long pieces of play.
`battle_` corpses after a battle, edges of the battlefield; `*_seldom` ways found with `cover --missing`, written by `gen_seldom.py`; `*_rare` the ones that need made-up records; `scene_NN` all animations of a picture (`gen_scene.py`);
`mon_every`, `item_class`, `item_orders` every monster, every thing with every class, every order. A save name may be written by one scenario only: a second one runs at the same time and overwrites it.
`boss_` and `play_` are recorded by `gen_play.py`, a simple player that looks at the memory of the original and writes down its
commands. `lockstep.py cross` proves that both programs can load the saves of the other.
What is not reached, and why: `doc/coverage.md`; the current list: `lockstep.py cover --missing`.

## SETUP

SETUP is no part of `lockstep.py`: it has no clock and no frames, only questions. `scripts/setup_check.py` runs original and rebuild with the same keys and
compares the text screen, cursor and video mode at each key, all DOS calls (order, file names, written data, results, and a sum of the screen at that moment),
the exit code and the files of the drive.

    python scripts/setup_check.py                      all scenarios of scripts/scenarios/setup
    python scripts/setup_check.py modify_all -v        one, with its screens and DOS calls
    python scripts/setup_check.py full_hard_disk       the installation (all scenarios full_*)
    python scripts/setup_check.py --units [NAME]       functions in Unicorn: pkware machine video ports environment
    python scripts/setup_cover.py [SCENARIO..] [-v]    which code of the original the scenarios run; list in build/setup_cover.json

`SKGATE.COM` (`scripts/scenarios/setup/skgate.asm`) starts SETUP, answers int 21h/07h and 0Bh with the keys of the scenario, lets DOS calls fail and writes the log.
The commands of a scenario are in the docstring of `setup_check.py`. A scenario whose keys run out ends with exit code 254 and counts as different.
Not compared: segments, sizes of memory blocks and the time. SETUP itself always ends with exit code 1.

The delivered program never starts its installation: four places of the EXE were changed. For the scenarios `full_*` `scripts/setup_full.py` makes a copy of the
original, `build/setup_full/ORIGINAL.EXE`, with the code from before the change at these places (all other bytes are the original ones), and it runs against
`build.py setup --full`. Of `run_configuration` 79 bytes were lost: 67 are the code of the rebuild with the addresses of the original, 12 are NOPs, because the piece was
longer than what is needed. The real installation disks are missing; the script makes archives in the format of the program (.TZF), packed by `implode` of the original, and
images of floppy disks. The files on the disks are compared one by one.
`SKGATE.COM` answers the check of the original disk (int 13h, track 39), changes the disks (`swap:a2`), sets variables (`poke`) and calls functions that nobody calls (`call:`).
The network redirector of DOSBox-X must be off: it takes file handle 0 of a floppy file for one of Windows and hangs. DOSBox-X does not rename volume labels
by int 21h/17h; the gate deletes and creates them instead.
