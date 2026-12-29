/* SELECT data: variables that the original keeps between its routines, in the code segment.
   The order and sizes give every variable its original offset. */
#include "program.h"

Segment far old_int9_segment = 0;  /* 0b90 Saved INT 9 vector segment. */
Offset far old_int9_offset = 0;  /* 0b92 Saved INT 9 vector offset. */
POLLED(ScanCode) far last_scancode = KEY_NONE;  /* 0b9d Last make code; Esc ends the program. */
LocatorType far locator_type = LOCATOR_KEYBOARD;  /* 0b9e From 04F1. */
volatile ButtonState far button_state = 0;  /* 0b9f Bit 7 new click latched, bit 6 held. */
volatile HeldKeys far held_direction_keys = {0, 0};  /* 0ba0 Pointer keys held down, now and in the previous frame. */
uint16_t far pointer_speed = 2;  /* 0ba2 Low byte step 2-5, high byte frame counter. */
uint16_t far pointer_x = 0xd7;  /* 0ba4 0-136h. */
uint16_t far pointer_y = 0xaf;  /* 0ba6 0-B8h. */
uint16_t far drawn_pointer_x = 0;  /* 0ba8 X where the cursor is drawn. */
uint16_t far drawn_pointer_y = 0;  /* 0baa Y where the cursor is drawn. */
uint8_t far frame_delay = 0;  /* 0bac Retraces until the next animation step (1 scrolling, 6 idle). */
VideoType far video_type = VIDEO_CGA;  /* 0bad From 04F0. */
uint8_t far text_opaque = 0xff;  /* 0bae 0 = transparent text, FFh = paint text_background_color. */
uint8_t far page_flip_pending = 0;  /* 0baf Non-zero = draw page complete. */
uint8_t far portrait_frame = 0;  /* 0bb2 Frame decoded in the portrait buffer (0 male - 7 female). */
uint8_t far anim_state = 0;  /* 0bb3 bit7 idle, bit6 backwards, low bits frame (0-7) or scroll step (0-20h, or 60h down to 40h). */
Offset far portrait_delta_offset = 0;  /* 0bb4 Offset of the next delta frame. */
Segment far portrait_delta_segment = 0;  /* 0bb6 Segment of the current portrait animation. */
uint16_t far sequencer_map_mask_shadow = 0x102;  /* 0bb8 Last value written to 3C4h (index/data), restored after cursor drawing. */
uint16_t far read_map_select_shadow = 4;  /* 0bba Last value written to 3CEh index 4. */
Segment far draw_page_segment = 0xa800;  /* 0bbc A800h/A000h hidden page. */
Segment far back_buffer_segment = 0x158;  /* 0bbe 1158: plane buffer for CGA/Tandy. */
NEAR_PTR(CursorBackground) far cursor_save_ptr = (CursorBackground *)0x7c;  /* 0bc0 Cursor background save buffer (segment 1afd) of the visible page. */
ScanCode far pointer_key_scancodes[6] = {KEY_KP5, KEY_CTRL, KEY_RIGHT, KEY_LEFT, KEY_DOWN, KEY_UP};  /* 0bc2 Keypad 5, Ctrl, keypad right, left, down, up: bits 20h 10h 08h 04h 02h 01h of held_direction_keys. */
