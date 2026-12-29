/* S00.BIN, the sound driver for AdLib (OPL2), Roland MT-32 and Sound Blaster samples: types, constants, variables and functions.
   Tiny model without a run-time library: code and data lie in one segment, near pointers are offsets from the start of the file.
   The driver runs on its own stack inside this segment (SS = DS), except the interrupt handler of the Sound Blaster.
   The callers reserve 2F8h paragraphs, which the original fills to the last byte, and the data keep their offsets. To make the code
   fit, some functions take a parameter in a register (_AL, _BX ... are the registers in Borland C), as all functions of the original. */
#ifndef S00_H
#define S00_H

#include <dos.h>
#include <stdint.h>
#include <address.h>

typedef uint8_t bool8;                  /* most functions: FAILED = the carry flag of the original */
#define TRUE    1
#define FALSE   0
#define OK      0
#define FAILED  1

#define ACTIVE  0xff                    /* flags of the driver that are on; effect_result: not handled */
#define PARAGRAPH_MASK 15
#define NIBBLE_MASK 15
#define WORD_BITS 16
#define SCALE_ONE               256     /* pitches: 1.0 */
#define CHANNEL_VOLUME_ONE      128     /* channel_volumes: 100 percent */
#define NOP_FILLER              0x90    /* the assembler of the original filled up to even offsets with NOP, in the data too */

#define FARBYTE(segment, offset) (*FARPTR(uint8_t, segment, offset))
#define FARWORD(segment, offset) (*FARPTR(uint16_t, segment, offset))
#define FAR_ADDRESS(array) ((uint8_t far *)(array))
#define LOW_BYTE(variable) (*(uint8_t *)&(variable))
#define LOW_WORD(variable) (*(uint16_t *)&(variable))
#define HIGH_WORD(variable) (((uint16_t *)&(variable))[1])

/* ---- the driver */
#define DRV_FUNCTION_COUNT      14      /* AH: init, play, tick, stop all, stop song, is playing, voice volume, voice pitch, silence voices, get voices of a song, shutdown, Roland pan, Roland reverb, pitch bend */
#define DEV_ADLIB               1       /* active_devices, AL of init */
#define DEV_SOUND_BLASTER       2
#define DEV_ROLAND              4
#define DEV_MUSIC               (DEV_ADLIB | DEV_ROLAND)
#define DEV_CHANGE_BANKS        0x80    /* init: keep the devices, only take new data */
#define SONG_LOOP               0x80    /* play: repeat; stop and query: the low bits are a first voice */
#define SONG_NUMBER_MASK        0x7f
#define SONG_SLOT_COUNT         9
#define MELODIC_VOICE_COUNT     9
#define RHYTHM_VOICE_COUNT      11      /* voices 0 to 5 and 5 percussion voices */
#define VOICE_BASS_DRUM         6
#define VOICE_SNARE             7
#define VOICE_TOM               8
#define VOICE_CYMBAL            9
#define VOICE_HIHAT             10
#define SAMPLE_VOICE            9       /* voice number of the samples in api_set_voice_pitch */
#define SAMPLE_VOICE_BIT        0x200   /* the same in a mask of voices */
#define ALL_VOICES              0xffff
#define DRIVER_STACK_BYTES      256

