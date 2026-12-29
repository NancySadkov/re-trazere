/* The parameters of the operator slots at the start; also used when a song changes a voice. */
#include "s00.h"

/* 1e64 */
void opl_set_slot_params(uint16_t slot, OplSlotWords *params, uint8_t waveform)
{
    register uint8_t *dest = (uint8_t *)&slot_params[slot];
    register uint16_t *source = (uint16_t *)params;

    do *dest++ = *source++; while (source < (uint16_t *)(params + 1));
    *dest = waveform & 3;
    opl_write_slot_all(slot);
}

/* 1e34 The same from bytes, with waveform 0 */
static void set_slot_params_bytes(uint16_t slot, OplSlotParams *params)
{
    register uint8_t *source = (uint8_t *)params;
    register uint16_t *dest = (uint16_t *)&slot_param_words;

    do *dest++ = *source++; while (dest < (uint16_t *)(&slot_param_words + 1));
    opl_set_slot_params(slot, &slot_param_words, 0);
}

/* 1d8d */
void opl_load_default_timbres(void)
{
    register uint16_t slot;

    for (slot = 0; slot < OPL_SLOT_COUNT; slot++) set_slot_params_bytes(slot, opl_slot_is_carrier[slot] ? &default_carrier_params : &default_modulator_params);
    if (rhythm_mode == 0) return;
    set_slot_params_bytes(SLOT_BASS_MODULATOR, &default_bass_modulator_params);
    set_slot_params_bytes(SLOT_BASS_CARRIER, &default_bass_carrier_params);
    set_slot_params_bytes(SLOT_SNARE, &default_snare_params);
    set_slot_params_bytes(SLOT_TOM, &default_tom_params);
    set_slot_params_bytes(SLOT_CYMBAL, &default_cymbal_params);
    set_slot_params_bytes(SLOT_HIHAT, &default_hihat_params);
}
