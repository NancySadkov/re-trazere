/* LBOOT data: variables that the original keeps between its routines, in the code segment.
   The order and sizes give every variable its original offset. */
#include "program.h"

Segment far save_block_segment = 0;  /* 019a Segment of the 0xF00-paragraph block published at 0000:04F4. */
FarVector far old_int8_vector = {0, 0};  /* 01e1 Previous INT 8 handler. */
uint8_t far bios_tick_divider = 1;  /* 01e5 3..1 counter; at 0 the BIOS tick is chained and it reloads to 3. */
uint16_t far saved_sp = 0;  /* 022d SP across EXEC. */
uint16_t far saved_ss = 0;  /* 022f SS across EXEC. */
FarVector far sound_driver_entry = {0, 0};  /* 0231 Far driver pointer: offset 0 normally, 4 for the R42 silence entry; segment of S00.BIN or R42.BIN. */
Segment far music_bank_segment = 0;  /* 0235 R82.BIN / R02.BIN MIDI bank segment. */
SoundType far sound_type = SOUND_ADLIB;  /* 0237 Copy of 0000:04F2. */