/* ---- songs */
#define PIT_CLOCKS_PER_TICK     23864   /* 50 driver calls per second; the game calls 54.6 times, so its music is 9 percent too fast */
#define USEC_PER_MSEC           1000
#define MAX_TRACKS              16
#define PIT_CLOCKS_PER_MS       1194
#define DEFAULT_TEMPO_US        500000L /* per quarter note = 120 per minute */
#define TRACK_TIME_NEVER        0x7fffffffL
#define SONG_PACKED             'C'     /* SongSlot.pack_type = first byte of the song */
#define SONG_PACKED_PREFIX      'c'     /* one more byte before MThd */
#define PACKED_WORDS_OFFSET     1       /* after the C: 256 words, then a byte for every two bytes of the song */
#define PACKED_DATA_OFFSET      0x201
#define MIDI_STATUS_BIT         0x80
#define MIDI_DATA_MASK          0x7f
#define MIDI_CHANNEL_MASK       15
#define EVENT_NOTE_OFF          0       /* bits 4 to 6 of the status */
#define EVENT_NOTE_ON           1
#define EVENT_POLY_AFTERTOUCH   2
#define EVENT_CONTROL_CHANGE    3
#define EVENT_PROGRAM_CHANGE    4
#define EVENT_CHANNEL_PRESSURE  5
#define EVENT_PITCH_BEND        6
#define MIDI_NOTE_OFF           0x80
#define MIDI_NOTE_ON            0x90
#define MIDI_CONTROL_CHANGE     0xb0
#define MIDI_PROGRAM_CHANGE     0xc0
#define MIDI_PITCH_BEND         0xe0
#define MIDI_SYSEX              0xf0
#define MIDI_SYSEX_END          0xf7
#define MIDI_META               0xff
#define META_END_OF_TRACK       0x2f    /* also kept in running_status when the track has ended */
#define META_SET_TEMPO          0x51
#define META_SEQUENCER_SPECIFIC 0x7f
#define ADLIB_MANUFACTURER_ID   0x3f    /* 00 00 3F */
#define ADLIB_META_TIMBRE       1       /* voice, 28 parameters */
#define ADLIB_META_RHYTHM_MODE  2
#define ADLIB_META_BEND_RANGE   3
#define TIMBRE_PARAM_COUNT      28
#define MTHD_LENGTH_OFFSET      4
#define MTHD_TRACKS_OFFSET      10
#define MTHD_DIVISION_OFFSET    12
#define CHUNK_HEADER_SIZE       8
#define CTRL_PAN                10
#define CTRL_ALL_NOTES_OFF      123
#define MIDI_VOLUME_MAX         127
#define PITCH_BEND_CENTRE       0x2000
#define PITCH_BEND_MAX          0x3fff

/* ---- AdLib */
#define OPL_PORT                0x388
#define OPL_ADDRESS_READS       6       /* reads of the port as delay after the register number */
#define OPL_DATA_READS          35      /* and after the value */
#define OPL_SLOT_COUNT          18
#define OPL_NO_SLOT             0xff
#define OPL_NOTE_COUNT          96
#define OPL_NOTE_BIAS           12      /* MIDI note 12 = driver note 0 */
#define OPL_VOLUME_ROUND        64      /* half of 128 */
#define SEMITONES_PER_OCTAVE    12
#define FNUMBER_STEPS           16      /* in a semitone */
#define OPL_NOTE_FINE_MAX       (OPL_NOTE_COUNT * FNUMBER_STEPS - 1)
#define OPL_BEND_RANGE_MAX      12
#define OPL_LEVEL_MAX           63
#define OPL_VOLUME_MAX          127
#define OPL_DEFAULT_TOM_NOTE    24
#define OPL_DEFAULT_SNARE_NOTE  31
#define OPL_TOM_TO_SNARE        7       /* semitones */
#define OPL_REG_WAVE_ENABLE     0x01
#define OPL_REG_TIMER1          0x02
#define OPL_REG_TIMER_CONTROL   0x04
#define OPL_REG_NOTE_SELECT     0x08
#define OPL_REG_AM_VIB_MULTI    0x20    /* + slot offset, also the next three */
#define OPL_REG_LEVEL           0x40
#define OPL_REG_ATTACK_DECAY    0x60
#define OPL_REG_SUSTAIN_RELEASE 0x80
#define OPL_REG_FNUM_LOW        0xa0    /* + voice */
#define OPL_REG_KEY_BLOCK       0xb0    /* + voice */
#define OPL_REG_RHYTHM          0xbd
#define OPL_REG_FEEDBACK        0xc0    /* + voice */
#define OPL_REG_WAVEFORM        0xe0    /* + slot offset */
#define OPL_REG_LAST            0xf5
#define OPL_AM_BIT              0x80
#define OPL_VIBRATO_BIT         0x40
#define OPL_SUSTAIN_BIT         0x20
#define OPL_KSR_BIT             0x10
#define OPL_KEY_ON              0x20
#define OPL_AM_DEPTH_BIT        0x80
#define OPL_VIB_DEPTH_BIT       0x40
#define OPL_RHYTHM_BIT          0x20
#define OPL_NOTE_SELECT_BIT     0x40
#define OPL_WAVE_SELECT_BIT     0x20
#define OPL_TIMERS_MASKED       0x60    /* values of the timer control register */
#define OPL_TIMERS_RESET        0x80
#define OPL_TIMER1_LAST         0xff    /* overflow after one step */
#define OPL_TIMER1_START        0x21
#define OPL_TIMERS_OFF          0x06
#define OPL_STATUS_MASK         0xe0
#define OPL_STATUS_TIMER1       0xc0
#define OPL_PROBE_READS         200
#define SLOT_BASS_MODULATOR     12
#define SLOT_HIHAT              13
#define SLOT_TOM                14
#define SLOT_BASS_CARRIER       15
#define SLOT_SNARE              16
#define SLOT_CYMBAL             17

