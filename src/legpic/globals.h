#ifndef GLOBALS_H
#define GLOBALS_H

#include "types.h"

/* ---- segment 0000 (low memory, not part of the program) */
#define int9_vector                    LOW_MEMORY(volatile FarVector, 0x24)  /* Keyboard interrupt vector. */
#define bios_crtc_port                 LOW_MEMORY(volatile uint16_t, 0x463)  /* BIOS data: CRTC index port. */
#define bios_comm                      LOW_MEMORY(volatile BiosCommArea, 0x4f0)  /* Shared by all programs. */

/* ---- segment 1000 (inside the code) */
extern Segment far old_int9_segment;  /* 02dd Saved keyboard vector segment. */
extern Offset far old_int9_offset;  /* 02df Saved keyboard vector offset. */
extern POLLED(ScanCode) far last_scancode;  /* 02e1 Last make code, 0 = none. */
extern Segment far save_block_segment;  /* 030b Copy of 0000:04F4. */
extern Segment far tap_segment;  /* 0359 Segment of the loaded .TAP animation (0x2EE0 para). */
extern Segment far draw_page_segment;  /* 035b Hidden EGA page A800h/A000h (bit 0800h toggled each present). */
extern Offset far anim_delta_offset;  /* 035d Offset of the next delta frame. */
extern Segment far anim_delta_segment;  /* 035f Segment of the next delta frame. */
extern Offset far anim_script_start;  /* 0361 Script offset of the running animation (005Ch = M.TAP, 006Bh = D.TAP). */
extern uint8_t far anim_next_frame;  /* 0363 Shown frame + 1. */
extern uint8_t far anim_shown_frame;  /* 0364 Frame currently decoded in the buffer. */
extern uint8_t far anim_frame_delay;  /* 0365 Ticks per frame of the current play command. */
extern uint8_t far anim_frame_step;  /* 0366 +1 or FFh (-1). */
extern uint8_t far anim_last_frame;  /* 0367 Last frame of the current play command. */
extern VideoType far video_type;  /* 091d Copy of 0000:04F0. */
extern uint8_t far default_dac_palette[48];  /* 096d 16 VGA DAC RGB triplets (6-bit). */
extern uint8_t far default_ega_palette[17];  /* 099d EGA palette registers + overscan. */

/* ---- segment 109b */
extern uint8_t far pac_pair_codes[256];  /* 0000 Current block: codes that stand for a pair. */
extern uint8_t far pac_pair_second[256];  /* 0100 Second byte of each pair. */
extern uint8_t far pac_pair_first[256];  /* 0200 First byte of each pair. */
extern uint8_t far pac_code_lookup[256];  /* 0300 0 literal, 80h+n pair n, FFh duplicated code/needs search. */

/* ---- segment 10fb (data segment) */
extern uint8_t frame_buffer[32000];  /* 0000 4 planes x 200 rows of 40 bytes */
extern uint8_t packed_picture[24000];  /* 7d00 .PAC file as loaded */
extern uint8_t text_background_color;  /* dac0 Set by code FD (not used by the draw routine, which reads dac2). */
extern uint8_t text_color;  /* dac1 Foreground colour 0-15 set by FE; read together with dac2 as DX. */
extern uint8_t text_opaque;  /* dac2 FFh = overwrite background; 0 = transparent (always 0 here). Read as CS:EA72 and as DH. */
extern uint8_t msg_menu[53];  /* dac3 "F1 to load an old game" / "Any key for new game". */
extern uint8_t msg_which_file[61];  /* daf8 "Which file do you wish" / "to LOAD? (0-9)" / "Escape to abort". */
extern uint8_t msg_ready_to_load[31];  /* db35 "Ready to LOAD file" / "LEGEND0"; continues with the digit. */
extern uint8_t msg_save_digit;  /* db54 Digit shown in the prompt. */
extern uint8_t msg_ready_to_load_tail[51];  /* db55 ".SAV" / "Escape to abort" / "Press any key to continue". */
extern uint8_t msg_load_failure[16];  /* db88 "Load failure". */
extern uint8_t msg_replace_disk[35];  /* db98 "Please replace LEGEND boot disk". */
extern uint8_t msg_press_any_key[29];  /* dbbb "Press any key to continue". */
extern char fname_save[13];  /* dbd8 "LEGEND0X.SAV", X at dbdf patched with the digit. */
extern uint8_t font_8x8[1024];  /* dbe6 128 glyphs, 8 bytes each, index = ASCII*8. */
extern uint16_t cga_plane1_table[256];  /* dfe6 Byte of plane 1 -> 8 CGA pixels, high bit. */
extern uint16_t cga_plane0_table[256];  /* e1e6 Byte of plane 0 -> 8 CGA pixels, low bit. */
extern uint8_t tandy_color_remap[256];  /* e3e6 Recolours two packed Tandy pixels. */
extern uint16_t tandy_plane3_left[256];  /* e4e6 Plane 3 byte -> left 4 pixels. */
extern uint16_t tandy_plane3_right[256];  /* e6e6 Plane 3 byte -> right 4 pixels. */
extern uint16_t tandy_plane2_left[256];  /* e8e6 Plane 2 byte -> left 4 pixels. */
extern uint16_t tandy_plane2_right[256];  /* eae6 Plane 2 byte -> right 4 pixels. */
extern uint16_t tandy_plane1_left[256];  /* ece6 Plane 1 byte -> left 4 pixels. */
extern uint16_t tandy_plane1_right[256];  /* eee6 Plane 1 byte -> right 4 pixels. */
extern uint16_t tandy_plane0_left[256];  /* f0e6 Plane 0 byte -> left 4 pixels. */
extern uint16_t tandy_plane0_right[256];  /* f2e6 Plane 0 byte -> right 4 pixels. */

/* ---- segment 204a */
extern char far fname_m_tap[11];  /* 0000 "PACS\M.TAP" (first logo animation). */
extern char far fname_d_tap[11];  /* 000b "PACS\D.TAP" (second animation). */
extern char far fname_sound_driver_unused[13];  /* 0016 "PACS\S00.BIN" - not referenced. */
extern char far fname_music_bank_unused[13];  /* 0023 "PACS\R02.BIN" - not referenced. */
extern char far fname_mcga_pac[14];  /* 0030 "PACS\MCGA.PAC" */
extern char far fname_4xusa_pac[15];  /* 003e "PACS\4XUSA.PAC" */
extern char far fname_title_pac[15];  /* 004d "PACS\TITLE.PAC" */
extern uint8_t far script_m_tap[15];  /* 005c Animation script for M.TAP, commands are TapOp. */
extern uint8_t far script_d_tap[187];  /* 006b Animation script for D.TAP, FF terminated. */
extern uint8_t far tap_dac_palette[48];  /* 0126 VGA DAC palette converted from the .TAP header. */
extern uint8_t far tap_ega_palette[17];  /* 0156 EGA palette used with script_m_tap. */
extern uint8_t far picture_ega_palette[17];  /* 0167 EGA palette for 4XUSA. */
extern uint8_t far picture_dac_palette[48];  /* 0178 VGA DAC palette for 4XUSA (first 8 colours; DAC 10h-17h from +18h). */

#endif
