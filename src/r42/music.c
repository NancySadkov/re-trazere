/* The voices of the music: opcodes of the patterns, envelope, slides, vibrato, arpeggio. */
#include "r42.h"

/* 02c4 With the order list in AX, 0 = the song does not use the voice */
void init_music_voice(void)
{
    register Offset *order_list = DATA_PTR(uint16_t, _AX);

    voice->flags = voice->note_slide = voice->pitch_slide_count = voice->detune_count_reload = voice->sounding = 0;
    voice->detune = 0;
    voice->ticks_left = 1;
    if (order_list == DATA_PTR(uint16_t, 0)) return;
    voice->data_ptr = DATA_PTR(uint8_t, *order_list++);
    voice->order_ptr = order_list;
    voice->enabled = TRUE;
}

/* 04da The divisor for a note (AL). The speaker must be programmed again */
static void music_set_period(void)
{
    voice->period = note_periods[(_AL + voice->transpose + MUSIC_NOTE_OFFSET) & NOTE_INDEX_MASK] + voice->detune;
    output_voice_mask = VOICE_REPROGRAM;
    voice->detune_count = voice->detune_count_reload;
}

static void add_to_period(void)                                 /* AX */
{
    voice->period += _AX;
    output_voice_mask = VOICE_REPROGRAM;
}

/* A lower volume; the note ends when it becomes too small */
static void lower_volume(void)                                  /* DL */
{
    _AL = voice->volume - _DL;
    if ((int8_t)_AL >= MIN_AUDIBLE_VOLUME) {
        voice->volume = _AL;
        return;
    }
    voice->sounding = 0;
    silence_when_music_rests();
}

/* 0528 Attack, then decay, or release after the release point */
static void music_envelope(void)
{
    if (voice->attack_count != 0) {
        voice->attack_timer--;
        if (voice->attack_timer != 0) return;
        voice->attack_timer = voice->attack_speed;
        voice->attack_count--;
        voice->volume += voice->attack_step;
    }
    else if (voice->releasing != 0) {
        voice->release_timer--;
        if (voice->release_timer != 0) return;
        voice->release_timer = voice->release_speed;
        _DL = voice->release_step;
        lower_volume();
    }
    else if (voice->decay_count != 0) {
        voice->decay_timer--;
        if (voice->decay_timer != 0) return;
        voice->decay_timer = voice->decay_speed;
        voice->decay_count--;
        _DL = voice->decay_step;
        lower_volume();
    }
}

/* 078f After vibrato_delay ticks of the note, or in a tied note: the divisor goes up and down, by more and more when vibrato_growth is set */
static void music_vibrato(void)
{
    if (voice->data_ptr[-1] != OP_TIE && (uint8_t)(voice->note_length - voice->vibrato_delay) < voice->ticks_left) return;
    if (voice->vibrato_depth == 0) return;
    if (voice->vibrato_growth != 0) {
        voice->vibrato_growth_timer--;
        if (voice->vibrato_growth_timer == 0) {
            voice->vibrato_growth_timer = voice->vibrato_growth;
            voice->vibrato_depth++;
        }
    }
    voice->vibrato_timer--;
    if (voice->vibrato_timer == 0) {
        voice->vibrato_timer = voice->vibrato_period;
        voice->flags ^= VOICE_VIBRATO_UP;
        return;
    }
    _AX = voice->vibrato_depth;
    if ((voice->flags & VOICE_VIBRATO_UP) == 0) _AX = -_AX;
    add_to_period();
}

/* 04b6 */
static void music_arpeggio(void)
{
    if ((voice->flags & VOICE_ARPEGGIO) == 0) return;
    _AL = voice->arpeggio_ptr[voice->arpeggio_index++];
    if (_AL & ARPEGGIO_LAST) {
        voice->arpeggio_index = 0;
        _AL &= ~ARPEGGIO_LAST;
    }
    _AL += voice->note;
    music_set_period();
}

/* Parameters from an instrument or behind an opcode, which has them in the same order */
#define param DATA_PTR(uint8_t, _BX)

