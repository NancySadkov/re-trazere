/* Included by every module of SELECT.EXE */
#ifndef PROGRAM_H
#define PROGRAM_H

#include "common.h"
#include "handlers.h"

#define PSP_PARAGRAPHS            0x10
#define SCREEN_WIDTH              320
#define CLASS_ANIMATION_FRAMES    8     /* pictures of the class name and of the weapon */
#define SCROLL_STEPS_PER_FRAME    4     /* scroll steps of 4 pixels for one of them */
#define BERSERKER_DEXTERITY_BONUS 1     /* only for attack and defence */
#define CGA_CURSOR_BYTES          3     /* one row of the pointer */
#define TANDY_CURSOR_BYTES        5
#define CTYPE_SHIFT               0     /* scancode_to_ascii values besides CTYPE_ENTER */
#define CTYPE_BACKSPACE           1

/* select.c */
void select_class(int16_t step);
void toggle_element(uint16_t element);
/* screen.c */
void blit_window(uint8_t far *source, uint16_t source_skip, Offset screen_offset, uint16_t size);

#endif
