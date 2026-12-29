/* The ports of the PC speaker. */
#include "r42.h"

/* 013e Entry 4 of the driver. Original bug: the callers use it to silence the driver, but it leaves the speaker on */
uint8_t player_init(void)
{
    outportb(PORT_PIT_CONTROL, PIT_CH2_SQUARE_WAVE);
    return TRUE;
}

void speaker_off(void)
{
    outportb(PORT_KBD_CONTROL, inportb(PORT_KBD_CONTROL) & SPEAKER_OFF_MASK);
}

/* Programs channel 2 of the timer for the voice. Only 13 bits of the divisor are used, so very low notes sound too high */
void set_speaker_period(void)
{
    player_init();
    outportb(PORT_PIT_CH2, voice->period);
    outportb(PORT_PIT_CH2, (voice->period >> 8) & PERIOD_HIGH_MASK);
}

/* 01cb The end of an effect. Also opcode 92h */
void stop_effect(void)
{
    current_sfx = sfx_voice_a.sounding = sfx_voice_b.sounding = 0;
    speaker_off();
}

/* Speaker off when no voice of the music sounds */
uint8_t silence_when_music_rests(void)
{
    if (music_voice_a.sounding | music_voice_b.sounding | music_voice_c.sounding | music_voice_d.sounding) return FALSE;
    speaker_off();
    return TRUE;
}
