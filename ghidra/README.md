# Legend / The Four Crystals of Trazere: Ghidra project

Open `trazere.gpr` in Ghidra 12.1.3. The text exports are in `out/<PROGRAM>.asm` and `out/<PROGRAM>.c`. `out/<PROGRAM>.seg.c` is the same C with the segment of each far access marked (`*@4176@p`); it is the basis of the C rebuild in `../src`.

| Program | What it is | Functions |
|---|---|---|
| LBOOT.exe | Loader. Runs LEGPIC, SELECT and LEGGO in turn | 5 |
| INTRO.unp.exe | Checks LEGEND.CFG against the machine, loads the sound driver | 6 |
| LEGPIC.unp.exe | Title pictures | 22 |
| SELECT.unp.exe | Character creation | 64 |
| LEGGO.unp.exe | The game | 559 |
| SETUP.unp.exe | Configuration program | 401 |
| S00.BIN, R42.BIN | Sound driver code | 142, 24 |

The five `.unp.exe` files are unpacked copies in `bin/` (LZEXE 0.91; SETUP was PKLITE).
Ghidra segment = file segment + 1000h. In LEGGO, code is 1000:0000-ca2f and DS is 34bf.

## Compiler and overlays
- SETUP is Borland C++ 2.0, small model. The startup object `C0S.OBJ` matches byte for byte only for 2.0;
  TC 1.01, TC 3.0, BC 3.0 and BC 3.1 do not match. 121 `CS.LIB` modules match.
- All other programs are hand-written 8086 assembly that passes values in registers.
- There is no overlay manager (no VROOMM code, no FBOV data). LBOOT runs separate EXEs, and
  the `.BIN` files are drivers loaded at run time.

## Rebuilding
- `./build.sh` re-applies `maps/` to all programs and rewrites `out/`; `./build.sh "LEGGO*"` does one. Close the project in Ghidra first.
- `./import.sh` creates the project from nothing (move `trazere.gpr` and `trazere.rep` away first) and builds twice; about 5 minutes.
- `tools/try.sh <outDir> <KEY> <lo> <hi>` tests map edits on a private copy of the project and prints wrong lines.

The files in `maps/` are the source. A rebuild overwrites hand edits in Ghidra to anything they cover.

| Files | Contents |
|---|---|
| `*.names`, `parts/*.names` | `f addr name - comment`, `l` label, `d addr name type comment`, `s size name - fields`. Later files win |
| `sigs/KEY_*.sig` | `F addr` starts a function; `r` return value, `p` argument, `v` local, `e addr CONST` constant used by an instruction |
| `types/KEY_*.types`, `COMMON*.types` | `enum`, `c NAME value` constant, `s` struct, `u` union, `t` typedef |
| `KEY.expr` | names for numbers that only the decompiler shows: `address[,address] or *`, old text, new text (see below) |
| `.tables` `.volatile` `.data` `.bss` `.funcs` `.seeds` `.ss` | jump and call tables, variables changed by interrupts, data inside code, memory past the file image, entry points, value of the stack segment |

