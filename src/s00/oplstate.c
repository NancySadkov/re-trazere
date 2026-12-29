/* 1532-1665: parameters of the slots, modes, and which slots belong to a voice. */
#include "s00.h"

/* Modulator and carrier of a melodic voice: each group of 6 slots has 3 modulators, then their 3 carriers */
#define VOICE_SLOTS(group, voice) {(group) * 6 + (voice), (group) * 6 + (voice) + 3}

OplSlotParams slot_params[OPL_SLOT_COUNT] = {{0}};      /* 1532 */
uint8_t opl_am_depth = 0;               /* 162e */
uint8_t opl_vibrato_depth = 0;          /* 162f */
uint8_t opl_note_select = 0;            /* 1630 */
uint8_t rhythm_mode = 0;                /* 1631 not 0 = voices 6 to 10 are percussion */
VoiceSlots voice_slots_melodic[MELODIC_VOICE_COUNT] = {       /* 1632 */
    VOICE_SLOTS(0, 0), VOICE_SLOTS(0, 1), VOICE_SLOTS(0, 2), VOICE_SLOTS(1, 0), VOICE_SLOTS(1, 1), VOICE_SLOTS(1, 2), VOICE_SLOTS(2, 0), VOICE_SLOTS(2, 1), VOICE_SLOTS(2, 2)
};
VoiceSlots voice_slots_rhythm[RHYTHM_VOICE_COUNT] = {         /* 1644 */
    VOICE_SLOTS(0, 0), VOICE_SLOTS(0, 1), VOICE_SLOTS(0, 2), VOICE_SLOTS(1, 0), VOICE_SLOTS(1, 1), VOICE_SLOTS(1, 2),
    {SLOT_BASS_MODULATOR, SLOT_BASS_CARRIER}, {SLOT_SNARE, OPL_NO_SLOT}, {SLOT_TOM, OPL_NO_SLOT}, {SLOT_CYMBAL, OPL_NO_SLOT}, {SLOT_HIHAT, OPL_NO_SLOT}
};
uint8_t channel_volumes[RHYTHM_VOICE_COUNT] = {        /* 165a */
    CHANNEL_VOLUME_ONE, CHANNEL_VOLUME_ONE, CHANNEL_VOLUME_ONE, CHANNEL_VOLUME_ONE, CHANNEL_VOLUME_ONE, CHANNEL_VOLUME_ONE,
    CHANNEL_VOLUME_ONE, CHANNEL_VOLUME_ONE, CHANNEL_VOLUME_ONE, CHANNEL_VOLUME_ONE, CHANNEL_VOLUME_ONE
};
uint8_t unused_1665 = NOP_FILLER;
