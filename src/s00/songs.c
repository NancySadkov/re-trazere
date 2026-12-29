/* Stopping songs and asking for them. */
#include "s00.h"

/* The music bank: word number of songs, a long offset for each */
void set_music_bank(Offset offset, Segment segment)
{
    music_bank_segment = SEGMENT(PARAGRAPH(segment) + (offset >> 4));
    music_bank_offset = offset & PARAGRAPH_MASK;
}

/* 05a9, 2ce3 */
void silence_voices(uint16_t voice_mask)
{
    register uint16_t voice;

    for (voice = 0; voice < MELODIC_VOICE_COUNT; voice++) {
        if (voice_mask & 1) {
            if (active_devices & DEV_ADLIB) {
                opl_set_voice_volume(voice, 0);
                opl_note_off(voice);
            }
            else if (active_devices & DEV_ROLAND) roland_all_notes_off(voice + 1);
        }
        voice_mask >>= 1;
    }
}

/* 0408 */
void stop_all_songs(void)
{
    register uint16_t i;
    register SongSlot *song;

    silence_voices(ALL_VOICES);
    if (active_devices & DEV_ADLIB)
        for (i = MELODIC_VOICE_COUNT; i < RHYTHM_VOICE_COUNT; i++) {
            opl_set_voice_volume(i, 0);
            opl_note_off(i);
        }
    for (i = 0; i < SONG_SLOT_COUNT; i++) {
        song = song_slot_ptrs[i];
        song->active = 0;
        song->voice_mask = 0;
    }
}

/* Does the song have this number, or with SONG_LOOP this first voice? */
static bool8 song_matches(SongSlot *song, uint8_t song_or_voice)
{
    if (!song->active) return FALSE;
    if (song_or_voice & SONG_LOOP) return song->first_voice == (song_or_voice & SONG_NUMBER_MASK);
    return song->song_number == song_or_voice;
}

/* 0453 */
bool8 stop_matching_songs(uint8_t song_or_voice)
{
    register SongSlot *song;
    register uint16_t i;
    bool8 result = FAILED;

    if (song_or_voice < SONG_LOOP && song_or_voice >= FARBYTE(music_bank_segment, music_bank_offset)) return FAILED;
    for (i = 0; i < SONG_SLOT_COUNT; i++) {
        current_slot_index = i;
        song = song_slot_ptrs[i];
        if (song_matches(song, song_or_voice)) {
            song->active = 0;
            silence_voices(song->voice_mask);
            song->voice_mask = 0;
            result = OK;
        }
    }
    return result;
}

/* 050b */
bool8 find_playing_song(uint8_t song_or_voice)
{
    register uint16_t i;

    if (song_or_voice < SONG_LOOP && song_or_voice >= FARBYTE(music_bank_segment, music_bank_offset)) return FAILED;
    for (i = 0; i < SONG_SLOT_COUNT; i++) if (song_matches(song_slot_ptrs[i], song_or_voice)) return OK;
    return FAILED;
}

/* 05ce */
bool8 get_song_voice_mask(uint8_t song_number, uint8_t first_voice)
{
    register SongSlot *song;
    register uint16_t i;

    for (i = 0; i < SONG_SLOT_COUNT; i++) {
        song = song_slot_ptrs[i];
        if (song->active && song->song_number == song_number && song->first_voice == first_voice) {
            driver_result = song->voice_mask;
            return OK;
        }
    }
    driver_result = 0;
    return FAILED;
}

/* 056d, 058a */
bool8 voice_exists(uint8_t voice)
{
    return voice < (rhythm_mode ? RHYTHM_VOICE_COUNT : MELODIC_VOICE_COUNT);
}
