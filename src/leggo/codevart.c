/* LEGGO data: the variables of codevars.c at their original offsets; only used by the function checker (scripts/check.py).
   The order and sizes give every variable its original offset. */
#include "leg.h"

uint8_t far gap_1000_0000[0x490] = {0};
Segment far saved_int9_segment = 0;  /* 0490 Original keyboard vector segment */
Offset far saved_int9_offset = 0;  /* 0492 Original keyboard vector offset */
Segment far saved_int24_segment = 0;  /* 0494 Original critical error vector segment */
Offset far saved_int24_offset = 0;  /* 0496 Original critical error vector offset */
FAR_PTR(void) far saved_int8_vector = (void far *)0L;  /* 0498 Original timer vector, chained every third tick */
volatile uint8_t far bios_tick_divider = 1;  /* 049c Counts 3..1; BIOS timer is chained on 0 */
uint8_t far gap_1000_049d[0x1ca] = {0};
DriverPointer far sound_driver = {0};  /* 0667 Far pointer to the loaded sound driver (S00.BIN or R4x.PAC). Offset 0 = API or SoundMailbox, 4 while the driver of types >=2 is started or closed */
Segment far music_data_segment = 0;  /* 066b Segment of R8x/R0x.PAC music bank (sound type 0/1) */
uint8_t far sound_tick_enabled = 0;  /* 066d ff = timer handler calls driver function 2 */
SoundType far sound_type = SOUND_ADLIB;  /* 066e Copy of 0:04f2: 0 AdLib, 1 Roland (INTRO init test), 2/3 self-contained R4x driver, 4 none */
uint8_t far last_item_taken = 0;  /* 066f Item id of the last item picked up by 5cc5 (5d=gold) */
POLLED(ScanCode) far last_scancode = KEY_NONE;  /* 0670 Last make code, 0 = consumed */
LocatorType far locator_type = LOCATOR_KEYBOARD;  /* 0671 Copy of 0:04f1 */
POLLED(PointerButtons) far pointer_button_state = 0;  /* 0672 bit7 new click (cleared by consumer), bit6 button held */
volatile PointerKeyState far pointer_key_state = {0, 0};  /* 0673 Keys down now and at the previous poll */
volatile uint8_t far pointer_key_speed = 2;  /* 0675 Keyboard pointer speed in pixels per tick 2..5 */
uint8_t far pointer_key_accel_count = 0;  /* 0676 Ticks held; every 12 the speed rises */
volatile uint16_t far pointer_x = 0xd7;  /* 0677 Pointer x 0..310 */
volatile uint16_t far pointer_y = 0xaf;  /* 0679 Pointer y 0..184 */
volatile uint16_t far drawn_pointer_x = 0;  /* 067b Position at which the pointer is currently drawn */
volatile uint16_t far drawn_pointer_y = 0;  /* 067d Position at which the pointer is currently drawn */
POLLED(uint8_t) far tick_countdown = 0;  /* 067f Decremented to 0 at 54.6 Hz; frame loops load 6 */
VideoType far video_type = VIDEO_CGA;  /* 0680 Copy of 0:04f0: 0 CGA, 2 Tandy, 6 EGA, 7 VGA planar, 8 MCGA mode 13h */
uint8_t far playing_song = 0xff;  /* 0681 Song code whose music is playing, ff none, f8 forces refresh */
uint8_t far frame_counter = 0;  /* 0682 +1 per game frame, wraps at 256; low bits schedule periodic events */
uint8_t far text_background_opaque = 0xff;  /* 0683 ff text drawn with background colour, 0 transparent */
POLLED(uint8_t) far page_flip_pending = 0;  /* 0684 EGA: ff after a page is written, cleared when shown; CGA/Tandy: busy flag during present */
uint16_t far sequencer_mask_shadow = 0x102;  /* 0685 value of the EGA map mask register being written (index, data) */
Segment far ega_draw_page_segment = SEGMENT(0xa800);  /* 0687 A000/A800, hidden page; toggled by 0800h on flip */
Segment far draw_target_segment = SEGMENT(0x4176);  /* 0689 Destination buffer for blitters: 4176 back buffer or cs:068d background */
Segment far save_block_segment = 0;  /* 068b Block from LBOOT (0:04f4): SELECT/save data at start, later monster sprites or overworld picture */
Segment far work_buffer_segment = SEGMENT(0x6400);  /* 068d 32000 byte buffer: room background without moving objects */
uint8_t far message_timer = 0;  /* 068f frames before the message panel scrolls on (5ah new, 1eh between lines); bit7 = text changed */
uint8_t far message_ring_top = 0;  /* 0690 first visible row 0-18h of the message ring */
uint8_t far message_rows_pending = 0;  /* 0691 visible overland message lines - 1 (ff none, max 3) */
uint8_t far message_ring_write = 0;  /* 0692 next row (0,8,16) to write a message in */
PresentFlags far present_flags = PRESENT_NONE;  /* 0693 bit7 action bar dirty (176 rows), bit6 message area dirty (200 rows), bit0 message area cleared */
uint8_t far pointer_key_scancodes[6] = {0x4c, 0x1d, 0x4d, 0x4b, 0x50, 0x48};  /* 0694 4C keypad5, 1D Ctrl, 4D right, 4B left, 50 down, 48 up */
uint8_t far gap_1000_069a[0x906] = {0};
/* 0fa0 Per-line inset used by clear_portrait_oval */
uint8_t far portrait_oval_insets[18] = {
    0, 2, 2, 1, 1, 1, 1, 1, 0, 1, 0, 1, 0, 0, 1, 0,
    0, 0};
