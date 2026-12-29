/* INTRO data: variables that the original keeps between its routines, in the code segment.
   The order and sizes give every variable its original offset. */
#include "program.h"

FarVector far sound_driver_entry = {0, 0};  /* 022a S00.BIN entry: offset 0, segment of the loaded file. */
Segment far timbre_bank_segment = 0;  /* 022e Segment of the loaded R00.BIN (MT-32 timbre/sysex bank). */
Segment far config_buffer_segment = 0;  /* 0230 Segment holding LEGEND.CFG text. */
