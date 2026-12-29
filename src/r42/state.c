/* 07fd-080e: noise parameters and the turn of the voices on the speaker. */
#include "r42.h"

uint8_t noise_level = NOISE_LEVEL_DEFAULT; /* 07fd set at the start of a song, never read */
uint8_t noise_param_c = 0;              /* 07fe */
uint8_t noise_param_d = 0;              /* 07ff */
uint8_t noise_param_a = 0;              /* 0800 */
uint8_t noise_param_b = 0;              /* 0801 */
uint8_t unused_0802 = 0;
uint8_t noise_voice_mask = 0;           /* 0803 */
uint8_t output_voice_mask = VOICE_NONE; /* 0804 voice on the speaker, VOICE_REPROGRAM = its divisor has changed */
uint8_t output_voice_index = 0;         /* 0805 */
NEAR_PTR(VoiceState) music_voice_ptrs[MUSIC_VOICES] = {&music_voice_a, &music_voice_b, &music_voice_c, &music_voice_d};   /* 0806 */
uint8_t sfx_voice_toggle = 0;           /* 080e */
