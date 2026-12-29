/* The operator slots of the AdLib card: two for each voice, modulator and carrier. */
#include "s00.h"

/* 1666 Level: the volume acts on the carrier, and on the modulator when it is heard directly */
void opl_write_slot_level(uint16_t slot)
{
    register OplSlotParams *params = &slot_params[slot];
    register uint16_t level;
    uint16_t voice = (rhythm_mode ? slot_voice_rhythm : slot_voice_melodic)[slot];

    level = OPL_LEVEL_MAX - (params->level & OPL_LEVEL_MAX);
    if (opl_slot_is_carrier[slot] || params->fm == 0 || rhythm_mode && voice > VOICE_BASS_DRUM) level = (uint16_t)(level * voice_volume[voice] + OPL_VOLUME_ROUND) >> 7;
    level = (uint16_t)(level * channel_volumes[voice]) >> 7;
    if (level > OPL_LEVEL_MAX) level = OPL_LEVEL_MAX;
    opl_write(OPL_REG_LEVEL + opl_slot_offsets[slot], OPL_LEVEL_MAX - level | params->ksl << 6);
}

/* 1755 */
static void opl_write_slot_waveform(uint16_t slot)
{
    opl_write(OPL_REG_WAVEFORM + opl_slot_offsets[slot], wave_select_enable ? slot_params[slot].waveform & 3 : 0);
}

/* 1795 */
static void opl_write_slot_am_vib_multi(uint16_t slot)
{
    register OplSlotParams *params = &slot_params[slot];

    _DL = params->multiple & NIBBLE_MASK;
    if (params->am) _DL |= OPL_AM_BIT;
    if (params->vibrato) _DL |= OPL_VIBRATO_BIT;
    if (params->sustain_type) _DL |= OPL_SUSTAIN_BIT;
    if (params->ksr) _DL |= OPL_KSR_BIT;
    opl_write(OPL_REG_AM_VIB_MULTI + opl_slot_offsets[slot], _DL);
}

/* 17ec */
static void opl_write_slot_sustain_release(uint16_t slot)
{
    register OplSlotParams *params = &slot_params[slot];

    opl_write(OPL_REG_SUSTAIN_RELEASE + opl_slot_offsets[slot], params->sustain_level << 4 | params->release & NIBBLE_MASK);
}

/* 182d */
static void opl_write_slot_attack_decay(uint16_t slot)
{
    register OplSlotParams *params = &slot_params[slot];

    opl_write(OPL_REG_ATTACK_DECAY + opl_slot_offsets[slot], params->attack << 4 | params->decay & NIBBLE_MASK);
}

/* 186e Only the modulator has these parameters */
static void opl_write_feedback(uint16_t slot)
{
    register OplSlotParams *params = &slot_params[slot];

    if (opl_slot_is_carrier[slot] != 0) return;
    _DL = params->feedback << 1;            /* DL: shorter than a variable */
    if (params->fm == 0) _DL |= 1;
    opl_write(OPL_REG_FEEDBACK + slot_voice_melodic[slot], _DL);
}

/* 18b7 */
void opl_write_slot_all(uint16_t slot)
{
    opl_write_rhythm_reg();
    opl_write_note_select();
    opl_write_slot_level(slot);
    opl_write_feedback(slot);
    opl_write_slot_attack_decay(slot);
    opl_write_slot_sustain_release(slot);
    opl_write_slot_am_vib_multi(slot);
    opl_write_slot_waveform(slot);
}

/* 18f8 The register that contains a parameter of a slot. Only opl_set_slot_param uses it */
static void opl_write_slot_param(uint16_t slot, uint16_t param)
{
    switch (param) {
    case PARAM_AM_DEPTH:
    case PARAM_VIBRATO_DEPTH:
    case PARAM_RHYTHM_MODE:
        opl_write_rhythm_reg();
        break;
    case PARAM_NOTE_SELECT:
        opl_write_note_select();
        break;
    case PARAM_KSL:
    case PARAM_LEVEL:
        opl_write_slot_level(slot);
        break;
    case PARAM_FM:
    case PARAM_FEEDBACK:
        opl_write_feedback(slot);
        break;
    case PARAM_ATTACK:
    case PARAM_DECAY:
        opl_write_slot_attack_decay(slot);
        break;
    case PARAM_RELEASE:
    case PARAM_SUSTAIN_LEVEL:
        opl_write_slot_sustain_release(slot);
        break;
    case PARAM_MULTIPLE:
    case PARAM_VIBRATO:
    case PARAM_SUSTAIN_TYPE:
    case PARAM_KSR:
    case PARAM_AM:
        opl_write_slot_am_vib_multi(slot);
        break;
    case PARAM_WAVEFORM:
        opl_write_slot_waveform(slot);
    }
}

/* 19ba Changes one parameter of a slot. Nothing calls it, in the original either */
void opl_set_slot_param(uint16_t slot, uint16_t param, uint8_t value)
{
    ((uint8_t *)&slot_params[slot])[param] = value;
    opl_write_slot_param(slot, param);
}