/* ---- Roland MT-32 at an MPU-401 */
#define PORT_MPU_DATA           0x330
#define PORT_MPU_COMMAND        0x331   /* read: status */
#define MPU_WRITE_BUSY          0x40    /* status */
#define MPU_NO_DATA             0x80
#define MPU_ACK                 0xfe
#define MPU_READY_POLLS         10000
#define MPU_ACK_POLLS           20000
#define MPU_ENTER_UART          0x3f    /* commands */
#define MPU_CLEAR_PLAY_MAP      0xb9
#define MPU_WANT_TO_SEND_SYSTEM 0xdf
#define MPU_RESET               0xff
#define MIDI_CHANNELS           16
#define ROLAND_MANUFACTURER_ID  0x41    /* start of a message with data */
#define ROLAND_DEVICE_ID        0x10    /* unit 17, as the MT-32 comes from the factory */
#define ROLAND_MODEL_MT32       0x16
#define ROLAND_DATA_SET         0x12
#define ROLAND_CHANNEL_LIMIT    10      /* channels 1 to 9 are used */
#define ROLAND_PATCH_TEMP       3       /* first byte of the address */
#define ROLAND_PATCH_MEMORY     5
#define ROLAND_TIMBRE_MEMORY    8
#define ROLAND_SYSTEM_AREA      0x10
#define ROLAND_REVERB           1       /* addresses in the system area; 0 = master tune */
#define ROLAND_PARTIAL_RESERVE  4
#define ROLAND_CHANNELS         13
#define ROLAND_MASTER_VOLUME    22
#define ROLAND_PART_COUNT       8
#define ROLAND_PATCH_TEMP_SIZE  16
#define ROLAND_TIMBRE_COUNT     64
#define ROLAND_TIMBRE_SIZE      246
#define ROLAND_TIMBRE_DISTANCE  256
#define ROLAND_PATCH_COUNT      128
#define ROLAND_PATCH_SIZE       8
#define ROLAND_RHYTHM_KEY_COUNT 85
#define ROLAND_RHYTHM_KEY_SIZE  4
#define ROLAND_CHECKSUM_BASE    0x80
#define ROLAND_RESET_DELAY      0xffff
#define ROLAND_RHYTHM_OFFSET    0x90    /* 01 10 in bytes of 7 bits */