/* 0632 Release point, speed and step */
static void set_release(void)
{
    voice->release_point = param[0];
    voice->release_timer = voice->release_speed = param[1] >> 4;
    voice->release_step = param[1] & NIBBLE_MASK;
}

/* 0696 Delay, depth, half period */
static void set_vibrato(void)
{
    voice->vibrato_delay = param[0];
    voice->vibrato_depth = voice->vibrato_depth_reload = param[1];
    voice->vibrato_timer = param[2];
    voice->vibrato_period = param[2] << 1;
}

/* 06cc Written, but never used: they are for the noise channel of a sound chip */
static void set_noise(void)
{
    noise_param_b = param[0];
    noise_param_a = param[1];
    WORD_AT(&noise_param_c) = WORD_AT(param + 2);               /* and noise_param_d */
    noise_voice_mask |= voice->voice_mask;
}

/* 03bb Instrument AL */
static void set_instrument(void)
{
    register InstrumentDef *instrument = &instrument_table[_AL & INSTRUMENT_INDEX_MASK];

    voice->flags = VOICE_VIBRATO_UP;
    voice->detune_count_reload = 0;
    voice->detune = 0;
    voice->transpose = instrument->transpose;
    voice->start_volume = instrument->start_volume;
    voice->attack = instrument->attack;
    voice->decay = instrument->decay;
    voice->attack_timer = voice->attack_speed = instrument->attack_decay_speeds >> 4;
    voice->decay_timer = voice->decay_speed = instrument->attack_decay_speeds & NIBBLE_MASK;
    _BX = DATA_OFFSET(&instrument->release_point);
    set_release();
    _BX = DATA_OFFSET(&instrument->vibrato_delay);
    set_vibrato();
    voice->vibrato_growth_timer = voice->vibrato_growth = instrument->vibrato_growth;
    if (instrument->type == INSTRUMENT_NOISE) {
        _BX = DATA_OFFSET(instrument->noise_params);
        set_noise();
    }
}

/* 0321 */
static void start_note(void)                                    /* AL */
{
    voice->note = _AL;
    music_set_period();
    voice->volume = voice->start_volume;
    voice->releasing = 0;
    voice->vibrato_timer = voice->vibrato_period >> 1;
    voice->vibrato_depth = voice->vibrato_depth_reload;
    voice->attack_count = voice->attack & NIBBLE_MASK;
    voice->attack_step = voice->attack >> 4;
    voice->decay_count = voice->decay & NIBBLE_MASK;
    voice->decay_step = voice->decay >> 4;
    voice->sounding = TRUE;
    music_envelope();
}

/* 0502 Next entry of the order list */
void start_pattern(void)
{
    voice->data_ptr = DATA_PTR(uint8_t, *voice->order_ptr++);
}

