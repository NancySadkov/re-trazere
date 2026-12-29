#ifndef GLOBALS_H
#define GLOBALS_H

#include "types.h"

/* ---- segment 0000 (low memory, not part of the program) */
#define int9_vector                    LOW_MEMORY(volatile FarVector, 0x24)  /* Keyboard interrupt vector. */
#define bios_crtc_port                 LOW_MEMORY(volatile uint16_t, 0x463)  /* BIOS data: CRTC index port. */
#define bios_comm                      LOW_MEMORY(volatile BiosCommArea, 0x4f0)  /* Shared by all programs. */

/* ---- segment 1000 (inside the code) */
extern Segment far old_int9_segment;  /* 0b90 Saved INT 9 vector segment. */
extern Offset far old_int9_offset;  /* 0b92 Saved INT 9 vector offset. */
extern POLLED(ScanCode) far last_scancode;  /* 0b9d Last make code; Esc ends the program. */
extern LocatorType far locator_type;  /* 0b9e From 04F1. */
extern volatile ButtonState far button_state;  /* 0b9f Bit 7 new click latched, bit 6 held. */
extern volatile HeldKeys far held_direction_keys;  /* 0ba0 Pointer keys held down, now and in the previous frame. */
extern uint16_t far pointer_speed;  /* 0ba2 Low byte step 2-5, high byte frame counter. */
extern uint16_t far pointer_x;  /* 0ba4 0-136h. */
extern uint16_t far pointer_y;  /* 0ba6 0-B8h. */
extern uint16_t far drawn_pointer_x;  /* 0ba8 X where the cursor is drawn. */
extern uint16_t far drawn_pointer_y;  /* 0baa Y where the cursor is drawn. */
extern uint8_t far frame_delay;  /* 0bac Retraces until the next animation step (1 scrolling, 6 idle). */
extern VideoType far video_type;  /* 0bad From 04F0. */
extern uint8_t far text_opaque;  /* 0bae 0 = transparent text, FFh = paint text_background_color. */
extern uint8_t far page_flip_pending;  /* 0baf Non-zero = draw page complete. */
extern uint8_t far portrait_frame;  /* 0bb2 Frame decoded in the portrait buffer (0 male - 7 female). */
extern uint8_t far anim_state;  /* 0bb3 bit7 idle, bit6 backwards, low bits frame (0-7) or scroll step (0-20h, or 60h down to 40h). */
extern Offset far portrait_delta_offset;  /* 0bb4 Offset of the next delta frame. */
extern Segment far portrait_delta_segment;  /* 0bb6 Segment of the current portrait animation. */
extern uint16_t far sequencer_map_mask_shadow;  /* 0bb8 Last value written to 3C4h (index/data), restored after cursor drawing. */
extern uint16_t far read_map_select_shadow;  /* 0bba Last value written to 3CEh index 4. */
extern Segment far draw_page_segment;  /* 0bbc A800h/A000h hidden page. */
extern Segment far back_buffer_segment;  /* 0bbe 1158: plane buffer for CGA/Tandy. */
extern NEAR_PTR(CursorBackground) far cursor_save_ptr;  /* 0bc0 Cursor background save buffer (segment 1afd) of the visible page. */
extern ScanCode far pointer_key_scancodes[6];  /* 0bc2 Keypad 5, Ctrl, keypad right, left, down, up: bits 20h 10h 08h 04h 02h 01h of held_direction_keys. */

