/* Sound: music, effects and loading of the music banks. Sound types 0/1 (AdLib, Roland) call the driver S00.BIN,
   types 2/3 (speaker and others) write into the mailbox at the start of the driver that is loaded with the music. */
#include "leg.h"

/* Drivers with a mailbox are started and closed by a call of their second entry */
static void call_mailbox_driver_entry(void)
{
    sound_driver.half.offset = DRIVER_ENTRY_OFFSET;
    call_sound_driver(0, 0, NO_SEGMENT);
    sound_driver.half.offset = 0;
}

/* 02a9 Starts a tune; ffh (and with a mailbox driver every number from 8 on) only stops the sound */
void play_music(uint8_t tune)
{
    if (sound_type >= SOUND_NONE)
        return;
    stop_all_sound();
    if (sound_type >= SOUND_SPEAKER_FALLBACK) {
        tune++;
        if (tune != 0 && tune < TUNE_COUNT_SPEAKER)
            sound_driver.mailbox->music_number = tune;
    } else if (!(tune & TUNE_LOOP_FLAG))
        call_sound_driver(WORD(DRIVER_PLAY, tune | TUNE_LOOP_FLAG), VOICE_MUSIC, NO_SEGMENT);
}

/* 02f2 Plays an effect; bit 7 is ignored. Effect 10h reads one byte behind sound_effect_map (original bug) */
void play_sound_effect(SoundEffect effect)
{
    uint8_t number;

    effect &= SFX_NUMBER_MASK;
    if (effect >= SOUND_EFFECT_COUNT || sound_type >= SOUND_NONE)
        return;
    number = sound_effect_map[effect];
    if (sound_type >= SOUND_SPEAKER_FALLBACK)
        sound_driver.mailbox->effect_number = (number + 1) & SFX_NUMBER_MASK;
    else
        call_sound_driver(WORD(DRIVER_PLAY, number), VOICE_EFFECT, NO_SEGMENT);
}

/* 033e Stops the calls from the timer interrupt and closes the driver */
void shutdown_sound_driver(void)
{
    sound_tick_enabled = 0;
    if (sound_type >= SOUND_NONE)
        return;
    if (sound_type >= SOUND_SPEAKER_FALLBACK)
        call_mailbox_driver_entry();
    else
        call_sound_driver(WORD(DRIVER_CLOSE, 0), 0, NO_SEGMENT);
}

/* 036f Silences music and effects */
void stop_all_sound(void)
{
    SoundMailbox far *mailbox;

    if (sound_type >= SOUND_NONE)
        return;
    if (sound_type >= SOUND_SPEAKER_FALLBACK) {
        mailbox = sound_driver.mailbox;
        mailbox->stop_effect = MAILBOX_STOP;
        mailbox->music_number = MAILBOX_STOP;
    } else
        call_sound_driver(WORD(DRIVER_STOP, 0), 0, NO_SEGMENT);
}

/* 039b Loads PACS\R<type><bank>.PAC and starts the driver again */
static void load_music_bank(uint8_t bank_digit)
{
    Segment segment;
    uint8_t type_digit;

    sound_tick_enabled = 0;
    if (sound_type >= SOUND_NONE)
        return;
    segment = music_data_segment;
    if (sound_type >= SOUND_SPEAKER_FALLBACK)
        segment = sound_driver.half.segment;            /* this file is driver and music */
    if (sound_type == SOUND_ROLAND)
        type_digit = MUSIC_DIGIT_ROLAND;
    else if (sound_type == SOUND_ADLIB)
        type_digit = MUSIC_DIGIT_ADLIB;
    else
        type_digit = MUSIC_DIGIT_SPEAKER;
    music_file_name[6] = type_digit;
    music_file_name[7] = bank_digit;
    load_packed_file((char *)music_file_name, FARPTR(uint8_t, segment, 0));
    stop_all_sound();
    if (sound_type >= SOUND_SPEAKER_FALLBACK)
        call_mailbox_driver_entry();
    else
        call_sound_driver(sound_type == SOUND_ADLIB ? DRIVER_INIT_ADLIB : DRIVER_INIT_ROLAND, sound_type, music_data_segment);
    sound_tick_enabled = SOUND_TICK_ON;
}

/* 0395 Music of the dungeons (bank 1) */
void load_dungeon_music(void)
{
    load_music_bank(MUSIC_DIGIT_DUNGEON);
}

/* 0399 Music of the overland map and the towns (bank 2) */
void load_overworld_music(void)
{
    load_music_bank(MUSIC_DIGIT_OVERLAND);
}