/* ---- Sound Blaster at port 220h, IRQ 7, DMA channel 1 */
#define SB_PORT_RESET           0x226
#define SB_PORT_READ            0x22a
#define SB_PORT_WRITE           0x22c   /* read: bit 7 = busy */
#define SB_PORT_READ_STATUS     0x22e   /* bit 7 = data there; reading confirms the interrupt */
#define SB_BUSY_BIT             0x80
#define SB_DATA_READY_BIT       0x80
#define SB_DSP_READY            0xaa
#define SB_RESET_POLLS          150
#define SB_DSP_POLLS            0xffff
#define SB_IRQ_VECTOR           0x0f
#define DSP_DMA_OUTPUT_8BIT     0x14
#define DSP_SET_TIME_CONSTANT   0x40
#define DSP_HALT_DMA            0xd0
#define DSP_SPEAKER_ON          0xd1
#define DSP_CONTINUE_DMA        0xd4
#define DOS_SET_VECTOR          0x25
#define DOS_GET_VECTOR          0x35
#define INT_DOS                 0x21
#define PORT_DMA_CH1_ADDRESS    0x02
#define PORT_DMA_CH1_COUNT      0x03
#define PORT_DMA_MASK           0x0a
#define PORT_DMA_MODE           0x0b
#define PORT_DMA_CH1_PAGE       0x83
#define PORT_DMA_C0             0xc0    /* see dma_program_channel1 */
#define DMA_MASK_CH1            5
#define DMA_UNMASK_CH1          1
#define DMA_MODE_CH1_SINGLE_READ 0x49
#define PORT_PIC_COMMAND        0x20
#define PORT_PIC_MASK           0x21
#define PIC_EOI                 0x20
#define PIC_IRQ7_BIT            0x80
#define USEC_PER_SEC            1000000L
#define SAMPLE_NUMBER_MASK      0x7f
#define SAMPLE_ENTRY_SIZE       6
#define PAGE_SHIFT              12      /* segment to 64 KB page */
#define SEGMENT_64K             0x1000
#define SCRIPT_NOTE_LENGTH      0       /* commands of the effect scripts: byte */
#define SCRIPT_REST             1
#define SCRIPT_TEMPO            2       /* byte */
#define SCRIPT_LOOP             3
#define SCRIPT_CALL             4       /* byte */
#define SCRIPT_RETURN           5
#define SCRIPT_SLIDE            6       /* word rate, byte count, byte step */
#define SCRIPT_SELECT_SAMPLE    7       /* byte */
#define SCRIPT_STOP_SAMPLE      8
#define SCRIPT_FIRST_NOTE       0x20
#define SCRIPT_STACK_WORDS      16
#define RANDOM_SEED_LO          0xcdef  /* start of the 32 bits of random_next */
#define RANDOM_SEED_HI          0x89ab
#define EFFECT_RANDOM_MASK      0x3fff
#define EFFECT_RANDOM_BASE      100

/* Interrupt vectors, by DOS calls. DS = the segment of the driver */
typedef void interrupt (*FarVector)();
#define NO_VECTOR 0L
#define IS_NO_VECTOR(vector) ((vector) == 0L)
#define GET_VECTOR(number, vector) (_AX = DOS_GET_VECTOR << 8 | (number), geninterrupt(INT_DOS), LOW_WORD(vector) = _BX, HIGH_WORD(vector) = _ES)
#define SET_VECTOR(number, handler) (_DX = (uint16_t)(handler), _AX = DOS_SET_VECTOR << 8 | (number), geninterrupt(INT_DOS))
#define RESTORE_VECTOR(number, vector) (_DX = LOW_WORD(vector), _DS = HIGH_WORD(vector), _AX = DOS_SET_VECTOR << 8 | (number), geninterrupt(INT_DOS), _DS = _CS)

typedef struct SongSlot {               /* a song that plays */
    uint16_t tick_clocks;               /* +00 PIT clocks per MIDI tick */
    uint16_t track_count;               /* +02 */
    uint16_t division;                  /* +04 ticks per quarter note */
    NEAR_PTR(Offset) track_pos_ptr;             /* +06 -> track_pos of the current track */
    Offset song_offset;               /* +08 */
    Segment song_segment;               /* +0a */
    NEAR_PTR(uint8_t) status_ptr;                /* +0c -> running_status of the current track */
    int32_t song_time;                  /* +0e */
    uint16_t current_track;             /* +12 stays 0 */
    Offset track_pos[MAX_TRACKS];             /* +14 */
    int32_t track_event_time[MAX_TRACKS];       /* +34 */
    uint16_t delay_fraction;            /* +74 */
    uint16_t ticks_to_event;            /* +76 driver ticks */
    uint8_t running_status[MAX_TRACKS];         /* +78 */
    uint8_t active;                     /* +88 */
    uint8_t finished;                   /* +89 */
    uint8_t first_voice;                /* +8a added to the MIDI channel */
    uint8_t pack_type;                  /* +8b */
    uint8_t song_number;                /* +8c */
    uint8_t loop;                       /* +8d */
    uint16_t voice_mask;                /* +8e voices that the song has changed */
} SongSlot;

