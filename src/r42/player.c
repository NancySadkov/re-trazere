/* The frame of the player: requests of the game, tempo, output to the speaker. */
#include "r42.h"

/* 071a Clears the requests and all music voices. Also opcode 90h */
void stop_everything(void)
{
    WORD_AT(&music_request) = 0;                /* and current_song */
    pending_song = noise_voice_mask = current_sfx = 0;
    FIRST_MUSIC_VOICE;
    do {
        voice->transpose = voice->enabled = voice->volume = 0;
        NEXT_VOICE;
    } while (voice <= &music_voice_d);
    speaker_off();
}

/* 026a Takes the request when no song plays. Songs start at 1; numbers from MUSIC_REQUEST_LIMIT on only stop */
static void start_requested_song(void)
{
    register uint16_t song;
    register uint8_t *def;

    if (current_song == 0) pending_song = music_request;
    song = pending_song;
    if (song == 0) return;
    stop_everything();
    if (song >= MUSIC_REQUEST_LIMIT) return;
    current_song = song;
    FIRST_MUSIC_VOICE;
    def = (uint8_t *)&song_table[song - 1];
    song_tempo = *def++;
    do {
        _AX = WORD_AT(def);
        init_music_voice();
        def += 2;
        NEXT_VOICE;
    } while (voice <= &music_voice_d);
    tempo_counter = 1;
    noise_level = NOISE_LEVEL_DEFAULT;
    song_marker = 0;
}

/* Voice a or b with the start of its stream in AX */
static void start_effect_voice(void)
{
    voice->data_ptr = DATA_PTR(uint8_t, _AX);
    voice->note_slide = voice->pitch_slide_count = voice->transpose = 0;
    voice->ticks_left = 1;
}

/* 05bb Effects count from 1. A larger number than SFX_REQUEST_MAX stops the effect.
   Original bug: the numbers 81h to FFh count as negative and start effect number - 80h; 80h plays whatever lies at offset 0 */
static void start_requested_sfx(void)
{
    register SfxDef *def;

    _AL = sfx_request;
    if (_AL == 0) return;
    current_sfx = _AL;
    sfx_request = 0;
    if ((int8_t)_AL > SFX_REQUEST_MAX) {
        current_sfx = sfx_voice_a.sounding = sfx_voice_b.sounding = 0;
        return;
    }
    def = &sfx_table[(_AL & EFFECT_NUMBER_MASK) - 1];
    SELECT_VOICE(sfx_voice_a);
    _AX = def->voice_a_stream;
    start_effect_voice();
    NEXT_VOICE;
    _AX = def->voice_b_stream;
    start_effect_voice();
    sfx_voice_toggle = 0;
}

/* 060e */
static void stop_requested_sfx(void)
{
    _AL = sfx_stop_request;
    sfx_stop_request = 0;
    if (_AL != 0 && _AL == current_sfx) stop_effect();
}

/* 0209 One voice each tick, in turn: this gives the impression of several voices */
static void output_music_voice(void)
{
    if (current_song == 0) return;
    if (silence_when_music_rests()) return;
    do {
        output_voice_index = (output_voice_index + 1) & (MUSIC_VOICES - 1);
        SELECT_VOICE(*music_voice_ptrs[output_voice_index]);
    } while (voice->sounding == 0);
    _AL = voice->voice_mask;
    if (_AL == output_voice_mask) return;                       /* it is on the speaker already */
    output_voice_mask = _AL;
    _BL = inportb(PORT_KBD_CONTROL);                            /* set_speaker_period leaves BX alone */
    outportb(PORT_KBD_CONTROL, _BL & SPEAKER_OFF_MASK);
    set_speaker_period();
    outportb(PORT_KBD_CONTROL, _BL | SPEAKER_GATE_BITS);
}

/* 006a Called 54.6 times per second. An effect replaces the music on the speaker, but the music goes on silently */
void player_tick(void)
{
    start_requested_song();
    stop_requested_sfx();
    start_requested_sfx();
    if (current_song != 0) {
        tempo_counter--;
        FIRST_MUSIC_VOICE;
        do {
            music_voice_tick();
            NEXT_VOICE;
        } while (voice <= &music_voice_d);
        if (tempo_counter == 0) tempo_counter = song_tempo;
    }
    if (current_sfx == 0) {
        output_music_voice();
        return;
    }
    SELECT_VOICE(sfx_voice_a);
    sfx_voice_tick();
    NEXT_VOICE;
    sfx_voice_tick();
    speaker_off();
    sfx_voice_toggle ^= 1;
    if (sfx_voice_toggle) SELECT_VOICE(sfx_voice_a);
    if (voice->sounding != 0) {
        set_speaker_period();
        outportb(PORT_KBD_CONTROL, inportb(PORT_KBD_CONTROL) | SPEAKER_GATE_BITS);
    }
}
