/* Included by every module of LEGPIC.EXE */
#ifndef PROGRAM_H
#define PROGRAM_H

#include "common.h"

#define SAVE_NAME_DIGIT 7               /* place of the digit in fname_save */
#define SCREEN_WIDTH    320
void set_dac_palette(uint8_t far *colours);
void set_ega_palette(uint8_t far *registers);

#endif