/* ---- segment 1158 */
extern uint8_t far picture_buffer[32000];  /* 0000 background picture, 4 planes x 200 rows of 40 bytes; back buffer on CGA and Tandy */
extern uint16_t far cga_plane1_table[256];  /* 7d00 Plane 1 byte -> CGA pixels. */
extern uint16_t far cga_plane0_table[256];  /* 7f00 Plane 0 byte -> CGA pixels. */
extern uint8_t far tandy_color_remap[256];  /* 8100 Tandy pixel pair recolour. */
extern uint16_t far tandy_plane3_left[256];  /* 8200 Plane 3 byte -> its left 4 pixels as one bit per Tandy pixel (2 bytes, 4 bits per pixel). */
extern uint16_t far tandy_plane3_right[256];  /* 8400 Plane 3 byte -> its right 4 pixels as one bit per Tandy pixel (2 bytes, 4 bits per pixel). */
extern uint16_t far tandy_plane2_left[256];  /* 8600 Plane 2 byte -> its left 4 pixels as one bit per Tandy pixel (2 bytes, 4 bits per pixel). */
extern uint16_t far tandy_plane2_right[256];  /* 8800 Plane 2 byte -> its right 4 pixels as one bit per Tandy pixel (2 bytes, 4 bits per pixel). */
extern uint16_t far tandy_plane1_left[256];  /* 8a00 Plane 1 byte -> its left 4 pixels as one bit per Tandy pixel (2 bytes, 4 bits per pixel). */
extern uint16_t far tandy_plane1_right[256];  /* 8c00 Plane 1 byte -> its right 4 pixels as one bit per Tandy pixel (2 bytes, 4 bits per pixel). */
extern uint16_t far tandy_plane0_left[256];  /* 8e00 Plane 0 byte -> its left 4 pixels as one bit per Tandy pixel (2 bytes, 4 bits per pixel). */
extern uint16_t far tandy_plane0_right[256];  /* 9000 Plane 0 byte -> its right 4 pixels as one bit per Tandy pixel (2 bytes, 4 bits per pixel). */

/* ---- segment 1a78 */
extern uint8_t far cursor_cga_images[96];  /* 0000 First of 4 blocks at 60h steps holding shifted 24x16 2bpp images; mask set follows at +30h of each 60h block. The EGA planes (0060) and mask (00e0) overlay this area on EGA/VGA. */
extern uint16_t far cursor_ega_planes[64];  /* 0060 Pointer picture for EGA/VGA: planes 3, 2, 1, 0, 16 rows of 16 pixels each. On CGA the shifted copies of the cursor overwrite it. */
extern uint16_t far cursor_ega_mask[16];  /* 00e0 Pointer shape for EGA/VGA, 16 rows; inverted before it is ANDed to the screen. */
extern uint8_t far cursor_tandy_images[320];  /* 0100 Two pixel phases of A0h bytes: image 50h + mask 50h. */
extern uint8_t far pac_pair_codes[256];  /* 0240 Depacker table. */
extern uint8_t far pac_pair_second[256];  /* 0340 Depacker table. */
extern uint8_t far pac_pair_first[256];  /* 0440 Depacker table. */
extern uint8_t far pac_code_lookup[256];  /* 0540 Depacker table. */

/* ---- segment 1afd (data segment) */
extern UiFlags ui_flags;  /* 0000 Bit 0 portrait scrolling, bit 1 stats panel changed, bit 3 upper-case typing. */
extern SelectClass current_class;  /* 0001 Class on screen, also its record number. Because of the enum type the C shows +1, -1 and AND 3 as +/- SLOT_TROUBADOUR and & SLOT_RUNEMASTER (= CLASS_MASK); current_class + 2 is DS_CLASS_FLAGS + class. */
extern HeroChoice class_flags[4];  /* 0002 Per class: elements, sex and first-animation flag. Initially 80h. LEGGO keeps AND 1Fh. */
extern uint8_t element_icon_frame[4];  /* 0006 0 closed, 1-15 animation frame. */
extern uint8_t text_color;  /* 000a Foreground colour. */
extern uint8_t text_background_color;  /* 000b Background colour. */
extern uint32_t powers_of_ten[8];  /* 000c 1 .. 10000000, used by print_number from the top. */
extern uint8_t element_bit_masks[8];  /* 002c 01 02 04 08 10 20 40 80. */
extern ClassStats work_stats;  /* 0034 Stats being displayed or written; draw_stats_panel turns the armour field into 10 - x. */
extern ClassStats class_base_stats[4];  /* 003c Berserker 2,15,9,13,14,14,6,82; Troubadour 1,14,12,14,15,12,6,73; Assassin 0,13,13,16,16,12,6,56; Runemaster 0,10,16,10,12,8,6,38. Overwritten with the final stats at the end. */
extern StatModifiers element_stat_modifiers[4];  /* 005c Earth +2,+2,-2,-1,-1,+1,0,+20; fire -2,-1,+1,+2,+2,-1,0,-10; air -2,-2,+3,+1,+1,-3,0,-10; water +2,+1,-1,-2,+1,+2,0,+10. */
extern CursorBackground cursor_save_buffer_a;  /* 007c Screen content under the pointer. */
extern CursorBackground cursor_save_buffer_b;  /* 00fe Same for the other page. */
extern Segment portrait_anim_segments[8];  /* 0180 0-3 first-time animations, 4-7 male-to-female morphs, per class (relocated; Ghidra 2cef 3084 33c9 36ea 3b23 3f46 42d4 46b7). */
extern HotArea hotspot_rects[10];  /* 0190 Male, female, previous, next, rename, done, earth, fire, air, water. */
extern handler hotspot_handlers[10];  /* 01e0 Near routines for hotspot_rects. */
extern uint8_t portrait_buffer[5904];  /* 01f4 96x123 portrait: 4 planes x 123 rows of 12 bytes */
extern CharacterName character_names[4];  /* 1904 Defaults: Slyzaar Mantric Smathost, Tunarle Roscart Pongbarn, Thai-Chang Krayne Yinn, Zothen Runecaster Phrool. */
extern uint8_t msg_rename_character[39];  /* 197c "Rename Character", "Common name:". */
extern uint8_t msg_rest_of_name[19];  /* 19a3 "Rest of name:". */
extern uint8_t msg_from[11];  /* 19b6 "From:". */
extern EditField edit_common_name;  /* 19c1 Up to 11 characters. */
extern EditField edit_rest_of_name;  /* 19d3 Up to 14 characters. */
extern EditField edit_from_name;  /* 19e7 Up to 12 characters. */
extern StatNumberText stat_number_text[11];  /* 19fa Ac, Str, Int, Spd, Dex, Con, Lck, Af, Df, max hits, current hits; values are patched in; ends with FF. */
extern uint8_t msg_stat_labels[76];  /* 1a53 "of Af Df Ac Str Int Dex Con Spd Lck Hits /". */
extern uint8_t scancode_to_ascii[128];  /* 1aa0 FF ignored, 00 case toggle, 01 Backspace, 02 Esc, 0D Enter, else ASCII. */
extern uint8_t font_8x8[1024];  /* 1b20 128 glyphs x 8 bytes. */

