/* INTRO data: data of the machine fingerprint.
   The order and sizes give every variable its original offset. */
#include "program.h"

uint8_t far gap_107f_0000[4] = {0x5e, 0x5d, 0x1f, 0xcb};  /* 0000  */
char far fingerprint_version_string[7] = "YG1.0.2";  /* 0004 "YG1.0.2" - version tag of the fingerprint module (not referenced by code). */
uint8_t far fingerprint_busy = 0;  /* 000b 0 = normal call, 1 = fingerprint running, entry then acts as the INT 24h handler. */
char far env_name_shell[6] = "SHELL=";  /* 000c "SHELL=" */
char far env_name_comspec[8] = "COMSPEC=";  /* 0012 "COMSPEC=" */
char far env_name_path[5] = "PATH=";  /* 001a "PATH=" */
char far dos_version_marker[8] = "SETVERXX";  /* 001f "SETVERXX" - not referenced by code. */
uint8_t far gap_107f_0027[1] = {0};  /* 0027  */
MachineFingerprint far machine_fingerprint = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};  /* 0028 Record hashed by the CRC. */
uint16_t far fingerprint_crc = 0;  /* 0034 CRC-16 result. */
Offset far saved_int10_offset = 0;  /* 0036 INT 10h vector offset (then written to INT 24h). */
Segment far saved_int10_segment = 0;  /* 0038 INT 10h vector segment. */
uint16_t far drive_mask_lo = 0;  /* 003a Bit n = drive 'A'+n mentioned in SHELL/COMSPEC/PATH/program path. */
uint16_t far drive_mask_hi = 0;  /* 003c Bit n = drive 'Q'+n. */
uint16_t far scan_drive_number = 0;  /* 003e Current 1-based drive number during the scan. */
uint16_t far shell_match_index = 0;  /* 0040 Chars of "SHELL=" matched so far. */
uint16_t far comspec_match_index = 0;  /* 0042 Chars of "COMSPEC=" matched so far. */
uint16_t far path_match_index = 0;  /* 0044 Chars of "PATH=" matched so far. */
