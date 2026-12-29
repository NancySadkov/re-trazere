#ifndef GLOBALS_H
#define GLOBALS_H

#include "types.h"

/* ---- segment 0000 (low memory, not part of the program) */
#define int8_vector                    LOW_MEMORY(volatile FarVector, 0x20)  /* Timer interrupt vector. */
#define bios_comm                      LOW_MEMORY(volatile BiosCommArea, 0x4f0)  /* Shared by all programs. */

/* ---- segment 1000 (inside the code) */
extern Segment far save_block_segment;  /* 019a Segment of the 0xF00-paragraph block published at 0000:04F4. */
extern FarVector far old_int8_vector;  /* 01e1 Previous INT 8 handler. */
extern uint8_t far bios_tick_divider;  /* 01e5 3..1 counter; at 0 the BIOS tick is chained and it reloads to 3. */
extern uint16_t far saved_sp;  /* 022d SP across EXEC. */
extern uint16_t far saved_ss;  /* 022f SS across EXEC. */
extern FarVector far sound_driver_entry;  /* 0231 Far driver pointer: offset 0 normally, 4 for the R42 silence entry; segment of S00.BIN or R42.BIN. */
#define sound_driver_segment           (*(Segment far *)((uint8_t far *)&sound_driver_entry + 2))  /* Segment half: S00.BIN or R42.BIN. */
extern Segment far music_bank_segment;  /* 0235 R82.BIN / R02.BIN MIDI bank segment. */
extern SoundType far sound_type;  /* 0237 Copy of 0000:04F2. */

/* ---- segment 1024 (data segment) */
extern uint8_t exec_param_block[8];  /* 0000 EXEC parameter block, zero. */
extern char fname_legpic[11];  /* 0008 "LEGPIC.EXE" */
extern char fname_select[11];  /* 0013 "SELECT.EXE" */
extern char fname_leggo[10];  /* 001e "LEGGO.EXE" */
extern char fname_sound_driver[13];  /* 0028 "PACS\S00.BIN" */
extern char fname_music_bank[13];  /* 0035 "PACS\R02.BIN" - char at 003B is patched to 0/4/8. */

#endif