uint8_t far gap_1000_0fb2[0x10d9] = {0};
uint8_t far dungeon_fixture_file_digit[8] = {0x30, 0x31, 0x30, 0x31, 0x31, 0x31, 0x30, 0x30};  /* 208b ASCII digit for PACS\F?.PAC per dungeon ("01011100") */
uint8_t far fixture_variant_block_a[8] = {0, 1, 2, 0, 3, 4, 2, 0};  /* 2093 Per dungeon index of first 0xfa8-byte fixture variant block (047c words copied) */
uint8_t far fixture_variant_block_b[8] = {0, 1, 2, 0, 3, 4, 4, 0};  /* 209b Per dungeon index of second fixture variant block (0358 words copied) */
uint8_t far gap_1000_20a3[0x3d0] = {0};
uint8_t far rng_state = 0xff;  /* 2473 8-bit shift register state: bit(s^(s>>3)) shifted in from the top */
uint8_t far gap_1000_2474[0x7f] = {0};
uint8_t far room_rng_state = 0xff;  /* 24f3 Reproducible LFSR state (24cd) used for shop stock, prices, rumours; shops seed it with location_kinds[loc]+page type+day/2 (b329) */
uint8_t far session_random_seed = 0xff;  /* 24f4 Random seed drawn once at program start (017f-019c), added to tavern rumour/minstrel town/MoonHenge portent rolls; not used by shop stock or prices, so those town picks differ after a restart */
uint8_t far gap_1000_24f5[0x68] = {0};
volatile uint8_t far timer_tick_busy = 0;  /* 255d Re-entrancy guard of timer_tick_update */
uint8_t far gap_1000_255e[0x466f] = {0};
uint8_t far bit_reverse_table[256] = {0};  /* 6bcd filled at startup */
uint8_t far gap_1000_6ccd[0x79b] = {0};
uint8_t far colour_2_call_operand = 0x82;  /* 7468 low byte of the address of the routine that draws colour 2, set by set_colour_map */
uint8_t far gap_1000_7469[8] = {0};
uint8_t far colour_3_call_operand = 0x70;  /* 7471 low byte of the address of the routine that draws colour 3, set by set_colour_map */
uint8_t far gap_1000_7472[0x14] = {0};
uint8_t far colour_4_call_operand = 0x69;  /* 7486 low byte of the address of the routine that draws colour 4, set by set_colour_map */
uint8_t far gap_1000_7487[0xd] = {0};
uint8_t far colour_5_call_operand = 0x59;  /* 7494 low byte of the address of the routine that draws colour 5, set by set_colour_map */
uint8_t far gap_1000_7495[0xd] = {0};
uint8_t far colour_6_call_operand = 0x46;  /* 74a2 low byte of the address of the routine that draws colour 6, set by set_colour_map */
uint8_t far gap_1000_74a3[0xb] = {0};
uint8_t far colour_7_call_operand = 0x38;  /* 74ae low byte of the address of the routine that draws colour 7, set by set_colour_map */
uint8_t far gap_1000_74af[1] = {0};
uint8_t far expand_end_or_outline_hook = 0xc3;  /* 74b0 OPCODE_RET: plain expansion, OPCODE_NOP: recolour_outline follows */
uint8_t far gap_1000_74b1[0x31] = {0};
uint8_t far outline_colour_bits = 0;  /* 74e2 palette index used by recolour_outline (1 = leave) */
uint8_t far gap_1000_74e3[0x436c] = {0};
/* b84f 16 EGA palette registers + overscan for the overland map (int10 ax=1002) */
uint8_t far ega_overland_palette[17] = {
    0, 0x10, 0x11, 0x17, 0, 0x17, 4, 0x16, 1, 2, 3, 0x12, 0x10, 2, 3, 0x17,
    0};
uint8_t far gap_1000_b860[0xa0d] = {0};
Offset far route_mob_offset = 0;  /* c26d mob offset from 0378 during route search; 0 = party (orthogonal steps preferred) */
uint8_t far gap_1000_c26f[0x64f] = {0};
Segment far load_name_segment = 0;  /* c8be saved DS for load_file retry */
Offset far load_name_offset = 0;  /* c8c0 saved DX for load_file retry */
Segment far load_dest_segment = 0;  /* c8c2 saved ES for load_file retry */
Offset far load_dest_offset = 0;  /* c8c4 saved BP for load_file retry */