/* ---- segment 1cef */
extern uint8_t far portrait_scroll_strips[16384];  /* 0000 256x128 strip with the old and the new portrait: 4 planes x 128 rows of 32 bytes */

/* ---- segment 20ef */
extern uint8_t far shifted_scroll_strips[0xc000];  /* 0000 the strip shifted by 4, 8 and 12 pixels, 4000h bytes each */

/* ---- segment 2cef */
extern uint8_t far berserker_first_animation[14672];  /* 0000 XOR frames, see apply_portrait_delta */

/* ---- segment 3084 */
extern uint8_t far troubadour_first_animation[13392];  /* 0000 XOR frames */

/* ---- segment 33c9 */
extern uint8_t far assassin_first_animation[12816];  /* 0000 XOR frames */

/* ---- segment 36ea */
extern uint8_t far runemaster_first_animation[17296];  /* 0000 XOR frames */

/* ---- segment 3b23 */
extern uint8_t far berserker_morph_animation[16944];  /* 0000 XOR frames, male to female */

/* ---- segment 3f46 */
extern uint8_t far troubadour_morph_animation[14560];  /* 0000 XOR frames, male to female */

/* ---- segment 42d4 */
extern uint8_t far assassin_morph_animation[15920];  /* 0000 XOR frames, male to female */

/* ---- segment 46b7 */
extern uint8_t far runemaster_morph_animation[18144];  /* 0000 XOR frames, male to female */

/* ---- segment 4b25 */
extern uint8_t far gender_icon_images[2][288];  /* 0000 48x12, 4 planes: male chosen, female chosen */

/* ---- segment 4b49 */
extern uint8_t far class_name_images[4][8][624];  /* 0000 96x13 banner of each class, 8 frames */

/* ---- segment 5029 */
extern uint8_t far class_weapon_images[4][8][1536];  /* 0000 48x64 weapon of each class (double axe, sword, dagger, staff), 8 frames */

/* ---- segment 5c29 */
extern uint8_t far packed_background[16912];  /* 0000 packed background picture; when it is unpacked the two grabbed portrait windows, 2000h bytes each */
#define second_window_grab             ((uint8_t far *)((uint8_t far *)&packed_background + 0x2000))  /* the second portrait window: 4 planes x 128 rows of 16 bytes */

/* ---- segment 604a */
extern uint8_t far element_icon_images[4][16][448];  /* 0000 32x28 icon of each element, 16 frames */

/* ---- segment 674a */
extern uint8_t far stats_panel_image[7488];  /* 0000 144x104 4-plane. */

#endif
