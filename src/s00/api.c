/* The functions that the programs call (AH selects one, see entry.asm). */
#include "s00.h"

/* AH = 2 does not come here: entry.asm calls driver_tick */
bool8 api_unavailable(void)
{
    return FAILED;
}

/* 00fc AL = wanted devices, DX:CX = music bank for AdLib or Roland (not both), ES:BX = sample bank for the Sound Blaster.
   Result: the devices that work. With DEV_CHANGE_BANKS the active devices get new banks */
bool8 api_init(void)
{
    uint8_t devices = _AL;
    Offset sample_offset = _BX;
    Segment sample_segment = SEGMENT(_ES);
    Offset bank_offset = _CX;
    Segment bank_segment = SEGMENT(_DX);

    LOW_BYTE(driver_result) = 0;
    if (devices & DEV_CHANGE_BANKS) {
        if (!(devices & active_devices)) return FAILED;
        if (active_devices & DEV_SOUND_BLASTER) {
            sb_init(TRUE, sample_offset, sample_segment);
            LOW_BYTE(driver_result) = DEV_SOUND_BLASTER;
        }
        if (active_devices & DEV_MUSIC) set_music_bank(bank_offset, bank_segment);
        if (active_devices & DEV_ADLIB) {
            adlib_init(TRUE);
            LOW_BYTE(driver_result) |= DEV_ADLIB;
        }
        else if (active_devices & DEV_ROLAND) LOW_BYTE(driver_result) |= DEV_ROLAND;
        return OK;
    }
    if ((devices & DEV_MUSIC) == DEV_MUSIC) devices = 0;
    if (devices & DEV_SOUND_BLASTER && sb_init(FALSE, sample_offset, sample_segment)) {
        devices &= ~DEV_SOUND_BLASTER;
        sample_bank_offset = PARAGRAPH(sample_bank_segment = SEGMENT(0));
    }
    if (devices & DEV_MUSIC) {
        set_music_bank(bank_offset, bank_segment);
        if (devices & DEV_ADLIB ? adlib_init(FALSE) : roland_init()) {
            devices &= ~DEV_MUSIC;
            music_bank_offset = PARAGRAPH(music_bank_segment = SEGMENT(0));
        }
    }
    if (!(devices & (DEV_MUSIC | DEV_SOUND_BLASTER))) {
        active_devices = 0;
        return FAILED;
    }
    active_devices = LOW_BYTE(driver_result) = devices;
    return OK;
}

/* 01c6 AL = number of the song or effect, SONG_LOOP = repeat; BL = first voice. An effect with samples may do without a song */
bool8 api_play(void)
{
    uint8_t number = _AL, first_voice = _BL;

    if (active_devices == 0) return FAILED;
    effect_result = ACTIVE;
    if (active_devices & DEV_SOUND_BLASTER && !sb_start_effect(number)) {
        if (LOW_BYTE(driver_result) == 0) return OK;
        effect_result = 0;
    }
    if (active_devices & DEV_MUSIC && !start_song(number, first_voice)) return OK;
    return effect_result;
}

/* 0206 AH = 2, called by the timer interrupt */
bool8 driver_tick(void)
{
    if (active_devices == 0) return FAILED;
    if (active_devices & DEV_SOUND_BLASTER) sb_sequencer_tick();
    if (active_devices & DEV_MUSIC) music_tick();
    return OK;
}

/* 0225 */
bool8 api_stop_all(void)
{
    if (active_devices == 0) return FAILED;
    if (active_devices & DEV_SOUND_BLASTER) {
        effect_active = 0;
        sb_stop_sample();
    }
    if (active_devices & DEV_MUSIC) stop_all_songs();
    return OK;
}

/* 024a AL = number, or SONG_LOOP + first voice. FAILED = nothing to stop */
bool8 api_stop_song(void)
{
    uint8_t song_or_voice = _AL;

    if (active_devices == 0) return FAILED;
    effect_result = ACTIVE;
    if (active_devices & DEV_SOUND_BLASTER && (song_or_voice & SONG_LOOP || song_or_voice == effect_number)) {
        effect_active = 0;
        sb_stop_sample();
        effect_result = 0;
    }
    if (active_devices & DEV_MUSIC && !stop_matching_songs(song_or_voice)) return OK;
    return effect_result;
}

