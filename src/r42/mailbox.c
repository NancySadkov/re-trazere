/* 0008-0069: the requests at fixed offsets, by which the game controls the driver, and the state of the player. */
#include "r42.h"

uint8_t music_request = 0;              /* 0008 song number; also taken when the current song ends */
uint8_t current_song = 0;               /* 0009 */
uint8_t sfx_request = 0;                /* 000a */
uint8_t sfx_stop_request = 0;           /* 000b number of the effect to stop */
uint8_t song_tempo = 0;                 /* 000c */
uint8_t tempo_counter = 0;              /* 000d */
uint8_t unused_000e[4] = {0};
char driver_id_text[DRIVER_ID_LENGTH] =               /* 0012 without a 0 at the end */
    "Type : Beeper\r\n File : Legend$Date : 06.03.92$Music & driver by Sound Images (c) 1992";
uint8_t current_sfx = 0;                /* 0067 */
uint8_t pending_song = 0;               /* 0068 */
uint8_t song_marker = 0;                /* 0069 set by opcode 96h, read by nobody */
