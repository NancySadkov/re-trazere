# Porting LEGGO.EXE from assembly to C (Borland C++ 2.0)
The C in src/leggo must do exactly what the 1992 code does: same memory, same port writes, same DOS calls.
Original bugs are kept (comment them). Code must be readable: this source is the final product, not decompiler output.

## Inputs
- `ghidra/out/LEGGO.asm`      the truth, one block per function with comments and all callers
- `ghidra/out/LEGGO.seg.c`    decompiled C with names; `*@4176@p` = access in segment 4176, `@ES@`/`@?@` = segment only known at run time, unmarked = main
  data segment. Lines starting with `//` are tool data: strip them (`grep -v '^//'`). Good draft, but check every flag, sign, carry and shared tail in the asm.
- `src/leggo/types.h consts.h globals.h protos.h handlers.h` generated: all structs, constants, variables, prototypes, routine numbers. Do not edit them; if a
  prototype is wrong or impossible, say so in your report (or, if it blocks you, tell exactly what you need).

## Rules
- Names, prototypes, constants and enums come from the headers. No magic numbers when a constant exists. Structs instead of casts wherever possible.
  A short comment above each function (from the asm header line, shortened; no addresses needed there except the original one: `/* 2634 ... */`).
- Integers have the types of `src/common/stdint.h`: `int16_t`, `uint16_t`, `int32_t`, `uint32_t`, `int8_t`, `uint8_t`; `bool8` for flags, `char` for text only. No `int`, `long`, `word`, `byte`.
- Addresses are never integers. `src/common/address.h` has the types: a segment number is a `Segment`, a near pointer inside of a struct or table `NEAR_PTR(type)`,
  a far pointer there `FAR_PTR(type)`. To make them: `FARPTR(type, segment, offset)`, `DATA_PTR(type, offset)`, `SEGMENT(paragraph)`; to take them apart: `DATA_OFFSET(p)`, `POINTER_SEGMENT(p)`,
  `POINTER_OFFSET(p)`, `PARAGRAPH(segment)`. The offset alone is an `Offset` (a place in a segment, table or buffer), not `uint16_t`; `python port/tools/offsets.py` finds those that are not. The Windows build has a twin of the header (`port/include/address.h`).
- Variables that an interrupt changes while the program waits are `POLLED(type)`.
- Medium model, stack segment != data segment. `T *p` is a near pointer into the main data segment only. Never pass `&local` to a near pointer; locals and everything
  outside the main data segment need `T far *`. `FARPTR(type, segment, offset)` builds one. Pointers in far data and segments kept in variables
  (`work_buffer_segment`, `save_block_segment`, `draw_target_segment`...) also go through FARPTR. SEG_BACK_BUFFER etc. are segment constants.
- No string literals, no static or initialised variables, no new globals: the data segment must stay byte-identical. Strings needed are already globals.
- Structs are returned by value: `hit = hit_test_rects(17, dungeon_hot_areas); if (!hit.none) ...`; `f().field` works. bool8 results are the flags named in the comments: 1 = flag set.
- C89, declarations at the start of a block, int = 16 bit, `char` signed. byte arithmetic is promoted to int: cast back where the original wraps ((uint8_t)(a + b)).
  16x16->32 needs `(uint32_t)a * b`. Rotate/carry chains: write what they mean, not bit by bit.
- Handler tables hold the ORIGINAL routine numbers (0x19da...). Dispatch with a switch over the H_... constants of handlers.h in a small static function.
- Code that jumps into another function's tail: call that function, or make a shared static helper. A `JMP function` is `function(); return;`.
- Places that reset SP and restart a main loop (never return): run_dungeon -> dungeon_frame_loop, resume_dungeon_view, enter_inventory_screen, inventory_poll_loop, town_input_loop, town_reenter_after_modal,
  return_to_town_after_dungeon, overland_main_loop, overland_frame_loop. Falling into or jumping to one of them from another function = `restart_at(AT_...)` (list in leg.h).
  The function itself contains the endless loop in C. AT_ exists for: DUNGEON_FRAME=dungeon_frame_loop, DUNGEON_VIEW=resume_dungeon_view, INVENTORY=enter_inventory_screen,
  INVENTORY_POLL=inventory_poll_loop, TOWN_INPUT, TOWN_REENTER, TOWN_AFTER_DUNGEON, OVERLAND=overland_main_loop, OVERLAND_FRAME.
