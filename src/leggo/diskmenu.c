/* Loading and saving games, the requests for the three program disks, going on after a game is loaded, and the cheat
   names */
#include "leg.h"

#define SLOT_DIGITS 6           /* place of the digits in LEGEND00.SAV */

/* Asks for a disk until a file of it can be opened */
static void require_disk(uint8_t *probe_name, uint8_t *message)
{
    DosResult file;

    for (;;) {
        file = dos_open(probe_name);
        if (!file.failed)
            break;
        show_window_on_blank((TextWindow *)message);
        clear_back_buffer();
        present_full_screen();
    }
    dos_close(file.value);
}

/* 16d8 Disk LEGEND WORLD */
void require_world_disk(void)
{
    require_disk(world_disk_probe_name, msg_insert_world_disk);
}

/* 1700 Disk LEGEND DUNGEON */
void require_dungeon_disk(void)
{
    require_disk(dungeon_disk_probe_name, msg_insert_dungeon_disk);
}

/* 1721 Disk LEGEND GAME */
void require_game_disk(void)
{
    require_disk(game_disk_probe_name, msg_insert_game_disk);
}

/* 1b54 Num Lock in a town: disk menu, without saving where the disk icon is crossed out */
void open_disk_menu_from_town(void)
{
    game_over_countdown = 0;
    if (screen_mode_flags & MODE_SAVE_FORBIDDEN)
        game_over_countdown = FORCED_DISK_MENU;
    disk_menu_then_inventory();
}

/* 1b6c Disk icon of the inventory */
void click_disk_icon(void)
{
    if (!(screen_mode_flags & MODE_SAVE_FORBIDDEN))
        disk_menu_then_inventory();
}

/* 1b76 */
void disk_menu_then_inventory(void)
{
    run_disk_menu();
    restart_at(AT_INVENTORY);
}

static void show_disk_error(uint8_t *message)
{
    show_window_on_blank((TextWindow *)message);
    disk_menu_finish();
}

/* 1bee Saves the game state after a confirmation */
static void save_game(uint16_t slot_digits)
{
    DosResult file, written;

    confirm_save_slot_digits = slot_digits;
    if (show_window_wait_input((TextWindow *)msg_confirm_save).key == KEY_ESC) {
        disk_menu_finish();
        return;
    }
    disk_operation = DISK_BUSY;
    file = dos_create(save_file_name);
    if (file.failed) {
        show_disk_error(msg_disk_write_error);
        return;
    }
    written = dos_write(file.value, SAVE_SIZE, save_magic);
    if (written.failed || dos_close(file.value).failed) {
        show_disk_error(msg_disk_write_error);          /* original bug: after a write error the file stays open */
        return;
    }
    if (written.value != SAVE_SIZE && dos_free_kilobytes() < DISK_FULL_KB) {
        dos_delete(save_file_name);
        show_disk_error(msg_disk_full);
        return;
    }
    disk_menu_finish();
}

/* 1c66 Loads a game: file into the back buffer, and from there into the data segment if it is a saved game */
static void load_game_from_slot(uint16_t slot_digits)
{
    DosResult file, loaded;
    uint8_t far *source;
    uint8_t *target;
    uint16_t i;

    confirm_load_slot_digits = slot_digits;
    if (show_window_wait_input((TextWindow *)msg_confirm_load).key == KEY_ESC) {
        disk_menu_finish();
        return;
    }
    disk_operation = DISK_BUSY;
    file = dos_open(save_file_name);
    if (file.failed) {
        disk_menu_finish();
        return;
    }
    loaded = dos_read(file.value, FRAME_BYTES, FARPTR(uint8_t, SEG_BACK_BUFFER, 0));
    if (dos_close(file.value).failed || loaded.failed
        || loaded_magic_low != SAVE_MAGIC_LOW || loaded_magic_high != SAVE_MAGIC_HIGH) {
        disk_menu_finish();
        return;
    }
    sound_tick_enabled = 0;
    stop_all_sound();
    if (sound_type >= SOUND_SPEAKER_FALLBACK)
        shutdown_sound_driver();
    source = FARPTR(uint8_t, SEG_BACK_BUFFER, 0);
    target = (uint8_t *)save_magic;
    for (i = SAVE_SIZE; i != 0; i--)
        *target++ = *source++;
    disk_menu_finish();
    resume_loaded_game();
}

