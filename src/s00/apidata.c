/* 00d8-00fb: the functions of the driver and which devices are in use. */
#include "s00.h"

bool8 (*sound_function_table[DRV_FUNCTION_COUNT])(void) = {     /* 00d8 index AH */
    api_init, api_play, api_unavailable, api_stop_all, api_stop_song, api_is_playing, api_set_voice_volume,
    api_set_voice_pitch, api_silence_voices, api_get_song_voices, api_shutdown, api_set_roland_pan, api_set_roland_reverb, api_set_pitch_bend
};
uint16_t unused_00f4[3] = {0};          /* api_unavailable was here */
uint8_t active_devices = 0;             /* 00fa DEV_ bits */
uint8_t effect_result = 0;              /* 00fb 0 = the sample player handled the request, FFh = not */
