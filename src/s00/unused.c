/* Functions that nothing calls, in the original either: the effect player for the PC speaker, and more commands for the MPU-401, the
   Sound Blaster and the effect scripts. (One more is opl_set_slot_param in oplslot.c.) */
#include "midi.h"

#define SB_NO_DATA              (-1)
#define PORT_PIT_CHANNEL2       0x42
#define PORT_PIT_COMMAND        0x43
#define PIT_CHANNEL2_SQUARE     0xb6
#define PORT_SPEAKER            0x61
#define SPEAKER_BITS            3
#define RANDOM_FEEDBACK_LO      0x2b45  /* feedback of the shift register in random_next */
#define RANDOM_FEEDBACK_HI      0x1d87

/* 2591 Random bits: a shift register of 32 bits. Result DX:AX */
void random_next(void)
{
    asm {
        mov     ax, random_state_lo
        mov     dx, random_state_hi
        shl     ax, 1
        rcl     dx, 1
        jc      done
        xor     ax, RANDOM_FEEDBACK_LO
        xor     dx, RANDOM_FEEDBACK_HI
    }
done:
    random_state_lo = _AX;
    random_state_hi = _DX;
}

/* 25ad, 25b4 */
void speaker_on(void)
{
    outportb(PORT_SPEAKER, inportb(PORT_SPEAKER) | SPEAKER_BITS);
}

void speaker_off(void)
{
    outportb(PORT_SPEAKER, inportb(PORT_SPEAKER) & ~SPEAKER_BITS);
}

/* 25bb The value is a divisor of the timer clock (not a frequency) and gets divided by the scale, 256 = 1.0 */
void speaker_set_divisor(uint16_t divisor)
{
    speaker_divisor = speaker_clock_scale ? divide_long(multiply(divisor, SCALE_ONE), speaker_clock_scale) : divisor << 8;
    outportb(PORT_PIT_COMMAND, PIT_CHANNEL2_SQUARE);
    outportb(PORT_PIT_CHANNEL2, speaker_divisor);
    outportb(PORT_PIT_CHANNEL2, speaker_divisor >> 8);
}

/* 264b */
bool8 sb_is_sample_playing(void)
{
    return sb_sample_active ? OK : FAILED;
}

/* 2811 A byte from the card, or SB_NO_DATA (the carry flag in the original) */
int16_t sb_read_dsp(void)
{
    uint16_t flags = _FLAGS;
    int16_t value = SB_NO_DATA;
    register uint16_t polls;

    disable();
    for (polls = SB_DSP_POLLS; polls != 0; polls--) {
        if (inportb(SB_PORT_READ_STATUS) & SB_DATA_READY_BIT) {
            value = inportb(SB_PORT_READ);
            break;
        }
    }
    _FLAGS = flags;
    return value;
}

/* 2e38, 2e43 */
void mpu_leave_uart(void)
{
    mpu_send_command(MPU_RESET);
    mpu_send_command(MPU_RESET);
}

void mpu_clear_and_reset(void)
{
    mpu_send_command(MPU_CLEAR_PLAY_MAP);
    mpu_send_command(MPU_RESET);
    mpu_send_command(MPU_CLEAR_PLAY_MAP);
}

/* 2ede For a caller in another segment; the byte is in AL */
void far mpu_send_byte_far(void)
{
    mpu_send_byte(_AL);
}

/* 2b35, 2bac Two parts of roland_channel_event that lie behind a jump. Aftertouch and channel pressure would only have changed the volume
   that is noted for the channel, without a message to the Roland. FALSE = another type of event: go on with the next test */
bool8 roland_aftertouch_dead(uint16_t type, uint16_t channel)
{
    if (type != EVENT_POLY_AFTERTOUCH) return FALSE;
    voice_velocity[channel] = READ_SONG_BYTE(*song->track_pos_ptr + 1);
    *song->track_pos_ptr += midi_event_data_sizes[type];
    return TRUE;
}

bool8 roland_channel_pressure_dead(uint16_t type, uint16_t channel)
{
    if (type != EVENT_CHANNEL_PRESSURE) return FALSE;
    voice_velocity[channel] = READ_SONG_BYTE(*song->track_pos_ptr);
    *song->track_pos_ptr += midi_event_data_sizes[type];
    return TRUE;
}

/* Commands for the effect scripts that the table of the commands does not contain (any more) */
#define NEXT_SCRIPT_BYTE FARBYTE(sample_bank_segment, effect_script_offset++)

/* 2414 A command that only takes the time of a note */
void effect_store_mode_wait(uint8_t mode)
{
    effect_mode = mode;
    effect_unit_counter = effect_unit_ticks;
    effect_length_counter = effect_note_length;
}

/* 240d, 2429 A random rate above a base. Unfinished in the original: the rate is computed and thrown away */
void effect_cmd_random_base(void)
{
    effect_random_base = NEXT_SCRIPT_BYTE;
}

uint16_t effect_cmd_random_note(void)
{
    random_next();
    return (effect_random_base << 8) + (random_state_hi & EFFECT_RANDOM_MASK);
}

/* 251c From one note to another in the time of a note */
void effect_cmd_note_glide(uint8_t mode)
{
    register int16_t distance;

    effect_glide_value = *(uint16_t *)((uint8_t *)note_sample_rates + (uint8_t)(NEXT_SCRIPT_BYTE - SCRIPT_FIRST_NOTE));
    distance = *(uint16_t *)((uint8_t *)note_sample_rates + (uint8_t)(NEXT_SCRIPT_BYTE - SCRIPT_FIRST_NOTE)) - effect_glide_value;
    effect_glide_step = distance / (effect_note_length * (uint8_t)(effect_unit_ticks + 1));
    effect_store_mode_wait(mode);
    effect_glide_value += effect_glide_step;
}
