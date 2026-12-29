/* 1419-14c1: the operator slots and the state of the AdLib card (OPL2). */
#include "s00.h"

#define SLOT_OFFSET(group, slot) ((group) * 8 + (slot))         /* the registers of the 18 slots lie in three groups of 6, 8 apart */

uint8_t rhythm_key_bits[5] = {1 << 4, 1 << 3, 1 << 2, 1 << 1, 1 << 0};  /* 1419 bits of register BDh for the voices 6 to 10 */
uint8_t opl_slot_offsets[OPL_SLOT_COUNT] = {              /* 141e */
    SLOT_OFFSET(0, 0), SLOT_OFFSET(0, 1), SLOT_OFFSET(0, 2), SLOT_OFFSET(0, 3), SLOT_OFFSET(0, 4), SLOT_OFFSET(0, 5),
    SLOT_OFFSET(1, 0), SLOT_OFFSET(1, 1), SLOT_OFFSET(1, 2), SLOT_OFFSET(1, 3), SLOT_OFFSET(1, 4), SLOT_OFFSET(1, 5),
    SLOT_OFFSET(2, 0), SLOT_OFFSET(2, 1), SLOT_OFFSET(2, 2), SLOT_OFFSET(2, 3), SLOT_OFFSET(2, 4), SLOT_OFFSET(2, 5)
};
uint8_t opl_slot_is_carrier[OPL_SLOT_COUNT] = {0, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 1};  /* 1430 */
uint8_t slot_voice_melodic[OPL_SLOT_COUNT] = {0, 1, 2, 0, 1, 2, 3, 4, 5, 3, 4, 5, 6, 7, 8, 6, 7, 8};   /* 1442 */
uint8_t slot_voice_rhythm[OPL_SLOT_COUNT] = {0, 1, 2, 0, 1, 2, 3, 4, 5, 3, 4, 5, VOICE_BASS_DRUM, VOICE_HIHAT, VOICE_TOM, VOICE_BASS_DRUM, VOICE_SNARE, VOICE_CYMBAL};   /* 1454 */
uint16_t opl_port = 0;                  /* 1466 */
uint16_t opl_bend_range = 0;            /* 1468 semitones */
uint16_t voice_pitch_bend[MELODIC_VOICE_COUNT] = {0};   /* 146a */
uint16_t opl_voice_count = 0;           /* 147c 9, or 11 with percussion */
OplSlotWords slot_param_words = {0};    /* 147e */
uint8_t unused_1498[2] = {0};
uint8_t wave_select_enable = 0;         /* 149a */
uint8_t rhythm_keys_down = 0;           /* 149b */
uint8_t voice_note[MELODIC_VOICE_COUNT] = {0};          /* 149c MIDI note - OPL_NOTE_BIAS */
uint8_t voice_key_on[MELODIC_VOICE_COUNT] = {0};        /* 14a5 */
uint8_t voice_b0_shadow[MELODIC_VOICE_COUNT] = {0};     /* 14ae */
uint8_t voice_volume[RHYTHM_VOICE_COUNT] = {0};         /* 14b7 0 to 127 */
