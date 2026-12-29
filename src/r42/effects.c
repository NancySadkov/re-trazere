/* The two voices of a sound effect. */
#include "r42.h"

/* 01b9 */
static void sfx_set_period(void)
{
    voice->period = note_periods[(voice->note + voice->transpose) & NOTE_INDEX_MASK];
}

/* 0145 One tick: counts the note, else slides */
void sfx_voice_tick(void)
{
    register uint8_t *next = voice->data_ptr;

    voice->ticks_left--;
    if (voice->ticks_left != 0) {
        if (voice->note_slide != 0) {                           /* 01ac */
            voice->note += voice->note_slide;
            sfx_set_period();
        }
        if (voice->pitch_slide_count != 0) {                    /* 019c */
            voice->pitch_slide_count--;
            voice->period += voice->pitch_slide_step;
        }
        return;
    }
    for (;;) {
        _AL = *next++;
        if (_AL < FIRST_COMMAND) {
            voice->note = _AL;
            sfx_set_period();
            voice->sounding = SFX_SOUNDING;
            break;
        }
        if (_AL >= OP_NOTE_LENGTH) voice->note_length = _AL - NOTE_LENGTH_BIAS;
        else switch (_AL) {
        case OP_SLIDE_UP:
            voice->note_slide = 1;
            continue;
        case OP_SLIDE_DOWN:
            voice->note_slide = -1;
            continue;
        case OP_PITCH_SLIDE:
            voice->pitch_slide_step = WORD_AT(next);
            voice->pitch_slide_count = next[2];
            next += 3;
            continue;
        case OP_TRANSPOSE:
            voice->transpose = *next++;
            continue;
        case OP_JUMP:
            next = DATA_PTR(uint8_t, WORD_AT(next));
            continue;
        case OP_REST:
            voice->sounding = voice->note_slide = 0;
            if (!(sfx_voice_a.sounding | sfx_voice_b.sounding)) speaker_off();
            /* and as a tie */
        case OP_TIE:
            goto end_of_step;
        case OP_STOP_ALL:
            stop_everything();
            return;
        case OP_JUMP_ORDER:                                     /* the voice becomes one of the music */
            voice->order_ptr = DATA_PTR(uint16_t, WORD_AT(next));
            start_pattern();
            run_music();
            return;
        case OP_END_SFX:
            stop_effect();
            return;
        case OP_REQUEST_SONG:
            WORD_AT(&music_request) = *next;                    /* current_song = 0 */
            return;
        }                                                       /* others: nothing */
    }
end_of_step:
    voice->data_ptr = next;
    voice->ticks_left = voice->note_length;
}
