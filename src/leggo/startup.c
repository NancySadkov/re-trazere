/* Program start and end, conversion of the SELECT characters, interrupt handlers for timer, keyboard and critical errors.
   The numbers in the comments are the offsets of the routines in the original program. */
#include "leg.h"

extern uint8_t far program_end;                         /* START.ASM: last segment of the program */

/* 0024 Allocates memory for sound driver and music and loads S00.BIN. When memory is short type 0/1 becomes 2, 2/3 becomes 4 */
static void allocate_sound_memory(void)
{
    Segment segment;

    for (;;) {
        sound_type = bios_sound_type;
        if (sound_type >= SOUND_NONE)
            return;
        if (dos_allocate(sound_type < SOUND_SPEAKER_FALLBACK ? SOUND_PARAGRAPHS_S00 : SOUND_PARAGRAPHS_SPEAKER, &segment)) {
            if (sound_type >= SOUND_SPEAKER_FALLBACK) {
                bios_sound_type = SOUND_NONE;           /* original bug: sound_type itself keeps its value */
                return;
            }
        } else {
            sound_driver.half.segment = segment;
            if (sound_type >= SOUND_SPEAKER_FALLBACK)
                return;
            if (!dos_allocate(sound_type == SOUND_ROLAND ? MUSIC_PARAGRAPHS_ROLAND : MUSIC_PARAGRAPHS_ADLIB, &music_data_segment)) {
                load_file((char *)sound_driver_file_name, (uint8_t far *)sound_driver.mailbox);
                return;
            }
            dos_free(segment);
        }
        bios_sound_type = SOUND_SPEAKER_FALLBACK;
    }
}

/* 0000 Program start: memory, sound, interrupts, screen; then the loaded game or a new game with the characters of SELECT.
   The original also set the stack pointer here (START.ASM does it now). */
void entry(Segment psp_segment)
{
    uint16_t i;
    uint16_t far *saved_game;
    uint8_t far *source;
    uint8_t *target;

    dos_resize(psp_segment, PARAGRAPH(SEGMENT_OF(program_end)) + 1 - PARAGRAPH(psp_segment));
    dos_allocate(WORK_BUFFER_PARAGRAPHS, &work_buffer_segment);
    save_block_segment = bios_save_segment;
    allocate_sound_memory();

    disable();
    hook_keyboard();

    video_type = bios_video_type;
    if (video_type == VIDEO_MCGA) {
        set_video_mode(VIDEO_SET_MODE_13H, video_type);
        set_game_palette();
    }
    locator_type = bios_locator_type;
    init_tables_and_spell_pools();
    if (video_type != VIDEO_MCGA) {
        draw_mouse_pointer();
        erase_mouse_pointer();
    }
    install_timer_interrupt();
    enable();

    saved_game = FARPTR(uint16_t, save_block_segment, 0);
    if (saved_game[0] == SAVE_MAGIC_LOW && saved_game[1] == SAVE_MAGIC_HIGH) {
        source = (uint8_t far *)saved_game;
        target = (uint8_t *)save_magic;
        for (i = SAVE_SIZE; i != 0; i--)
            *target++ = *source++;
        resume_loaded_game();
        set_game_palette();
        restart_at(AT_INVENTORY);
    }
    import_select_characters();
    require_world_disk();
    clear_back_buffer();
    present_full_screen();
    set_game_palette();
    show_victory_picture();
    wait_three_ticks_and_seed();
    tick_countdown = NEW_GAME_PICTURE_TICKS;
    load_overland_graphics();
    init_overland_new_game();
    load_party_sprites();
    wait_ticks_and_seed_shop_rng();
    restart_at(AT_OVERLAND);
}

/* Called by START.ASM; never returns */
void program_start(Segment psp_segment)
{
    entry(psp_segment);
}

/* Called by restart_at() with an empty stack; none of the loops returns */
void program_loop(int16_t place)
{
    switch (place) {
    case AT_DUNGEON_FRAME:      dungeon_frame_loop(); break;
    case AT_DUNGEON_VIEW:       resume_dungeon_view(); break;
    case AT_INVENTORY:          enter_inventory_screen(); break;
    case AT_INVENTORY_POLL:     inventory_poll_loop(); break;
    case AT_TOWN_INPUT:         town_input_loop(); break;
    case AT_TOWN_REENTER:       town_reenter_after_modal(); break;
    case AT_TOWN_AFTER_DUNGEON: return_to_town_after_dungeon(); break;
    case AT_OVERLAND:           overland_main_loop(); break;
    case AT_OVERLAND_FRAME:     overland_frame_loop(); break;
    }
}

/* Stirs the random generator until the countdown ends, then makes the seed of this game. leftover_high is what the caller
   leaves in AH: the original passes it on to the dice by accident, and the seed depends on it. */
static void wait_and_seed(uint8_t leftover_high)
{
    uint8_t value;
    uint16_t count;

    do
        random_byte();
    while (tick_countdown != 0);
    count = rng_state;
    value = random_byte();
    count |= roll_n_plus_one_d6(WORD(leftover_high, value)) << 8;
    do
        value = random_byte();
    while (--count != 0);
    session_random_seed = value;
}

/* 0179 Waits 3/54.6 seconds and draws the random seed of this session */
void wait_three_ticks_and_seed(void)
{
    tick_countdown = SCROLL_TICKS_START;
    wait_and_seed((video_type >= VIDEO_FIRST_PLANAR && video_type < VIDEO_MCGA) ? VIDEO_PALETTE_FN : 0);     /* from set_game_palette */
}

/* 017f Draws random numbers until tick_countdown is 0, then a random count of them more; the last one is the seed of this session.
   The original left AH as it was, so the number of dice also had the palette function 10h of the last picture in its high byte
   (EGA and VGA). It only changes how often the generator is called. */