/* 1b7f F1 load, F5 quit, F10 save; other keys leave the menu. With game_over_countdown = ffh only load and quit */
void run_disk_menu(void)
{
    uint8_t choice, slot;
    uint16_t slot_digits;

    for (;;) {
        reset_disk_drive();
        choice = show_window_wait_key((TextWindow *)(game_over_countdown == FORCED_DISK_MENU ? msg_disk_menu_no_save : msg_disk_menu)) - KEY_F1;
        if (choice == 0)
            break;
        if (choice == QUIT_MENU_INDEX) {
            if (game_over_countdown == FORCED_DISK_MENU || show_window_wait_input((TextWindow *)msg_confirm_quit).key == KEY_Y)
                quit_to_dos();
        } else if (game_over_countdown == 0) {
            if (choice == SAVE_MENU_INDEX)
                break;
            disk_menu_finish();
            return;
        }
    }
    slot = show_window_wait_input((TextWindow *)(choice == 0 ? msg_choose_load_slot : msg_choose_save_slot)).key;
    if (slot < KEY_1 || slot > KEY_0) {
        disk_menu_finish();
        return;
    }
    slot = slot == KEY_0 ? 0 : slot - KEY_1 + 1;
    slot_digits = byte_to_hex(slot).text;
    *(uint16_t *)&save_file_name[SLOT_DIGITS] = slot_digits;
    if (choice == 0)
        load_game_from_slot(slot_digits);
    else
        save_game(slot_digits);
}

/* 1c56 "Press any key to return" */
void disk_menu_finish(void)
{
    disk_operation = DISK_IDLE;
    show_window_on_blank((TextWindow *)msg_return_to_game);
}

/* 1ce7 Loads pictures and music for the place where the loaded game was saved */
void resume_loaded_game(void)
{
    if (!(screen_mode_flags & MODE_DUNGEON)) {
        require_world_disk();
        load_party_sprites();
        load_overland_graphics();
        load_site_scenes();
        return;
    }
    message_ring_write = 0;
    message_rows_pending = 0;
    message_ring_top = 0;
    message_timer = 0;
    load_monster_sprites();
    require_game_disk();
    load_party_sprites();
    load_dungeon_music();
    play_song_music(active_song);
    load_dungeon_tile_gfx();
    load_dungeon_fixture_gfx();
}

/* 1f74 Cheat: home place of the Runemaster "tagone" (best horses, all runes and songs, reagents, 999 hit points), "tagtwo"
   (also the last task and gold) or "taggod" (also invulnerable). Original bug: a level of up to 22 is calculated for every
   hero but not stored */
void check_cheat_name(void)
{
    uint8_t *name = find_word(HOME_NAME_RUNEMASTER).text;
    uint16_t letters;
    uint8_t last_letter, protection = 0;
    int16_t i;

    letters = *(uint16_t *)&name[3] | ASCII_LOWER_CASE2;
    last_letter = name[5] | ASCII_LOWER_CASE;
    if ((*(uint16_t *)name | ASCII_LOWER_CASE2) != CHEAT_TA || (name[2] | ASCII_LOWER_CASE) != CHEAT_G)
        return;
    if (letters != CHEAT_ON || last_letter != CHEAT_E) {
        if (letters == CHEAT_GO && last_letter == CHEAT_D)
            protection = MISC_INVULNERABLE;
        else if (letters != CHEAT_TW || last_letter != CHEAT_O)
            return;
        quest_stage = CHEAT_QUEST_STAGE;
        *(uint8_t *)&heroes[0].gold_hi = CHEAT_GOLD_HI;
    }
    steed_type = STEED_DESTRIER;
    runes_known = CHEAT_ALL;
    songs_known = LOW(CHEAT_ALL);
    for (i = 0; i < REAGENT_COUNT; i++)
        reagent_stock[i] = REAGENT_LIMIT;
    for (i = 0; i < HERO_COUNT; i++) {
        heroes[i].hp = CHEAT_HP;
        heroes[i].hp_max = CHEAT_HP;
        heroes[i].misc_flags = heroes[i].misc_flags & MISC_KEEP_BITS | protection;
    }
}