- Self-modifying code (a patched opcode or operand inside the code) becomes a parameter, or a test of the variable that decided the patch.
- Ports: outportb/outport/inportb (dos.h). Interrupts: int86/int86x need near structs in the main data segment: do not use them; use geninterrupt with _AX... pseudo registers
  (load them last, plain values only, one after another; _DS changed? save it: `push ds` via asm is not available, so use the helpers of dosio.c instead of touching _DS).
- Blit loops: plain far pointer loops are fine; load segment+offset once, keep the loop simple. Speed matters a little (a frame has 110 ms on a 386): no far calls per pixel.
- No inline `asm`. Borland 2.0 bugs: avoid huge expressions with mixed char/long; `switch` on byte is fine.

## Compile and check (use your own output directory, always)
    python scripts/build.py leggo -o build/w1 -m mymod1,mymod2          (modules = src/leggo/<name>.c, max 8 letters; stubs for the rest)
    python scripts/check.py -o build/w1 2a10 -v                           one function against the original on up to 40 recorded calls
    python scripts/check.py -o build/w1 2a00-33ff                         a range (functions without a body are 'stub')
    python scripts/check.py -o build/w1 2a00-33ff --deep                  called functions of your modules run in C as well
check.py starts both versions with the same recorded memory and registers and compares all memory, results, ports and DOS calls. By default called functions run in the
ORIGINAL code, so a difference is in the function under test (or in the arguments it passes: -v lists the calls). "end: original goto X" = the original jumped to a main loop.
- `BAD`: fix the C until it is ok. Only if the difference is proven harmless (e.g. a leftover register stored by the original), add a line `function variable reason` to scripts/check_ignore.txt.
  Result fields are ignored with `function =field reason`.
  `function !SI=500a reason` leaves out the recorded calls with this register value (states only the recorder makes), `function ! reason` all calls.
- A recorded call that waits or plays on for more than 4000 ticks is skipped and counted at the end.
- 'no recorded call' = never seen while recording. Then compare C and asm line by line twice, and list the function in your report.
- A function that waits for keys or time gets simulated input; the number of polls may differ slightly. Read volatile variables the same number of times per loop as the original.
Do not run scripts/gen_src.py, scripts/capture.py or the Ghidra build, do not edit files outside your modules (except check_ignore.txt), start no emulator yourself besides these scripts.

## Report (short)
Functions ported / ok / without recorded call; ignored differences with reasons; prototypes or names that are wrong; bugs of the original you noticed.

## Work split
- Module names (max 8 letters, lower case) say what is inside: sound, timer, pointer, inventry, rooms, monsters, ... ; before creating one check that no other agent uses the name
  (`ls src/leggo`); data modules are named after their content, too (`fonts`, `itemdata`, `townmsgs`). 200-700 lines per module, functions in the order of the original where possible, each module starts with a two line comment.
- Every function of your address range is yours, also uncalled ones, shared tails and handler tables' routines. abi.json 'funcs' lists all addresses; scripts/check.py LO-HI shows which are still stubs.
- Work in portions: 15-30 functions, compile, check, next. Dump asm and seg.c of one portion at a time.
- Registers struct and call_interrupt/call_with_registers for DOS, BIOS, mouse and the sound driver: see leg.h.
- Large switch functions: split into static functions per case with telling names (for example one per town page or trigger type).

## Shared machine (binding)
The user works on this computer. scripts/slots.py limits all jobs together: 3 lockstep scenarios and 4 Python checks at a time, idle priority. Do not go around it.
One background job per agent; no parallel shells, no waiting loops with sleep (you are told when a job ends). A job may wait for a free slot: use long timeouts.
End your own jobs when you no longer need their result. Test only what you changed; the complete suite is run by the main session.