Generated, do not edit: `*_hw.*` (`tools/gen_int_equates.py`: interrupts, ports, segments) and `LEGGO_words.types`
(`tools/gen_tables.py`: words, items and the spells items cast, read from the game's tables).

In a `.sig` file, a second `v` line with the same key names the next variable that shares the key. A comment starting with `export:`
marks a name Ghidra cannot store: it appears in `out/*.c`, but in the Ghidra window that variable keeps its generic name.
The same goes for some constants: `scripts/Dump.java` puts their names into `out/*.c` only.

**Numbers Ghidra cannot show as constants** (masks of byte registers, sums folded into the address of another variable, shared tails)
get their names after the export: `tools/constnames.py` replaces the texts listed in `maps/KEY.expr` in `out/KEY.c` and `out/KEY.seg.c`.
It evaluates both texts with the constants, structs and variables of `maps/` (`tools/cexpr.py`) and prints `ERR expr` if the values differ or the
old text is gone. A `~` before the old text switches the check off; the comment above says why. In a function that runs into another one,
constants come from the other one by itself. `KEEP_HIGH_BYTE | n` is a mask `n` of the low byte only (`AND AL,n`); `X_DIMS >> 8` is the high byte (rows)
of a register pair loaded with one constant.

`build.sh` should print no `ERR`, `NOVAR` (name without a variable) or `MERGED` (wrong C) lines.

Checks: `tools/swcheck.py` switches and warnings, `tools/symcheck.py KEY [-s|-l]` what is still unnamed (`-l` with the lines), `tools/small.py` small numbers,
`tools/gen_header.py -l` mistakes in the map files. `tools/gen_header.py` without `-l` writes `out/KEY.h`: #defines, enums, structs, globals, prototypes.

## Ghidra 16-bit problems handled by `scripts/BuildMap.java`
- **Jump tables**: dense tables and Borland's sparse form (value list followed by target list) get explicit overrides
  in every function that reaches them. Sparse switches list their case values in a comment.
- **Register calls**: the stock model says SI, DI, BP, ES and the flags survive a call, which deleted live branches.
  Assembly functions use the convention `__asm16` (`maps/asm16.xml`).
- **INT calls**: the stock model says BX, CX, DX, ES and carry survive, so DOS error checks tested an old carry.
  Each INT gets an `__int_*` prototype with the registers that service reads.
- **Interrupt-changed variables** are volatile; otherwise wait loops disappear.
- **Constants and some locals never showed**: Ghidra hashes a real-mode address differently in Java and in the native decompiler, so equates
  and hash-stored locals never match in 16-bit programs. `scripts/SegHash.java` computes the hash the decompiler expects.
- **Several return registers** are declared as one struct per function, such as `CombatStats`.
- **Data segment**: Ghidra assumes DS never changes, but the assembly programs switch it all the time, so globals got the wrong names.
  `scripts/SegFlow.java` works out DS and ES for each instruction. Functions that return with another DS get a convention ending in `_sets_DS_xxxx`.
- **Merged variables**: a name forced on a register can cover two values that are alive at once, which gives wrong C.
  `scripts/MergeCheck.java` finds these; the names are then attached to the single values (`BYHASH` in the build output).
- **Jumps to another function** (shared tails, restarted main loops) are shown as a call followed by return, instead of a copy of the target.
- **Case labels turned into functions** by analysis are turned back.

## What is left
- Every function, argument and local variable has a name in `out/*.c`; no value is an unexplained inherited register.
- Numbers printed as plain numbers (`tools/symcheck.py`): 0 in all eight programs, Borland's library in SETUP included. Each value
  counts once per function. Not counted: 0-9, moves by whole bytes (`>> 0x18`), and 10h, 80h, ffh, ffffh, 7fh, fh, f0h, which are masks of a sign,
  a byte or half a byte in most places. In LEGGO those that are a quantity of the game (item, state, colour, count) have names too;
  `tools/small.py` lists the rest.
- No table is shown by a raw offset.
- `portrait_buffer` (SELECT) and `frame_buffer` (LEGPIC) are declared with their first row only; the comment gives the real size, the C uses it.
- Two builds in a row give the same code; only the order of the decompiler's warning comments can change.
- SETUP 889c is an indirect jump through a pointer (the printf float hook), not a switch.
- "Removing unreachable block" remains in LEGGO, SELECT, S00 and SETUP: constants fixed by the entry point,
  32-bit compares merged into one, or code that can never run.

## Checked in the emulator
Run `bash work/emu/start.sh` in the background (no window, no sound), then `bash work/emu/up.sh`, which goes
to the overland map. `work/emu/call.py` calls real LEGGO routines with chosen registers. It uses the copy in
`work/emu/game`; `game/` is untouched.

| Mechanic | Result |
|---|---|
| ROUTE fingerprint | INTRO accepts LEGEND.CFG only when ROUTE is the CRC computed for this machine |
| Starting stats | 32 of 32 match: class base + average modifier of the chosen elements, truncated toward zero |
| SELECT hand-over block | The end marker (FC) after the fourth name is missing, as read from the code |
| Random generator, stat bonus | 20 of 20 each |
| Attack, defence and damage | 150 of 150 random cases match a separate Python model |
| Item charges | 40 of 40: 20% wear chance, shared by all items of a type |
| Lethal spell damage | Cut to 1/8 on ordinary monster types; full on types with flag 80h |
| Cheat | Runemaster home place `tagone`, `tagtwo` or `taggod` |
| Luck save | 48 of 48 match the formula in the comment of `apply_damage` (4562) |
| Party retreat bug | Only the active hero loses the planned path; the others keep theirs (1eac) |
| Disrupt bug | A hero is handled as a monster: 10 of 10 (81ad) |
| Dropping quest items (1d34) | In town the amulet (39h) goes back to its start, corpse and battle key stay, the mystic item (59h) vanishes. Not tested in a dungeon |
| Clock | 2 minutes per frame; midnight armies are missed in 2 of 32 frame phases |

Everything else in the comments comes from reading the code. Comments marked UNSURE are guesses.