typedef struct OplSlotParams {          /* parameters of an operator slot, as in the AdLib SDK */
    uint8_t ksl, multiple, feedback, attack, sustain_level, sustain_type, decay, release, level, am, vibrato, ksr, fm, waveform;
} OplSlotParams;

enum {                                  /* their numbers for opl_set_slot_param; the last four are no fields of a slot */
    PARAM_KSL, PARAM_MULTIPLE, PARAM_FEEDBACK, PARAM_ATTACK, PARAM_SUSTAIN_LEVEL, PARAM_SUSTAIN_TYPE, PARAM_DECAY, PARAM_RELEASE, PARAM_LEVEL,
    PARAM_AM, PARAM_VIBRATO, PARAM_KSR, PARAM_FM, PARAM_WAVEFORM, PARAM_AM_DEPTH, PARAM_VIBRATO_DEPTH, PARAM_NOTE_SELECT, PARAM_RHYTHM_MODE
};

typedef struct OplSlotWords {           /* the same as words, without the waveform */
    uint16_t ksl, multiple, feedback, attack, sustain_level, sustain_type, decay, release, level, am, vibrato, ksr, fm;
} OplSlotWords;

typedef struct TimbreParams {
    OplSlotWords modulator, carrier;
    uint16_t modulator_wave, carrier_wave;
} TimbreParams;

typedef struct VoiceSlots { uint8_t modulator, carrier; } VoiceSlots;   /* carrier OPL_NO_SLOT = none */

/* apidata.c */
extern bool8 (*sound_function_table[])(void);
extern uint8_t active_devices, effect_result;
/* songdata.c */
extern uint16_t current_slot_index;
extern NEAR_PTR(SongSlot) song_slot_ptrs[];
extern SongSlot song_slots[];
extern uint16_t midi_event_data_sizes[], voice_velocity[], voice_bit_masks[];
extern TimbreParams timbre_event_words;
extern Offset music_bank_offset, caller_sp;
extern uint16_t driver_result, saved_flags;
extern Segment caller_ss;
extern Segment music_bank_segment;
extern FAR_PTR(uint8_t) sysex_data;
extern uint8_t roland_reverb_bytes[], driver_stack[], driver_busy, tick_pending;
/* opldata.c, timbres.c, oplstate.c */
extern uint8_t rhythm_key_bits[], opl_slot_offsets[], opl_slot_is_carrier[], slot_voice_melodic[], slot_voice_rhythm[];
extern uint16_t opl_port, opl_bend_range, voice_pitch_bend[], opl_voice_count;
extern OplSlotWords slot_param_words;
extern uint8_t wave_select_enable, rhythm_keys_down, voice_note[], voice_key_on[], voice_b0_shadow[], voice_volume[];
extern OplSlotParams default_modulator_params, default_carrier_params, default_bass_modulator_params, default_bass_carrier_params,
    default_snare_params, default_tom_params, default_cymbal_params, default_hihat_params, slot_params[];
extern uint8_t opl_am_depth, opl_vibrato_depth, opl_note_select, rhythm_mode, channel_volumes[];
extern VoiceSlots voice_slots_melodic[], voice_slots_rhythm[];
/* scales.c, notes.c */
extern uint16_t voice_pitch_scale[];
extern int16_t f_number_table[];
extern uint8_t note_octave_table[], note_semitone_table[];
/* sbdata.c, rates.c, bankdata.c */
extern FarVector old_irq7_vector;
extern uint8_t sb_sample_active;
extern Segment sample_segment, sample_bank_segment;
extern Offset sample_offset;
extern uint16_t sample_rate, dma_block_length, speaker_divisor, speaker_clock_scale;
extern uint32_t sample_remaining;
extern int8_t effect_pitch_offset, effect_slide_step;
extern uint16_t random_state_lo, random_state_hi, effect_note_rate, effect_slide_rate, effect_glide_value, effect_glide_step;
extern Offset effect_script_offset;
extern uint8_t effect_unit_ticks, effect_unit_counter, effect_note_length, effect_length_counter, effect_random_base, effect_slide_count,
    effect_mode, effect_active, effect_sample, effect_number;