/* 0321 Executes opcodes up to the next note, tie or rest */
void run_music(void)
{
    register uint8_t *next = voice->data_ptr;

    for (;;) {
        _AL = *next++;
        if (_AL < FIRST_COMMAND) {
            start_note();
            break;
        }
        if (_AL >= OP_NOTE_LENGTH) voice->note_length = _AL - NOTE_LENGTH_BIAS;
        else if (_AL >= OP_INSTRUMENT) set_instrument();
        else if (_AL >= OP_VOLUME) voice->start_volume = _AL - OP_VOLUME;
        else if (_AL >= OP_ARPEGGIO) {
            voice->arpeggio_ptr = arpeggio_ptrs[_AL - OP_ARPEGGIO];
            voice->arpeggio_index = 0;
            voice->flags |= VOICE_ARPEGGIO;
        }
        else switch (_AL) {
        case OP_NEXT_PATTERN:                                   /* 0 = the list goes on at the address that follows */
            pending_song = music_request;
            if (*voice->order_ptr == 0) {
                next = (uint8_t *)(voice->order_ptr + 1);
        case OP_JUMP_ORDER:
                voice->order_ptr = DATA_PTR(uint16_t, WORD_AT(next));
            }
            start_pattern();
            next = voice->data_ptr;
            continue;
        case OP_SLIDE_UP:
            voice->note_slide = 1;
            continue;
        case OP_SLIDE_DOWN:
            voice->note_slide = -1;
            continue;
        case OP_SET_RELEASE:
            _BX = DATA_OFFSET(next);
            set_release();
            next += 2;
            continue;
        case OP_NOISE_OFF:
            noise_voice_mask &= ~voice->voice_mask;             /* and as arpeggio off */
        case OP_ARPEGGIO_OFF:
            voice->flags &= ~VOICE_ARPEGGIO;
            continue;
        case OP_PITCH_SLIDE:
            voice->pitch_slide_step = WORD_AT(next);
            WORD_AT(&voice->pitch_slide_delay) = WORD_AT(next + 2);     /* and pitch_slide_count */
            next += 4;
            continue;
        case OP_DETUNE:
            voice->detune = WORD_AT(next);
            voice->detune_step = WORD_AT(next + 2);
            voice->detune_count_reload = next[4];
            next += 5;
            continue;
        case OP_DETUNE_OFF:
            voice->detune_count_reload = 0;
            voice->detune = 0;
            continue;
        case OP_VIBRATO:
            _BX = DATA_OFFSET(next);
            set_vibrato();
            next += 3;
            voice->flags |= VOICE_VIBRATO | VOICE_VIBRATO_UP;
            continue;
        case OP_VIBRATO_OFF:                                    /* original bug: the flag is not tested, the vibrato goes on */
            voice->flags &= ~VOICE_VIBRATO;
            continue;
        case OP_NOISE_PARAMS:
        case OP_NOISE_PARAMS_ALT:
            _BX = DATA_OFFSET(next);
            set_noise();
            next += 4;
            continue;
        case OP_TRANSPOSE:
            voice->transpose = *next++;
            continue;
        case OP_SET_MARKER:
            song_marker = *next++;
            continue;
        case OP_SET_TEMPO:
            song_tempo = *next++;
            continue;
        case OP_JUMP:
            next = DATA_PTR(uint8_t, WORD_AT(next));
            pending_song = music_request;
            continue;
        case OP_REST:
            voice->volume = voice->sounding = 0;                /* and as a tie */
        case OP_TIE:
            goto end_of_step;
        case OP_STOP_ALL:
            stop_everything();
            return;
        case OP_END_SFX:
            stop_effect();
            return;
        case OP_REQUEST_SONG:
            WORD_AT(&music_request) = *next;                    /* current_song = 0: it starts with the next tick */
            return;
        }                                                       /* 93h-95h: nothing */
    }
end_of_step:
    voice->data_ptr = next;
    voice->ticks_left = voice->note_length;
}

/* 02f6 One tick. The notes count in steps of song_tempo ticks */
void music_voice_tick(void)
{
    if (voice->enabled == 0) return;
    if (tempo_counter == 0) {
        voice->ticks_left--;
        if (voice->ticks_left == 0) {
            run_music();
            return;
        }
        if (voice->note_slide != 0) {                           /* 04a6 */
            voice->note += voice->note_slide;
            _AL = voice->note;
            music_set_period();
        }
        if (voice->release_point == voice->ticks_left && *voice->data_ptr != OP_TIE) {     /* 05a0 */
            voice->releasing = TRUE;
            voice->note_slide = 0;
            voice->flags &= ~VOICE_FLAG_02;
        }
    }
    music_envelope();
    if (voice->pitch_slide_delay != 0) voice->pitch_slide_delay--;              /* 076e */
    if (voice->pitch_slide_delay == 0 && voice->pitch_slide_count != 0) {
        voice->pitch_slide_count--;
        _AX = voice->pitch_slide_step;
        add_to_period();
    }
    if (voice->detune_count_reload != 0 && voice->detune_count != 0) {          /* 0753 */
        voice->detune_count--;
        _AX = voice->detune_step;
        add_to_period();
    }
    music_vibrato();
    music_arpeggio();
}
