#ifndef GLOBALS_H
#define GLOBALS_H

#include "types.h"

/* ---- segment 0000 (low memory, not part of the program) */
#define bios_comm                      LOW_MEMORY(volatile BiosCommArea, 0x4f0)  /* Shared by all programs. */

/* ---- segment 1000 (inside the code) */
extern FarVector far sound_driver_entry;  /* 022a S00.BIN entry: offset 0, segment of the loaded file. */
#define sound_driver_segment           (*(Segment far *)((uint8_t far *)&sound_driver_entry + 2))  /* Segment of the loaded S00.BIN (high half of sound_driver_entry). */
extern Segment far timbre_bank_segment;  /* 022e Segment of the loaded R00.BIN (MT-32 timbre/sysex bank). */
extern Segment far config_buffer_segment;  /* 0230 Segment holding LEGEND.CFG text. */

/* ---- segment 1024 (data segment) */
extern uint8_t text_cursor_col;  /* 0000 BIOS cursor column used by print_message_char, incremented per char. */
extern uint8_t text_cursor_row;  /* 0001 BIOS cursor row. */
extern uint8_t msg_loading[15];  /* 0002 FC 00 04 "Loading... " FF */
extern uint8_t msg_init_roland[46];  /* 0011 "Initialising Roland Card" / "Please wait... ". */
extern uint8_t msg_hardware_changed[59];  /* 003f "Hardware configuration changed." / "Please reinstall." */
extern uint8_t route_digits[5];  /* 007a Decimal digits of ROUTE=, right aligned, initially 0. */
extern char tag_video[7];  /* 007f length byte, "VIDEO=" */
extern char tag_sound[7];  /* 0086 length byte, "SOUND=" */
extern char tag_locator[9];  /* 008d length byte, "LOCATOR=" */
extern char tag_route[7];  /* 0096 length byte, "ROUTE=". SETUP also writes HASH=8, which nobody reads */
extern char fname_sound_driver[13];  /* 009d "PACS\S00.BIN" */
extern char fname_timbre_bank[13];  /* 00aa "PACS\R00.BIN" */
extern char fname_config[11];  /* 00b7 "LEGEND.CFG" */

/* ---- segment 107f */
extern char far fingerprint_version_string[7];  /* 0004 "YG1.0.2" - version tag of the fingerprint module (not referenced by code). */
extern uint8_t far fingerprint_busy;  /* 000b 0 = normal call, 1 = fingerprint running, entry then acts as the INT 24h handler. */
extern char far env_name_shell[6];  /* 000c "SHELL=" */
extern char far env_name_comspec[8];  /* 0012 "COMSPEC=" */
extern char far env_name_path[5];  /* 001a "PATH=" */
extern char far dos_version_marker[8];  /* 001f "SETVERXX" - not referenced by code. */
extern MachineFingerprint far machine_fingerprint;  /* 0028 Record hashed by the CRC. */
extern uint16_t far fingerprint_crc;  /* 0034 CRC-16 result. */
extern Offset far saved_int10_offset;  /* 0036 INT 10h vector offset (then written to INT 24h). */
extern Segment far saved_int10_segment;  /* 0038 INT 10h vector segment. */
extern uint16_t far drive_mask_lo;  /* 003a Bit n = drive 'A'+n mentioned in SHELL/COMSPEC/PATH/program path. */
extern uint16_t far drive_mask_hi;  /* 003c Bit n = drive 'Q'+n. */
extern uint16_t far scan_drive_number;  /* 003e Current 1-based drive number during the scan. */
extern uint16_t far shell_match_index;  /* 0040 Chars of "SHELL=" matched so far. */
extern uint16_t far comspec_match_index;  /* 0042 Chars of "COMSPEC=" matched so far. */
extern uint16_t far path_match_index;  /* 0044 Chars of "PATH=" matched so far. */

/* ---- segment f000 (screen memory) */
#define rom_bios_date                  FARPTR(volatile char, SEGMENT(0xf000), 0xfff5)  /* MM/DD/YY at FFFF:0005 */

#endif