void wait_ticks_and_seed_shop_rng(void)
{
    wait_and_seed(0);
}

static void fill_bytes(uint8_t *target, uint16_t count, uint8_t value)
{
    while (count-- != 0)
        *target++ = value;
}

/* 01a1 Takes over the characters of SELECT.EXE: 4 picture bytes, 8 bytes of attributes per hero, then the names.
   A name record is 3 bytes, first name, end code, rest of the name, end code, 2 bytes, home place, end code. */
void import_select_characters(void)
{
    uint8_t far *source = FARPTR(uint8_t, save_block_segment, 0);
    uint8_t *name;
    uint8_t *text;
    uint8_t *second_length;
    uint8_t pictures;
    uint8_t first_length;
    uint16_t i;
    uint16_t hero_index;
    HeroStatView *hero;
    CountedString entry_text;

    for (hero_index = 0; hero_index < HERO_COUNT; hero_index++) {
        pictures = *source++ & SELECT_PICTURE_BITS;
        heroes[hero_index].misc_flags = pictures;
    }
    if (pictures & MISC_ALTERNATE_PICTURE)              /* only the last hero is tested */
        for (i = 0; i < sizeof(ColourMap); i++)
            hero_colour_maps[HERO_RUNEMASTER * sizeof(ColourMap) + i] = hero_colour_maps[HERO_TROUBADOUR * sizeof(ColourMap) + i];

    hero = (HeroStatView *)heroes;
    for (hero_index = 0; hero_index < HERO_COUNT; hero_index++, hero++) {
        for (i = 0; i <= STAT_BYTES_LAST; i += 2) {
            hero->stat_bytes[i] = *source;
            hero->stat_bytes[i + 1] = *source++;
        }
        hero->hp = *source;
        hero->hp_max = *source++;
    }

    for (hero_index = 0; hero_index < HERO_COUNT; hero_index++) {
        source += 3;
        name = find_word(HERO_NAME_WORD + 2 * hero_index).text;
        fill_bytes(name, NAME_FIELD_BYTES, MSG_END);
        text = name;
        do
            *text++ = *source;
        while (!(*source++ & SIGN_BIT));
        second_length = text - 1;                       /* the end code makes room for the length of the second word */
        while (!(*source & SIGN_BIT))
            *text++ = *source++;
        first_length = second_length - name;
        name[-1] = first_length;
        *second_length = NAME_TEXT_BYTES - first_length;

        entry_text = find_counted_string(ITEM_WORD_CORPSE_FIRST + hero_index, item_word_list);
        text = entry_text.text;
        fill_bytes(text, entry_text.length, MSG_END);
        for (i = 0; i < name[-1]; i++)
            *text++ = name[i];
        text[0] = ASCII_QUOTE;
        text[1] = ASCII_S;

        source += 3;
        entry_text = find_word(HOME_NAME_WORD + hero_index);
        text = entry_text.text;
        fill_bytes(text, entry_text.length, MSG_END);
        while (!(*source & SIGN_BIT))
            *text++ = *source++;
        do
            source++;
        while (*source != TXT_CURSOR);
    }
}

/* 0419 NumLock/Pause asks "Quit to DOS", Y ends the program */
void check_quit_key(void)
{
    if (last_scancode == KEY_NUMLOCK && show_window_wait_input((TextWindow *)msg_confirm_quit).key == KEY_Y)
        quit_to_dos();
}

/* 0443 Closes the sound, restores the interrupts, the timer rate and the video mode and ends the program */
void quit_to_dos(void)
{
    uint8_t exit_code;

    shutdown_sound_driver();
    disable();
    unhook_keyboard();
    unhook_timer();
    enable();
    exit_code = set_video_mode(bios_saved_video_mode, 0);
    dos_exit(exit_code);
}

/* 049d Puts the timer handler into INT 8 and sets the timer to 54.6 Hz */
void install_timer_interrupt(void)
{
    hook_timer();
}

/* 04c5 Timer tick, 54.6 Hz: every third one goes to the BIOS; then sound driver, input and pointer */
void int8_timer_handler(void)
{
    if (--bios_tick_divider == 0) {
        bios_tick_divider = BIOS_TICK_RATIO;
        call_bios_timer();
    } else
        outportb(PORT_PIC_COMMAND, PIC_EOI);
    if (sound_tick_enabled != 0)
        call_sound_driver(WORD(DRIVER_TICK, 0), 0, NO_SEGMENT);
    timer_tick_update();
}

/* 0504 DOS critical error: ignore */
uint8_t int24_critical_error_handler(void)
{
    return 0;
}

/* 0611 Keyboard: make codes go to last_scancode, the pointer keys set and clear their bits in pointer_key_state instead */
void int9_keyboard_handler(void)
{
    uint8_t code = inportb(PORT_KBD_DATA);
    uint8_t control;
    uint8_t bit;
    int16_t i;

    if (code < KBD_EXTENDED_PREFIX && code != KEY_LSHIFT) {
        if (!(code & SIGN_BIT))
            last_scancode = code;
        for (i = 0, bit = PKEY_KP5; bit != 0; i++, bit >>= 1)
            if ((code & SCANCODE_MASK) == pointer_key_scancodes[i]) {
                last_scancode = KEY_NONE;
                if (code & SIGN_BIT)
                    pointer_key_state.now &= ~bit;
                else
                    pointer_key_state.now |= bit;
                break;
            }
    }
    control = inportb(PORT_KBD_CONTROL);
    outportb(PORT_KBD_CONTROL, control | KBD_ACK_BIT);
    outportb(PORT_KBD_CONTROL, control);
    outportb(PORT_PIC_COMMAND, PIC_EOI);
}