/* 0295 AL as before. FAILED = it does not play.
   Original bug: with a Sound Blaster the number is lost, so that the music is searched for song 0 or first voice 7Fh */
bool8 api_is_playing(void)
{
    uint8_t song_or_voice = _AL;

    if (active_devices == 0) return FAILED;
    effect_result = ACTIVE;
    if (active_devices & DEV_SOUND_BLASTER && (song_or_voice & SONG_LOOP || song_or_voice == effect_number)) {
        song_or_voice = effect_active | sb_sample_active;
        if (song_or_voice) effect_result = 0;
    }
    if (active_devices & DEV_MUSIC && !find_playing_song(song_or_voice)) return OK;
    return effect_result;
}

/* 02de AL = voice, BL = volume, 128 = 100 percent; for the next notes */
bool8 api_set_voice_volume(void)
{
    uint8_t voice = _AL, volume = _BL;

    if (!(active_devices & DEV_MUSIC) || !voice_exists(voice)) return FAILED;
    channel_volumes[voice] = volume;
    return OK;
}

/* 02eb AL = voice, BX = pitch, 256 = 1.0. Not for Roland */
bool8 api_set_voice_pitch(void)
{
    uint8_t voice = _AL;
    uint16_t scale = _BX;

    if (active_devices & DEV_SOUND_BLASTER && voice == SAMPLE_VOICE) {
        voice_pitch_scale[0] = scale;                   /* original bug: this is also the scale of AdLib voice 0 */
        return OK;
    }
    if (!(active_devices & DEV_ADLIB)) return FAILED;
    if (voice_exists(voice)) voice_pitch_scale[voice] = scale;
    return OK;
}

/* 0310 BX = mask of voices */
bool8 api_silence_voices(void)
{
    uint16_t voice_mask = _BX;

    if (active_devices == 0) return FAILED;
    if (active_devices & DEV_SOUND_BLASTER && voice_mask & SAMPLE_VOICE_BIT) sb_stop_sample();
    silence_voices(voice_mask);
    return OK;
}

/* 0342 AL = song, BL = first voice. Result: mask of the voices that the song has changed; 0 when only the effect plays */
bool8 api_get_song_voices(void)
{
    uint8_t song_number = _AL, first_voice = _BL;

    if (active_devices == 0) return FAILED;
    effect_result = ACTIVE;
    if (active_devices & DEV_SOUND_BLASTER && effect_active | sb_sample_active && (song_number & SONG_NUMBER_MASK) == effect_number) effect_result = 0;
    if (!(active_devices & DEV_MUSIC && !get_song_voice_mask(song_number, first_voice)) && effect_result) return FAILED;
    if (effect_result == 0) driver_result |= SAMPLE_VOICE_BIT;
    return OK;
}

/* 0397 */
bool8 api_shutdown(void)
{
    if (api_stop_all()) return FAILED;
    if (active_devices & DEV_SOUND_BLASTER) {
        sb_shutdown();
        sample_bank_offset = PARAGRAPH(sample_bank_segment = SEGMENT(0));
    }
    if (active_devices & DEV_MUSIC) music_bank_offset = PARAGRAPH(music_bank_segment = SEGMENT(0));
    active_devices = 0;
    return OK;
}

/* 03d3 AL = voice, BL = 0 to 127 */
bool8 api_set_roland_pan(void)
{
    uint8_t voice = _AL, pan = _BL;

    if (!(active_devices & DEV_ROLAND)) return FAILED;
    return roland_set_pan(voice, pan);
}

/* 03e0 AL = mode * 16 + time, BL = level */
bool8 api_set_roland_reverb(void)
{
    uint8_t mode_and_time = _AL, level = _BL;

    if (!(active_devices & DEV_ROLAND)) return FAILED;
    roland_set_reverb(mode_and_time, level);
    return OK;
}

/* 03ee AL = voice, BX = 0 to 3FFFh, 2000h = centre */
bool8 api_set_pitch_bend(void)
{
    uint8_t voice = _AL;
    uint16_t bend = _BX;

    if (active_devices & DEV_ADLIB) opl_set_voice_pitch(voice, bend);
    else if (active_devices & DEV_ROLAND) roland_send_pitch_bend(voice, bend);
    else return FAILED;
    return OK;
}
