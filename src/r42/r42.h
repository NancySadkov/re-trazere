/* R42.BIN, the sound driver for the PC speaker: types, constants, variables and functions.
   Tiny model without a run-time library: code and data lie in one segment, near pointers are offsets from the start of the file.
   The driver runs on the stack of the caller (SS <> DS), so the address of a local variable must never be used.
   LEGGO reserves 18Dh paragraphs, which the original fills to the last byte. The voice the functions work on is therefore not a
   parameter but stays in register SI, as in the original (there DI); all functions preserve SI. For the same reason some functions
   take their only parameter in AL or AX and some byte variables live in AL (_AL is the register in Borland C). */
#ifndef R42_H
#define R42_H

#include <dos.h>
#include <stdint.h>
#include <address.h>

#define NIBBLE_MASK             15
#define TRUE  1
#define FALSE 0

/* ports */
#define PORT_PIT_CH2            0x42
#define PORT_PIT_CONTROL        0x43
#define PORT_KBD_CONTROL        0x61
#define SPEAKER_GATE_BITS       0x03    /* port 61h: bit 0 PIT channel 2 gate, bit 1 speaker data */
#define SPEAKER_OFF_MASK        0xfc    /* port 61h without the speaker bits */
#define PIT_CH2_SQUARE_WAVE     0xb6    /* channel 2, low then high byte, mode 3 */
#define PERIOD_HIGH_MASK        0x1f    /* high byte of the divisor: only 13 bits are used */

/* requests of the game */
#define MUSIC_REQUEST_LIMIT     10      /* this and larger values only stop the music (FFh is used) */
#define EFFECT_NUMBER_MASK      0x7f
#define DRIVER_ID_LENGTH        85
#define SFX_REQUEST_MAX         0x21    /* last accepted effect; the table has one more */

/* opcodes of the music and effect streams; bytes below 80h are notes */
#define FIRST_COMMAND           0x80
#define OP_NEXT_PATTERN         0x80    /* next entry of the order list */
#define OP_SLIDE_UP             0x81    /* one semitone more per tick (also in effects: x) */
#define OP_SLIDE_DOWN           0x82    /* x */
#define OP_SET_RELEASE          0x83    /* point, speed/step nibbles */
#define OP_ARPEGGIO_OFF         0x84
#define OP_PITCH_SLIDE          0x85    /* x: word step, byte delay (music only), byte count */
#define OP_DETUNE               0x86    /* word offset, word step, byte count */
#define OP_DETUNE_OFF           0x87
#define OP_VIBRATO              0x88    /* delay, depth, half period */
#define OP_VIBRATO_OFF          0x89
#define OP_NOISE_OFF            0x8a
#define OP_NOISE_PARAMS         0x8b    /* 4 bytes */
#define OP_NOISE_PARAMS_ALT     0x8c    /* the same */
#define OP_TIE                  0x8d    /* x: go on for one more note length */
#define OP_REST                 0x8e    /* x */
#define OP_TRANSPOSE            0x8f    /* x: semitones */
#define OP_STOP_ALL             0x90    /* x */
#define OP_JUMP_ORDER           0x91    /* x: word, new place in an order list */
#define OP_END_SFX              0x92    /* x */
#define OP_SET_MARKER           0x96    /* byte */
#define OP_SET_TEMPO            0x97    /* ticks per step */
#define OP_JUMP                 0x98    /* x: word */
#define OP_REQUEST_SONG         0x99    /* x: byte */
#define OP_ARPEGGIO             0xa0    /* A0h-AFh */
#define OP_VOLUME               0xb0    /* B0h-BFh */
#define OP_INSTRUMENT           0xc0    /* C0h-DFh */
#define OP_NOTE_LENGTH          0xe0    /* E0h-FFh: 1 to 32 steps */
#define NOTE_LENGTH_BIAS        (OP_NOTE_LENGTH - 1)
#define INSTRUMENT_INDEX_MASK   0x1f

/* VoiceState */
#define VOICE_ARPEGGIO          0x01    /* flags */
#define VOICE_FLAG_02           0x02    /* cleared at the release point, never set or tested */
#define VOICE_VIBRATO           0x08    /* set and cleared, never tested */
#define VOICE_VIBRATO_UP        0x40    /* the vibrato adds to the divisor just now */
#define SFX_SOUNDING            2       /* sounding, effect voices */
#define VOICE_REPROGRAM         0xff    /* output_voice_mask: matches no voice */
#define VOICE_NONE              0xfe    /* the same at the start: no voice is on the speaker */
#define MIN_AUDIBLE_VOLUME      6       /* a lower volume ends the note */
#define MUSIC_NOTE_OFFSET       22      /* semitones added to the notes of the music */
#define NOTE_INDEX_MASK         0x7f    /* the original doubles the number of the note in a byte */
#define ARPEGGIO_LAST           0x80    /* last entry of an arpeggio table */
#define INSTRUMENT_NOISE        0x33    /* InstrumentDef.type; anything else is a tone */
#define NOISE_LEVEL_DEFAULT     0x10

#define MUSIC_VOICES            4
#define ORDER_LISTS             4

