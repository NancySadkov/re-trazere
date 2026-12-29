/* The sequencer for the songs, which are standard MIDI files. */
#include "midi.h"

/* 130f Byte at position BX. A packed song consists of a table of 256 words and the number of a word for every two bytes */
uint8_t read_song_byte(void)
{
    register Offset position = _BX;

    if (song->pack_type) {
        _BX = song->song_offset + (position >> 1) + PACKED_DATA_OFFSET;
        LOAD_ES(song->song_segment);
        _AL = *ES_PTR_AT(uint8_t, _BX);
        _BX = (_AL << 1) + (position & 1) + PACKED_WORDS_OFFSET;
    }
    _BX += song->song_offset;
    LOAD_ES(song->song_segment);
    _AL = *ES_PTR_AT(uint8_t, _BX);
    _BX = position;
    return _AL;
}

/* 12cf The word at position BX, high byte first; BX is then the position of the second byte */
static uint16_t read_song_word(void)
{
    _CH = read_song_byte();
    _BX++;
    _AL = read_song_byte();
    _AH = _CH;
    return _AX;
}

/* 127b Reads a number of variable length at the current position. Result in DX:AX (hence the warning of the compiler) */
static uint32_t read_varlen(void)
{
    uint8_t part;
    uint16_t low = 0, high = 0;

    do {
        part = READ_SONG_BYTE(*song->track_pos_ptr);
        ++*song->track_pos_ptr;
        high = high << 7 | low >> 9;
        low = low << 7 | part & MIDI_DATA_MASK;
    } while (part & MIDI_STATUS_BIT);
    _DX = high;
    _AX = low;
    RETURN_DX_AX
}

/* 10a1 PIT clocks per MIDI tick */
static void set_tempo(uint32_t usec_per_quarter)
{
    uint16_t msec, rest;

    if (song->division == 0) {
        song->tick_clocks = 1;
        return;
    }
    msec = divide_long(usec_per_quarter, USEC_PER_MSEC);
    rest = _DX;
    song->tick_clocks = divide_long(multiply(msec, PIT_CLOCKS_PER_MS) + divide_long(multiply(rest, PIT_CLOCKS_PER_MS), USEC_PER_MSEC), song->division);
}

/* 0e4f Events of the AdLib SDK. The data begin behind the code */
static void adlib_custom_event(uint16_t code, Offset position)
{
    register uint16_t *param;
    uint8_t value = READ_SONG_BYTE(position);

    if (code == ADLIB_META_TIMBRE) {
        for (param = (uint16_t *)&timbre_event_words; param < (uint16_t *)&timbre_event_words + TIMBRE_PARAM_COUNT; param++) *param = READ_SONG_BYTE(++position);
        opl_set_voice_timbre((uint8_t)(value + song->first_voice), &timbre_event_words);
    }
    else if (code == ADLIB_META_RHYTHM_MODE) opl_set_rhythm_mode(value);
    else if (code == ADLIB_META_BEND_RANGE) opl_set_bend_range(value);
}

/* 0db2 */
static void handle_meta_event(void)
{
    uint8_t type;
    uint16_t length;
    register Offset position = *song->track_pos_ptr;

    type = READ_SONG_BYTE(position);
    if (type == META_END_OF_TRACK) {
        *song->status_ptr = META_END_OF_TRACK;
        --*song->track_pos_ptr;
        return;
    }
    ++*song->track_pos_ptr;
    length = read_varlen();
    position = *song->track_pos_ptr;
    if (type == META_SET_TEMPO) set_tempo((uint32_t)READ_SONG_BYTE(position) << WORD_BITS | READ_SONG_WORD(position + 1));
    else if (type == META_SEQUENCER_SPECIFIC && READ_SONG_WORD(position) == 0 && READ_SONG_BYTE(position + 2) == ADLIB_MANUFACTURER_ID)
        adlib_custom_event(READ_SONG_WORD(position + 3), position + 5);           /* original bug: also sent to the AdLib ports when a Roland plays */
    *song->track_pos_ptr += length;
}

/* 0fbf After an event: the time of the next one in its track, then the track to go on with. Returns the MIDI ticks up to its event.
   Original bugs: the first test looks at the low byte of the pointer instead of the status; current_track is never changed, so that all
   times are added to track 0; and the loop looks for the latest event, not for the next one. The songs of the game have one track */
static uint16_t song_schedule_next_track(void)
{
    register uint16_t i;
    uint16_t next = 0;
    int32_t time;
    int32_t *next_time;

    if (LOW_BYTE(song->status_ptr) != META_END_OF_TRACK) {
        time = read_varlen();
        driver_result = HIGH_WORD(time);
        song->track_event_time[song->current_track] += time;
    }
    else song->track_event_time[song->current_track] = TRACK_TIME_NEVER;
    i = 0;
    do {
        time = song->track_event_time[i];
        next_time = &song->track_event_time[next];
        if ((int16_t)HIGH_WORD(time) > (int16_t)HIGH_WORD(*next_time) || HIGH_WORD(time) == HIGH_WORD(*next_time) && (int16_t)LOW_WORD(time) >= (int16_t)LOW_WORD(*next_time))
            if (song->running_status[i] != META_END_OF_TRACK) next = i;
        i++;
    } while ((int16_t)i < (int16_t)song->track_count);
    if (song->running_status[next] == META_END_OF_TRACK) {
        song->finished = TRUE;
        song->active = FALSE;
        return 0;
    }
    time = song->track_event_time[next];
    song->track_pos_ptr = &song->track_pos[next];
    song->status_ptr = &song->running_status[next];
    time -= song->song_time;
    song->song_time += time;
    driver_result = HIGH_WORD(time);
    return time;
}