extern Offset effect_call_stack[], sample_bank_offset;
extern uint16_t note_sample_rates[];
extern NEAR_PTR(Offset) effect_call_stack_ptr;
extern uint8_t roland_sysex_header[];

/* entry.asm */
void sb_irq_entry(void);
uint16_t scale_8_8(uint16_t value, uint16_t scale);     /* value * scale / 256 */
uint16_t divide_long(uint32_t value, uint16_t divisor); /* the remainder is in DX */
uint32_t multiply(uint16_t a, uint16_t b);
/* api.c: the functions of the driver. Parameters in AL, BX, CX, DX, ES; FAILED = the carry flag is set */
bool8 api_init(void);
bool8 api_play(void);
bool8 api_unavailable(void);
bool8 api_stop_all(void);
bool8 api_stop_song(void);
bool8 api_is_playing(void);
bool8 api_set_voice_volume(void);
bool8 api_set_voice_pitch(void);
bool8 api_silence_voices(void);
bool8 api_get_song_voices(void);
bool8 api_shutdown(void);
bool8 api_set_roland_pan(void);
bool8 api_set_roland_reverb(void);
bool8 api_set_pitch_bend(void);
bool8 driver_tick(void);
/* songs.c */
void silence_voices(uint16_t voice_mask);
void stop_all_songs(void);
bool8 stop_matching_songs(uint8_t song_or_voice);
bool8 find_playing_song(uint8_t song_or_voice);
bool8 get_song_voice_mask(uint8_t song_number, uint8_t first_voice);
bool8 voice_exists(uint8_t voice);
void set_music_bank(Offset offset, Segment segment);
/* midi.c */
void music_tick(void);
uint8_t read_song_byte(void);
bool8 start_song(uint8_t song_number, uint8_t first_voice);
/* adlib.c */
bool8 adlib_init(uint8_t bank_only);
void adlib_channel_event(uint8_t status);
/* opl.c */
void credit_voice(uint16_t voice);
void opl_note_off(uint16_t voice);
void opl_note_on(uint16_t voice, int16_t note);
void opl_set_voice_pitch(uint16_t voice, uint16_t bend);
void opl_set_voice_volume(uint16_t voice, uint16_t volume);
void opl_set_voice_timbre(uint16_t voice, TimbreParams *timbre);
void opl_set_rhythm_mode(uint8_t rhythm_on);
void opl_write_rhythm_reg(void);
void opl_write_note_select(void);
/* oplslot.c */
void opl_write_slot_level(uint16_t slot);
void opl_write_slot_all(uint16_t slot);
void opl_set_slot_param(uint16_t slot, uint16_t param, uint8_t value);  /* unused */
void opl_set_slot_params(uint16_t slot, OplSlotWords *params, uint8_t waveform);
void opl_load_default_timbres(void);
/* oplinit.c */
bool8 opl_detect_and_reset(void);
void opl_set_bend_range(uint16_t semitones);
/* oplport.c */
void opl_write(uint8_t reg, uint8_t value);
void opl_update_frequency(uint16_t voice);
/* roland.c */
bool8 roland_init(void);
void roland_channel_event(uint8_t status);
void roland_send_pitch_bend(uint8_t voice, uint16_t bend);
void roland_all_notes_off(uint8_t channel);
bool8 roland_set_pan(uint8_t voice, uint8_t pan);
void roland_set_reverb(uint8_t mode_and_time, uint8_t level);
/* mpu.c */
bool8 mpu_reset(void);
bool8 mpu_send_command(uint8_t command);
void mpu_send_byte(uint8_t value);
/* effects.c */
bool8 sb_start_effect(uint8_t effect);
void sb_sequencer_tick(void);
/* sb.c */
bool8 sb_init(uint8_t bank_only, Offset offset, Segment segment);
void sb_shutdown(void);
void sb_stop_sample(void);
bool8 sb_play_sample(uint8_t sample_number, uint16_t rate);
void sb_set_sample_rate(uint16_t rate);
bool8 sb_write_dsp(uint8_t value);
void sb_irq(void);

#endif