typedef struct VoiceState {     /* a music or effect voice */
    NEAR_PTR(Offset) order_ptr;    /* +00 next entry of the order list */
    NEAR_PTR(uint8_t) data_ptr;    /* +02 next opcode */
    uint8_t flags;              /* +04 */
    uint8_t ticks_left;         /* +05 of the note */
    uint16_t period;            /* +06 PIT divisor */
    uint8_t volume;             /* +08 only decides when a note ends: the speaker has no level */
    uint8_t note;               /* +09 */
    uint8_t note_length;        /* +0a */
    uint8_t attack;             /* +0b high nibble step, low nibble count */
    uint8_t attack_count;       /* +0c */
    uint8_t attack_step;        /* +0d */
    uint8_t decay;              /* +0e as attack */
    uint8_t decay_count;        /* +0f */
    uint8_t decay_step;         /* +10 */
    uint8_t start_volume;       /* +11 */
    int8_t note_slide;          /* +12 semitones per tick */
    uint8_t release_point;      /* +13 the release starts when so many ticks are left */
    uint8_t release_step;       /* +14 */
    uint8_t releasing;          /* +15 */
    uint8_t attack_timer;       /* +16 */
    uint8_t attack_speed;       /* +17 */
    uint8_t decay_timer;        /* +18 */
    uint8_t decay_speed;        /* +19 */
    uint8_t release_timer;      /* +1a */
    uint8_t release_speed;      /* +1b */
    NEAR_PTR(uint8_t) arpeggio_ptr; /* +1c */
    uint8_t arpeggio_index;     /* +1e */
    int16_t pitch_slide_step;   /* +1f added to the divisor per tick */
    uint8_t pitch_slide_delay;  /* +21 */
    uint8_t pitch_slide_count;  /* +22 */
    int16_t detune;             /* +23 */
    int16_t detune_step;        /* +25 */
    uint8_t detune_count_reload; /* +27 */
    uint8_t detune_count;       /* +28 */
    uint8_t vibrato_delay;      /* +29 */
    uint8_t vibrato_depth;      /* +2a */
    uint8_t vibrato_depth_reload;  /* +2b */
    uint8_t vibrato_timer;      /* +2c */
    uint8_t vibrato_period;     /* +2d */
    uint8_t vibrato_growth_timer;  /* +2e */
    uint8_t vibrato_growth;     /* +2f */
    uint8_t transpose;          /* +30 */
    uint8_t enabled;            /* +31 */
    uint8_t sounding;           /* +32 */
    uint8_t voice_mask;         /* +33 */
} VoiceState;
#define voice DATA_PTR(VoiceState, _SI)                  /* the current voice */
#define SELECT_VOICE(state) (_SI = DATA_OFFSET(&(state)))
#define FIRST_MUSIC_VOICE SELECT_VOICE(music_voice_a)
#define NEXT_VOICE (_SI += sizeof(VoiceState))

typedef struct InstrumentDef {  /* selected by opcode C0h + n */
    uint8_t type;               /* +0 */
    uint8_t transpose;          /* +1 */
    uint8_t start_volume;       /* +2 */
    uint8_t attack;             /* +3 */
    uint8_t decay;              /* +4 */
    uint8_t attack_decay_speeds; /* +5 nibbles */
    uint8_t release_point;      /* +6 */
    uint8_t release_speed_step; /* +7 nibbles */
    uint8_t vibrato_delay;      /* +8 */
    uint8_t vibrato_depth;      /* +9 */
    uint8_t vibrato_half_period; /* +a */
    uint8_t vibrato_growth;     /* +b */
    uint8_t noise_params[4];    /* +c b, a, c, d */
} InstrumentDef;

typedef struct SongDef {
    uint8_t tempo;              /* +0 ticks per step */
    uint16_t order_lists[ORDER_LISTS];  /* +1 one for each voice, 0 = voice not used */
} SongDef;

typedef struct SfxDef { Offset voice_a_stream, voice_b_stream; } SfxDef;

/* data.c */
extern uint8_t music_request, current_song, sfx_request, sfx_stop_request, song_tempo, tempo_counter;   /* the game writes the requests */
extern char driver_id_text[];
extern uint8_t current_sfx, pending_song, song_marker;
extern uint8_t noise_level, noise_param_c, noise_param_d, noise_param_a, noise_param_b, noise_voice_mask, output_voice_mask, output_voice_index, sfx_voice_toggle;
extern NEAR_PTR(VoiceState) music_voice_ptrs[MUSIC_VOICES];
extern NEAR_PTR(uint8_t) arpeggio_ptrs[];
extern uint16_t note_periods[];
extern VoiceState music_voice_a, music_voice_b, music_voice_c, music_voice_d, sfx_voice_a, sfx_voice_b;
extern InstrumentDef instrument_table[];
/* songs.c, effects.c */
extern SongDef song_table[];
extern SfxDef sfx_table[];

/* speaker.c */
uint8_t player_init(void);
void speaker_off(void);
void set_speaker_period(void);
void stop_effect(void);
uint8_t silence_when_music_rests(void);
/* player.c */
void player_tick(void);
void stop_everything(void);
/* music.c */
void init_music_voice(void);
void music_voice_tick(void);
void start_pattern(void);
void run_music(void);
/* effects.c */
void sfx_voice_tick(void);

#define WORD_AT(p) (*(uint16_t *)(p))

#endif
