/* The voices of the AdLib card, after the AdLib SDK. With rhythm_mode voices 6 to 10 are bass drum, snare, tom, cymbal and hi-hat. */
#include "s00.h"

/* Notes for the current song that it has changed the voice */
void credit_voice(uint16_t voice)
{
    if (voice < MELODIC_VOICE_COUNT) song_slot_ptrs[current_slot_index]->voice_mask |= voice_bit_masks[voice];
}

/* A voice with a frequency of its own? */
static bool8 is_melodic(uint16_t voice)
{
    return voice < (rhythm_mode ? VOICE_BASS_DRUM : MELODIC_VOICE_COUNT);
}

static bool8 is_percussion(uint16_t voice)
{
    return rhythm_mode && voice <= VOICE_HIHAT;
}

/* 1ec0 */
void opl_write_rhythm_reg(void)
{
    uint8_t value = rhythm_keys_down;

    if (opl_am_depth) value |= OPL_AM_DEPTH_BIT;
    if (opl_vibrato_depth) value |= OPL_VIB_DEPTH_BIT;
    if (rhythm_mode) value |= OPL_RHYTHM_BIT;
    opl_write(OPL_REG_RHYTHM, value);
}

/* 1eac */
void opl_write_note_select(void)
{
    opl_write(OPL_REG_NOTE_SELECT, opl_note_select ? OPL_NOTE_SELECT_BIT : 0);
}

/* 19e1 */
void opl_note_off(uint16_t voice)
{
    credit_voice(voice);
    if (is_melodic(voice)) {
        voice_key_on[voice] = 0;
        voice_b0_shadow[voice] &= ~OPL_KEY_ON;
        opl_write(OPL_REG_KEY_BLOCK + voice, voice_b0_shadow[voice]);
    }
    else if (is_percussion(voice)) {
        rhythm_keys_down &= ~rhythm_key_bits[voice - VOICE_BASS_DRUM];
        opl_write_rhythm_reg();
    }
}

/* 1a59 Takes a MIDI note */
void opl_note_on(uint16_t voice, int16_t note)
{
    credit_voice(voice);
    note -= OPL_NOTE_BIAS;
    if (note < 0) note = 0;
    if (is_melodic(voice)) {
        voice_note[voice] = note;
        voice_key_on[voice] = OPL_KEY_ON;
        opl_update_frequency(voice);
    }
    else if (is_percussion(voice)) {
        if (voice == VOICE_BASS_DRUM) {
            voice_note[VOICE_BASS_DRUM] = note;
            opl_update_frequency(VOICE_BASS_DRUM);
        }
        else if (voice == VOICE_TOM && voice_note[VOICE_TOM] != (uint8_t)note) {
            voice_note[VOICE_TOM] = note;
            voice_note[VOICE_SNARE] = note + OPL_TOM_TO_SNARE;
            opl_update_frequency(VOICE_TOM);
            opl_update_frequency(VOICE_SNARE);
        }
        rhythm_keys_down |= rhythm_key_bits[voice - VOICE_BASS_DRUM];
        opl_write_rhythm_reg();
    }
}

/* 1b16 */
void opl_set_voice_pitch(uint16_t voice, uint16_t bend)
{
    credit_voice(voice);
    if (voice > VOICE_BASS_DRUM && !is_melodic(voice)) return;
    if (bend > PITCH_BEND_MAX) bend = PITCH_BEND_MAX;
    voice_pitch_bend[voice] = bend;
    opl_update_frequency(voice);
}

static VoiceSlots *slots_of_voice(uint16_t voice)
{
    return &(rhythm_mode ? voice_slots_rhythm : voice_slots_melodic)[voice];
}

/* 1b6d */
void opl_set_voice_volume(uint16_t voice, uint16_t volume)
{
    register VoiceSlots *slots;

    credit_voice(voice);
    if (voice >= opl_voice_count) return;
    if (volume > OPL_VOLUME_MAX) volume = OPL_VOLUME_MAX;
    voice_volume[voice] = volume;
    slots = slots_of_voice(voice);
    opl_write_slot_level(slots->modulator);
    if (slots->carrier != OPL_NO_SLOT) opl_write_slot_level(slots->carrier);
}

/* 1bfb */
void opl_set_voice_timbre(uint16_t voice, TimbreParams *timbre)
{
    register VoiceSlots *slots;

    credit_voice(voice);
    if (voice >= opl_voice_count) return;
    slots = slots_of_voice(voice);
    opl_set_slot_params(slots->modulator, &timbre->modulator, timbre->modulator_wave);
    if (slots->carrier != OPL_NO_SLOT) opl_set_slot_params(slots->carrier, &timbre->carrier, timbre->carrier_wave);
}

/* 1d13 */
void opl_set_rhythm_mode(uint8_t rhythm_on)
{
    rhythm_mode = rhythm_on;
    opl_voice_count = rhythm_on ? RHYTHM_VOICE_COUNT : MELODIC_VOICE_COUNT;
    opl_write_rhythm_reg();
}
