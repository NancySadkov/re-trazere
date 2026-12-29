#ifndef PROTOS_H
#define PROTOS_H

#include "types.h"

typedef struct PixelAddress {
    Offset offset;                  /* AX */
    uint16_t bit;                     /* CX */
} PixelAddress;

typedef struct TextCodeResult { uint8_t *next; Offset text_pos; bool8 end; } TextCodeResult; /* text behind the code; screen offset of the next character; the code ends the text */
typedef struct TextPlace { uint8_t *next; Offset text_pos; } TextPlace; /* where printing has stopped, in the text and on the screen */
typedef struct EditResult { bool8 cancelled; uint16_t length; } EditResult;
typedef struct HotAreaHit { int16_t index; bool8 none; } HotAreaHit;

void select_main(Segment psp_segment);                                 /* 0000 */
void character_select_loop(void);                                       /* 00e5 */
bool8 exit_select(void);                                                /* 01f1 */
void draw_class_name_frame(void);                                       /* 01f3 */
void draw_class_weapon_frame(void);                                     /* 0233 */
void draw_portrait_scroll(void);                                        /* 0273 */
void step_portrait_scroll(void);                                        /* 0376 */
void step_portrait_morph(void);                                         /* 038d */
void store_anim_state(uint8_t state);                                   /* 03ab */
void seek_and_draw_portrait(uint8_t frame);                             /* 03df */
void step_portrait_delta(bool8 backward);                               /* 03f8 */
uint8_t far *apply_portrait_delta(void);                                /* 0442 */
void draw_portrait(void);                                               /* 0473 */
void blit_planar_rect(uint8_t far *source, Offset screen_offset, uint16_t size);  /* 0483 */
void load_portrait_animation(uint16_t class_index);                     /* 0554 */
void select_male(void);                                                 /* 058f */
void select_female(void);                                               /* 05bb */
void select_previous_class(void);                                       /* 05e7 */
void select_next_class(void);                                           /* 05ec */
void grab_portrait_window(Offset dest_offset);                        /* 06d5 */
void rename_character(void);                                            /* 0759 */
EditResult edit_text_field(EditField *field, uint16_t max_length, int16_t extra_fields);  /* 0803 */
void draw_rename_panel(int16_t extra_fields);                           /* 08b8 */
void toggle_element_earth(void);                                        /* 0900 */
void toggle_element_fire(void);                                         /* 0904 */
void toggle_element_air(void);                                          /* 0908 */
void toggle_element_water(void);                                        /* 090c */
void refresh_stats_panel(void);                                         /* 0941 */
void draw_stats_panel(void);                                            /* 094b */
void compute_final_stats(void);                                         /* 0a5d */
uint8_t stat_bonus(uint8_t stat);                                       /* 0aca */
void draw_stats_background(void);                                       /* 0ad8 */
void reset_element_icons(void);                                         /* 0ae8 */
void animate_element_icons(void);                                       /* 0b0e */
void draw_element_icons(void);                                          /* 0b2d */
void draw_gender_icons(void);                                           /* 0b68 */
void update_pointer(void);                                              /* 0bc8 */
void interrupt far keyboard_isr(void);                                  /* 0cd2 */
void save_and_draw_cursor(void);                                        /* 0d28 */
void draw_cursor_tandy(void);                                           /* 0d3e */
void restore_cursor_background(void);                                   /* 0dc9 */
void restore_cursor_tandy(void);                                        /* 0ddf */
void draw_cursor_cga(void);                                             /* 0e09 */
void restore_cursor_cga(void);                                          /* 0e81 */
void restore_cursor_ega(void);                                          /* 0eac */
void write_cursor_background_ega(Segment page_segment, CursorBackground *saved);  /* 0eba */
void draw_cursor_ega(void);                                             /* 0ee2 */
void update_cursor_tandy(void);                                         /* 0fbf */
void update_screen_cga_tandy(void);                                     /* 0fea */
void flip_page(void);                                                   /* 1062 */
void update_screen(void);                                               /* 1068 */
HotAreaHit find_hotspot(HotArea *areas, int16_t last_index);            /* 1141 */
PixelAddress screen_offset(uint16_t x, uint16_t y);                     /* 1171 */
void prepare_cursor_images(void);                                       /* 118d */
void depack_pac(uint8_t far *packed, uint8_t far *dest);                /* 11df */
uint8_t far *depack_expand_byte(uint16_t symbol, uint16_t last_pair, uint8_t far *dest); /* 1227 */
uint8_t far *depack_expand_next(uint16_t symbol, uint16_t pair_limit, uint8_t far *dest);  /* 124a */
void depack_build_lookup(uint8_t far *codes, uint16_t last_pair);       /* 125c */
void copy_buffer_to_page(void);                                         /* 128f */
TextPlace print_text(uint8_t *text, Offset text_pos);                 /* 13a0 */
TextPlace print_text_ds(uint8_t *text, Offset text_pos);              /* 13a5 */
TextCodeResult text_control_code(TextCode code, uint8_t *args, Offset text_pos);  /* 13b5 */
Offset draw_text_char(uint8_t ch, Offset text_pos);                 /* 146c */
Offset print_number(uint16_t value_high, uint16_t value_low, Offset text_pos); /* 150d */

#endif
