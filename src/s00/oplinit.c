/* Finding the AdLib card and its state at the start. */
#include "s00.h"

/* 2319 */
static uint8_t opl_read_status(void)
{
    return inportb(opl_port);
}

/* Stops both timers and clears their flags */
static void reset_timers(void)
{
    opl_write(OPL_REG_TIMER_CONTROL, OPL_TIMERS_MASKED);
    opl_write(OPL_REG_TIMER_CONTROL, OPL_TIMERS_RESET);
}

/* 1f67 Does timer 1 run out? */
static bool8 opl_probe(void)
{
    uint8_t before, after;
    register uint16_t i;

    reset_timers();
    before = opl_read_status();
    opl_write(OPL_REG_TIMER1, OPL_TIMER1_LAST);
    opl_write(OPL_REG_TIMER_CONTROL, OPL_TIMER1_START);
    for (i = OPL_PROBE_READS; i != 0; i--) opl_read_status();
    after = opl_read_status();
    reset_timers();
    return (before & OPL_STATUS_MASK) != 0 || (after & OPL_STATUS_MASK) != OPL_STATUS_TIMER1;
}

/* 1eea Semitones of a full pitch bend */
void opl_set_bend_range(uint16_t semitones)
{
    if (semitones > OPL_BEND_RANGE_MAX) semitones = OPL_BEND_RANGE_MAX;
    if (semitones == 0) semitones = 1;
    opl_bend_range = semitones;
}

/* 1f01 */
static void enable_wave_select(void)
{
    register uint16_t slot;

    wave_select_enable = OPL_WAVE_SELECT_BIT;
    for (slot = 0; slot < OPL_SLOT_COUNT; slot++) opl_write(OPL_REG_WAVEFORM + opl_slot_offsets[slot], 0);
    opl_write(OPL_REG_WAVE_ENABLE, wave_select_enable);
}

/* 1cad, 1d2d, 1e9a. The original could also start in the rhythm mode, with notes for tom and snare, but never does */
static void opl_reset(void)
{
    register uint16_t i;

    for (i = 1; i <= OPL_REG_LAST; i++) opl_write(i, 0);
    opl_write(OPL_REG_TIMER_CONTROL, OPL_TIMERS_OFF);
    for (i = 0; i < MELODIC_VOICE_COUNT; i++) {
        voice_pitch_bend[i] = PITCH_BEND_CENTRE;
        voice_key_on[i] = voice_note[i] = 0;
    }
    for (i = 0; i < RHYTHM_VOICE_COUNT; i++) voice_volume[i] = OPL_VOLUME_MAX;
    rhythm_mode = rhythm_keys_down = 0;
    opl_voice_count = MELODIC_VOICE_COUNT;
    opl_load_default_timbres();
    opl_write_rhythm_reg();
    opl_am_depth = opl_vibrato_depth = opl_note_select = 0;
    opl_write_rhythm_reg();
    opl_write_note_select();
    opl_set_bend_range(1);
    enable_wave_select();
}

/* 1ca1 FAILED = no card there. It is reset anyway */
bool8 opl_detect_and_reset(void)
{
    uint8_t result;

    opl_port = OPL_PORT;
    result = opl_probe();
    opl_reset();
    return result;
}
