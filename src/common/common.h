/* Included by "program.h" of SELECT, LEGPIC, INTRO and LBOOT. Borland C++ 2.0: bcc -mm! (medium model, stack segment <> data segment). */
#ifndef COMMON_H
#define COMMON_H

#include <address.h>
#include "types.h"
#include "consts.h"
#include "globals.h"
#include "protos.h"

#define TRUE  1
#define FALSE 0
#define HIGH(w) ((uint8_t)((uint16_t)(w) >> 8))
#define LOW(w)  ((uint8_t)(w))
#define WORD(hi, lo) ((uint16_t)(((uint16_t)(uint8_t)(hi) << 8) | (uint8_t)(lo)))

/* Numbers of the C language and the processor, not of the game */
#define BYTE_MAX 0xff
#define SIGN_BIT 0x80                       /* set in a byte: negative, or an end mark, or "none" */
#define SIGN_BIT_WORD 0x8000
#define WORD_BITS 16
#define WORD_ALL_PIXELS 0xffff              /* 16 pixels of a plane */

/* CALLS.ASM: interrupts and calls into the sound driver. All fields are loaded, so set ds and es to something valid (SEG_DATA). */
typedef struct { uint16_t ax, bx, cx, dx, si, di, bp, ds, es, flags; } Registers;
#define FLAG_CARRY 1
#define FAR_ADDRESS(vector) MK_FP((vector).segment, (vector).offset)
#define SET_VECTOR(vector, handler) ((vector).offset = FP_OFF((void far *)(handler)), (vector).segment = SEGMENT(FP_SEG((void far *)(handler))))
#define CALL_VECTOR(vector) CALL_INTERRUPT_ROUTINE(FAR_ADDRESS(vector))
extern uint8_t far program_end;                                         /* last segment of the program, in START.ASM */
#define PROGRAM_PARAGRAPHS(psp) (PARAGRAPH(SEGMENT_OF(program_end)) + 1 - PARAGRAPH(psp))
void call_interrupt(int16_t number, Registers far *registers);          /* 10h, 15h, 21h, 33h */
void call_with_registers(void far *routine, Registers far *registers);

/* dos.c */
typedef struct DosResult { uint16_t value; bool8 failed; } DosResult;   /* AX and the carry flag */
#define DOS_FUNCTION(ah) WORD(ah, 0)
DosResult dos_call(uint16_t ax, uint16_t bx, uint16_t cx, void far *buffer);
DosResult dos_open_read(char far *name);
DosResult dos_read(uint16_t handle, uint16_t byte_count, uint8_t far *buffer);
DosResult dos_close(uint16_t handle);
DosResult dos_allocate(uint16_t paragraphs);
void dos_free(Segment segment);
void dos_resize(Segment segment, uint16_t paragraphs);
void dos_exit(uint8_t code);
void far *dos_get_vector(uint8_t number);
void dos_set_vector(uint8_t number, void far *handler);
uint16_t bios_video_call(uint16_t ax, uint16_t bx, uint16_t cx, Offset dx);
void bios_set_palette(uint16_t ax, uint16_t bx, uint16_t cx, uint8_t far *table);

/* picture.c, vga.c: LEGPIC and SELECT */
uint8_t far *apply_xor_delta(uint8_t far *delta, uint8_t far *picture);
uint8_t far *previous_xor_delta(uint8_t far *delta);
void copy_far(void far *to, void far *from, uint16_t bytes);
void convert_picture_cga(uint8_t far *picture);
void convert_picture_tandy(uint8_t far *picture);
Offset draw_glyph_in_buffer(uint8_t far *buffer, uint8_t ch, Offset text_pos, uint8_t colour, uint8_t background, bool8 opaque);
#define set_vga_register(port, index_and_value) outport((port), (index_and_value))      /* low byte to the index port, high byte to the data port */
#define OTHER_PAGE(page_segment) SEGMENT(PARAGRAPH(page_segment) ^ WORD(EGA_PAGE_TOGGLE, 0))        /* A000h <-> A800h */
void set_page_start(uint8_t high, uint8_t low);
uint8_t read_video_status(void);

#endif