/* 0d3d Executes events up to one that comes later; returns the MIDI ticks until then */
static uint16_t song_step_events(void)
{
    uint8_t status;
    uint16_t delay;

    if (!song->active) return 1;
    do {
        status = READ_SONG_BYTE(*song->track_pos_ptr);
        if (status & MIDI_STATUS_BIT) {
            *song->status_ptr = status;
            ++*song->track_pos_ptr;
        }
        status = *song->status_ptr;
        if (status == MIDI_SYSEX_END || status == MIDI_SYSEX) {
            delay = read_varlen();
            *song->track_pos_ptr += delay;
        }
        else if (status == MIDI_META) handle_meta_event();
        else if (active_devices & DEV_ROLAND) roland_channel_event(status);
        else adlib_channel_event(status);
        delay = song_schedule_next_track();
        if (delay) return delay;
    } while (!song->finished);
    return 1;
}

/* 0cb0, 0ce2, 0cfc */
void music_tick(void)
{
    register uint16_t i;
    uint16_t whole, fraction;

    for (i = 0; i < SONG_SLOT_COUNT; i++) {
        current_slot_index = i;
        SELECT_SONG(i);
        if (!song->active) continue;
        song->ticks_to_event--;
        while (song->ticks_to_event == 0) {
            whole = song_step_events();
            if (song->finished && song->loop) {
                start_song(song->song_number | SONG_LOOP, song->first_voice);
                break;
            }
            whole = divide_long(multiply(whole, song->tick_clocks), PIT_CLOCKS_PER_TICK);
            fraction = divide_long((uint32_t)_DX << WORD_BITS, PIT_CLOCKS_PER_TICK);
            song->delay_fraction += fraction;
            if (song->delay_fraction < fraction) whole++;
            song->ticks_to_event += whole;
        }
    }
}

/* 11a5, 1251 Header and tracks of the MIDI file. Track lengths above 64 KB are not possible.
   Original bug: running_status starts with the byte at the address of the position instead of the position (the first event sets it anyway) */
static void parse_midi_file(Offset header)
{
    register uint16_t i;

    for (i = 0; i < RHYTHM_VOICE_COUNT; i++) voice_velocity[i] = 0;
    song->track_count = READ_SONG_WORD(header + MTHD_TRACKS_OFFSET);
    song->division = READ_SONG_WORD(header + MTHD_DIVISION_OFFSET);
    header += READ_SONG_WORD(header + MTHD_LENGTH_OFFSET + 2) + CHUNK_HEADER_SIZE;
    i = 0;
    do {
        song->track_pos[i] = header + CHUNK_HEADER_SIZE;
        header += READ_SONG_WORD(header + MTHD_LENGTH_OFFSET + 2) + CHUNK_HEADER_SIZE;
        i++;
    } while ((int16_t)i < (int16_t)song->track_count);
    i = 0;
    do {
        song->track_pos_ptr = &song->track_pos[i];
        song->track_event_time[i] = read_varlen();
        song->running_status[i] = READ_SONG_BYTE(DATA_OFFSET(song->track_pos_ptr));
        i++;
    } while ((int16_t)i < (int16_t)song->track_count);
}

/* 1348, 13ec, 10dc Starts a song in the first free slot */
bool8 start_song(uint8_t song_number, uint8_t first_voice)
{
    register uint16_t i;
    Offset offset;
    Segment segment;
    uint8_t loop = song_number & SONG_LOOP;

    song_number &= SONG_NUMBER_MASK;
    offset = music_bank_offset;
    segment = music_bank_segment;
    if (song_number >= FARBYTE(segment, offset)) return FAILED;
    i = offset + song_number * 4 + 2;
    offset += FARWORD(segment, i);
    if (offset < music_bank_offset) PARAGRAPH_ADD(segment, 1);                 /* original bug: 64 KB more would be 1000h paragraphs */
    PARAGRAPH_ADD(segment, FARWORD(music_bank_segment, i + 2) + (offset >> 4));
    offset &= PARAGRAPH_MASK;
    for (i = 0; ; i++) {
        if (i == SONG_SLOT_COUNT) return FAILED;
        SELECT_SONG(i);
        if (!song->active) break;
    }
    current_slot_index = i;
    for (i = 0; i < sizeof(SongSlot); i++) ((uint8_t *)song)[i] = 0;
    song->song_number = song_number;
    song->loop = loop;
    song->first_voice = first_voice;
    song->song_offset = offset;
    song->song_segment = segment;
    loop = FARBYTE(segment, offset);
    if (loop == SONG_PACKED || loop == SONG_PACKED_PREFIX) song->pack_type = loop;
    parse_midi_file(loop == SONG_PACKED_PREFIX);
    song->track_pos_ptr = song->track_pos;
    song->status_ptr = song->running_status;
    set_tempo(DEFAULT_TEMPO_US);
    song->ticks_to_event = 1;                                   /* the first event comes with the next tick, whatever its time is */
    song->active = TRUE;
    return OK;
}
