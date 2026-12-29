/* Roland MT-32: the events of a song and the setup from the music bank. Voice n plays on MIDI channel n + 1 (in the messages: n + 1, too). */
#include "midi.h"

static void send_message(uint8_t status, uint8_t data1, uint8_t data2)
{
    mpu_send_byte(status);
    mpu_send_byte(data1);
    mpu_send_byte(data2);
}

void roland_all_notes_off(uint8_t channel)
{
    send_message(MIDI_CONTROL_CHANGE | channel, CTRL_ALL_NOTES_OFF, 0);
}

/* 2bff */
void roland_send_pitch_bend(uint8_t voice, uint16_t bend)
{
    send_message(MIDI_PITCH_BEND | (voice + 1) & MIDI_CHANNEL_MASK, bend & MIDI_DATA_MASK, bend >> 7 & MIDI_DATA_MASK);
}

/* 2d07 */
bool8 roland_set_pan(uint8_t voice, uint8_t pan)
{
    if (voice >= MELODIC_VOICE_COUNT) return FAILED;
    if (pan > MIDI_DATA_MASK) pan = MIDI_DATA_MASK;
    send_message(MIDI_CONTROL_CHANGE | voice + 1, CTRL_PAN, pan);
    return OK;
}

/* 2ae4, 2c19, 2cb2. Aftertouch and channel pressure are skipped: their code cannot be reached in the original (see unused.c) */
void roland_channel_event(uint8_t status)
{
    register uint16_t channel = (uint8_t)((status & MIDI_CHANNEL_MASK) + song->first_voice);
    uint8_t type = status >> 4 & 7;
    uint8_t data1, data2;
    uint16_t level;

    data1 = READ_SONG_BYTE(*song->track_pos_ptr);
    data2 = READ_SONG_BYTE(*song->track_pos_ptr + 1);
    *song->track_pos_ptr += midi_event_data_sizes[type];
    if (channel > ROLAND_CHANNEL_LIMIT || type == EVENT_POLY_AFTERTOUCH || type == EVENT_CHANNEL_PRESSURE || type > EVENT_PITCH_BEND) return;
    credit_voice(channel - 1);
    status = status & ~MIDI_CHANNEL_MASK | channel;
    if (type == EVENT_PROGRAM_CHANGE) {
        mpu_send_byte(status);
        mpu_send_byte(data1);
        return;
    }
    if (type <= EVENT_NOTE_ON) {                                /* a note on stops the note first */
        send_message(MIDI_NOTE_OFF | channel, data1, 0);
        if (type == EVENT_NOTE_OFF) return;
        voice_velocity[channel] = data2;
        if (data2 == 0) return;
        if ((uint16_t)(channel - 1) < MELODIC_VOICE_COUNT) {
            level = (int16_t)(channel_volumes[channel - 1] * data2) >> 7;
            data2 = level > MIDI_VOLUME_MAX ? MIDI_VOLUME_MAX : level;
        }
    }
    send_message(status, data1, data2);
}

/* 2e59 A message with data for the memory of the Roland, from sysex_data. The address has three parts of 7 bits.
   Original bug: when the sum is 0 the checksum becomes 80h instead of 0 */
static void send_sysex(uint8_t area, uint16_t address, uint16_t length)
{
    register uint8_t sum, i;
    uint8_t value;

    mpu_send_command(MPU_WANT_TO_SEND_SYSTEM);
    for (i = 0; i < 5; i++) mpu_send_byte(roland_sysex_header[i]);
    mpu_send_byte(area);
    value = address >> 7;
    sum = area + value;
    mpu_send_byte(value);
    value = address & MIDI_DATA_MASK;
    sum += value;
    mpu_send_byte(value);
    for (; length != 0; length--) {
        value = *sysex_data++;
        sum += value;
        mpu_send_byte(value);
    }
    mpu_send_byte(ROLAND_CHECKSUM_BASE - (sum & MIDI_DATA_MASK));
    mpu_send_byte(MIDI_SYSEX_END);
}

/* 2d55-2dec Several parts of the same size */
static void send_parts(uint8_t area, uint16_t address, uint16_t distance, uint16_t length, uint8_t count)
{
    for (; count != 0; count--) {
        send_sysex(area, address, length);
        address += distance;
    }
}

/* 2d29 */
void roland_set_reverb(uint8_t mode_and_time, uint8_t level)
{
    if (level > 7) level = 7;
    roland_reverb_bytes[0] = mode_and_time >> 4 & 3;
    roland_reverb_bytes[1] = mode_and_time & 7;
    roland_reverb_bytes[2] = level;
    sysex_data = FAR_ADDRESS(roland_reverb_bytes);
    send_sysex(ROLAND_SYSTEM_AREA, ROLAND_REVERB, 3);
}

/* 2a03 Behind the list of songs the bank may have the address of the setup: system area, 8 parts, 64 timbres, 128 patches, 85 rhythm keys.
   Original bugs: the list is read without the offset of the bank, which is always 0 in the game; the first reset may fail unnoticed */
bool8 roland_init(void)
{
    register uint16_t i;

    mpu_reset();
    if (mpu_reset() || mpu_send_command(MPU_ENTER_UART)) return FAILED;
    for (i = ROLAND_RESET_DELAY; i != 0; i--) ;
    for (i = 0; i < MIDI_CHANNELS; i++) roland_all_notes_off(i);
    i = FARWORD(music_bank_segment, music_bank_offset) * 4 + 2;
    if ((int16_t)(i - FARWORD(music_bank_segment, music_bank_offset + 2) + 2) >= 0) return OK;
    sysex_data = FARPTR(uint8_t, PARAGRAPH(music_bank_segment) + FARWORD(music_bank_segment, i + 4) + (FARWORD(music_bank_segment, i + 2) >> 4), music_bank_offset + (FARWORD(music_bank_segment, i + 2) & PARAGRAPH_MASK));
    send_sysex(ROLAND_SYSTEM_AREA, 0, 1);                       /* master tune */
    send_sysex(ROLAND_SYSTEM_AREA, ROLAND_REVERB, 3);
    send_sysex(ROLAND_SYSTEM_AREA, ROLAND_PARTIAL_RESERVE, 9);
    send_sysex(ROLAND_SYSTEM_AREA, ROLAND_CHANNELS, 9);
    send_sysex(ROLAND_SYSTEM_AREA, ROLAND_MASTER_VOLUME, 1);
    send_parts(ROLAND_PATCH_TEMP, 0, ROLAND_PATCH_TEMP_SIZE, ROLAND_PATCH_TEMP_SIZE, ROLAND_PART_COUNT);
    send_parts(ROLAND_TIMBRE_MEMORY, 0, ROLAND_TIMBRE_DISTANCE, ROLAND_TIMBRE_SIZE, ROLAND_TIMBRE_COUNT);
    send_parts(ROLAND_PATCH_MEMORY, 0, ROLAND_PATCH_SIZE, ROLAND_PATCH_SIZE, ROLAND_PATCH_COUNT);
    send_parts(ROLAND_PATCH_TEMP, ROLAND_RHYTHM_OFFSET, ROLAND_RHYTHM_KEY_SIZE, ROLAND_RHYTHM_KEY_SIZE, ROLAND_RHYTHM_KEY_COUNT);
    return OK;
}
