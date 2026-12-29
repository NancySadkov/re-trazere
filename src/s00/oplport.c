/* Frequencies and the port of the AdLib card. */
#include "s00.h"

/* 22e3 The card needs time after each byte; the reads of the port give it */
void opl_write(uint8_t reg, uint8_t value)
{
    uint8_t i;

    outportb(opl_port, reg);
    for (i = OPL_ADDRESS_READS; i != 0; i--) inportb(opl_port);
    outportb(opl_port + 1, value);
    for (i = OPL_DATA_READS; i != 0; i--) inportb(opl_port);
}

/* 1f33, 220c Frequency of a voice from note, pitch bend and pitch scale, in steps of 1/16 semitone */
void opl_update_frequency(uint16_t voice)
{
    register int16_t pitch;
    int16_t frequency, block;

    pitch = ((int16_t)(scale_8_8(voice_pitch_bend[voice], voice_pitch_scale[voice]) - PITCH_BEND_CENTRE) >> 5) * opl_bend_range;
    pitch = (int16_t)(pitch + (voice_note[voice] << 8) + 8) >> 4;
    if (pitch < 0) pitch = 0;
    if (pitch > OPL_NOTE_FINE_MAX) pitch = OPL_NOTE_FINE_MAX;
    frequency = f_number_table[(note_semitone_table[pitch >> 4] << 4) + (pitch & NIBBLE_MASK)];
    block = note_octave_table[pitch >> 4] - 1;
    if (frequency < 0) block++;
    if (block < 0) {
        block++;
        frequency >>= 1;
    }
    opl_write(OPL_REG_FNUM_LOW + voice, frequency);
    voice_b0_shadow[voice] = (frequency >> 8 & 3) + (block << 2) + voice_key_on[voice];
    opl_write(OPL_REG_KEY_BLOCK + voice, voice_b0_shadow[voice]);
}
