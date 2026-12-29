/* The events of a song on the AdLib card. */
#include "midi.h"

/* 1113 The music bank for AdLib may have a byte behind the list of songs: the volume of all voices.
   Original bug: it is read without the offset of the bank, which is always 0 in the game */
bool8 adlib_init(uint8_t bank_only)
{
    register uint16_t i;
    uint8_t volume;

    i = FARWORD(music_bank_segment, music_bank_offset) * 4 + 2;
    if (FARWORD(music_bank_segment, music_bank_offset + 2) != i) {
        volume = FARBYTE(music_bank_segment, i);
        for (i = 0; i < MELODIC_VOICE_COUNT; i++) channel_volumes[i] = volume;
    }
    if (!bank_only && opl_detect_and_reset()) return FAILED;
    for (i = 0; i < RHYTHM_VOICE_COUNT; i++) {
        voice_velocity[i] = 0;
        opl_set_voice_volume(i, 0);
        opl_note_off(i);
        if (i < SONG_SLOT_COUNT) song_slot_ptrs[i]->active = 0;
    }
    return OK;
}

/* 0ea1, 0f73 Notes, volume and pitch; other events are skipped */
void adlib_channel_event(uint8_t status)
{
    register uint16_t voice = (uint8_t)((status & MIDI_CHANNEL_MASK) + song->first_voice);
    uint8_t data1, data2;

    data1 = READ_SONG_BYTE(*song->track_pos_ptr);
    data2 = READ_SONG_BYTE(*song->track_pos_ptr + 1);
    status = status >> 4 & 7;
    *song->track_pos_ptr += midi_event_data_sizes[status];
    if (voice >= RHYTHM_VOICE_COUNT) return;
    switch (status) {
    case EVENT_NOTE_OFF:
        opl_note_off(voice);
        break;
    case EVENT_NOTE_ON:
        voice_velocity[voice] = data2;
        if (data2) opl_set_voice_volume(voice, data2);
        opl_note_off(voice);
        if (data2) opl_note_on(voice, data1);
        break;
    case EVENT_CHANNEL_PRESSURE:
        data2 = data1;
    case EVENT_POLY_AFTERTOUCH:
        voice_velocity[voice] = data2;
        opl_set_voice_volume(voice, data2);
        break;
    case EVENT_PITCH_BEND:
        opl_set_voice_pitch(voice, data2 << 7 | data1);
        break;
    }
}
