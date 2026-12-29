#ifndef PROTOS_H
#define PROTOS_H

#include "types.h"

typedef struct TextCodeResult { uint8_t *next; uint16_t text_pos; bool8 end; } TextCodeResult; /* text behind the code; screen offset of the next character; the code ends the text */

void legpic_main(Segment psp_segment);                                 /* 0000 */
void show_first_picture(void);                                          /* 008d */
void load_pac_file(char far *file_name);                                /* 02bb */
void interrupt far keyboard_isr(void);                                  /* 02e2 */
void depack_picture(void);                                              /* 030d */
void clear_frame_buffer(void);                                          /* 031e */
void load_tap_file(char far *file_name);                                /* 032e */
void play_tap_animation(uint8_t far *script);                           /* 0368 */
void wait_countdown(uint8_t frame);                                     /* 054c */
void seek_animation_frame(uint8_t frame);                               /* 0558 */
uint8_t far *apply_xor_frame(void);                                     /* 05cf */
uint8_t far *normalize_ds_si(uint8_t far *ptr);                         /* 05ff */
void print_text(uint8_t *text);                                         /* 0613 */
TextCodeResult text_control_code(TextCode code, uint8_t *args, uint16_t text_pos);  /* 0628 */
uint16_t draw_text_char(uint8_t ch, uint16_t text_pos);                 /* 0665 */
void depack_pac(uint8_t far *packed, uint8_t far *dest);                /* 06cb */
uint8_t far *depack_expand_byte(uint16_t symbol, uint16_t last_pair, uint8_t far *dest); /* 0713 */
uint8_t far *depack_expand_next(uint16_t symbol, uint16_t pair_limit, uint8_t far *dest);  /* 0736 */
void depack_build_lookup(uint8_t far *codes, uint16_t last_pair);       /* 0748 */
void present_frame(void);                                               /* 077b */
void set_game_palette(void);                                            /* 08c9 */
void init_video_hardware(void);                                         /* 091e */

#endif
