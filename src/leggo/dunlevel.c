/* Entry into a dungeon from a town, loading and saving of its levels, and the battle in the open field
   that the Enemy Banner page starts. */
#include "leg.h"
#include "townint.h"

/* 9770 Average level of the heroes, and the monster level = average + quest_stage / 2 */
PartyLevel calc_party_level(void)
{
    PartyLevel level;
    uint8_t sum = 0;
    int16_t i;

    for (i = 0; i < HEROES; i++)
        sum += heroes[i].level;
    level.average = sum >> 2;
    level.monster_level = (level.average * 2 + LOW(quest_stage) & QUEST_STAGE_MASK) >> 1;
    return level;
}

/* 97e8 Loads SPIT\Mxx.PAC (xx = 80h + dungeon): the inscriptions of the dungeon */
void load_dungeon_monster_gfx(void)
{
    HexDigits digits = byte_to_hex(LOW(dungeon_index) | INSCRIPTION_FILE_FIRST);

    *(uint16_t *)(sprite_file_name + 6) = digits.text;
    load_packed_file((char *)sprite_file_name, (uint8_t far *)inscription_offsets);
}

/* 9805 Runs a dungeon; monster level = party level + bonus. Afterwards the town is entered again */
void start_dungeon(uint16_t last_level, uint8_t level_bonus, DungeonId dungeon, uint8_t *tilesets)
{
    PartyLevel level = calc_party_level();

    start_dungeon_with_level(last_level, level.monster_level + level_bonus, dungeon, tilesets);
}

/* 9808 The same with a fixed monster level (cellar of the Guild) */
void start_dungeon_with_level(uint16_t last_level, uint8_t level, DungeonId dungeon, uint8_t *tilesets)
{
    DungeonEntry *entry;
    uint16_t i;

    monster_level = level;
    for (i = 0; i < (uint16_t)((last_level + 1) * 4); i++)
        dungeon_level_tilesets[i] = tilesets[i];
    field_battle_flag = FIELD_NONE;
    dungeon_index = dungeon;
    entry = &dungeon_entry_table[dungeon];
    dungeon_level = entry->start_level;
    room_map_y = entry->room & CELL_LOW_NIBBLE;
    room_map_x = entry->room >> 4;
    room_entry_cell.x = entry->party_cell >> 4;
    room_entry_cell.y = entry->party_cell & CELL_LOW_NIBBLE;
    monster_reserve = 0;
    load_dungeon_level();
    load_dungeon_monster_gfx();
    run_dungeon();
    restart_at(AT_TOWN_AFTER_DUNGEON);
}

/* 986f Loads the town pictures again and restarts the town loop */
void return_to_town_after_dungeon(void)
{
    load_site_scenes();
    restart_at(AT_TOWN_REENTER);
}

/* 9875 Stairs: saves the level and loads the next one; the side of the exit tells up or down, reversed in towers */
void change_dungeon_level(uint16_t exit_side)
{
    save_dungeon_level();
    *(uint8_t *)&dungeon_level += dungeon_entry_table[dungeon_index].level_xor ^ stair_level_delta[exit_side];
    load_dungeon_level();
}

/* 9890 Unpacks the maps of the current level, loads its room templates and opens the doors unlocked before */
void load_dungeon_level(void)
{
    Offset offset;
    uint16_t level_code = dungeon_index << 4 | dungeon_level, i;
    uint16_t *packed;
    LockedDoor *door;
    TemplateObject *object;
    HexDigits digits;

    for (i = 0; i < MAP_LEVEL_CELLS; i++)
        level_room_map[i] = EMPTY_SQUARE;
    offset = level_map_offsets[dungeon_index << 3 | dungeon_level];
    if (offset & SIGN_BIT_WORD)
        return;
    packed = (uint16_t *)(level_room_bitmaps + SWAP(offset));
    for (i = 0; i < LEVEL_BITMAP_WORDS; i++)
        empty_squares[i] = *packed++;
    for (i = 0; i < LEVEL_BITMAP_WORDS; i++)
        visited_rooms[i] = *packed++;
    for (i = 0; i < TEMPLATE_EXIT_WORDS; i++)           /* 40h bytes: the unused figure_pointers[0..3] are written too */
        ((uint16_t *)template_exit_masks)[i] = *packed++;
    for (i = 0; i < PLACED_ROOMS_MAX && *packed; i++, packed++)     /* low byte = x<<4 | y, high byte = template */
        level_room_map[(*packed & MAP_LAST_ROW) << 4 | (*packed >> 4 & MAP_LAST_ROW)] = *packed & KEEP_HIGH_BYTE;

    require_dungeon_disk();
    digits = byte_to_hex(LOW(level_code));
    *(uint16_t *)(path_rooms_pac + 7) = digits.text;
    load_packed_file(path_rooms_pac, (uint8_t far *)room_templates);

    /* Original bug: only an end mark of 7fh to feh stops the search, but the table ends with ffh,
       so it goes on into the variables behind it until such a byte turns up. */
    door = locked_door_table;
    do {
        if (door->dungeon_level == LOW(level_code) && door->key & SIGN_BIT) {     /* unlocked */
            object = room_templates[door->room].objects;
            for (i = 0; i < TEMPLATE_OBJECTS; i++, object++)
                if (object->cell_xy == door->cell_xy)
                    object->gfx -= DOOR_LOCK_BIAS;
        }
    } while (!(uint8_t)(((door++)->dungeon_level + 1) & SIGN_BIT));

    for (i = 0; i < 4; i++)
        monster_sprite_files[i] = dungeon_level_tilesets[dungeon_level * 4 + i];
    load_monster_sprites();
}

/* 997d Packs the maps of the current level back into the level store; nothing to do after a field battle */
void save_dungeon_level(void)
{
    uint16_t *packed;
    uint16_t i, room, rooms_left;
    int16_t x, y;

    dismiss_all_monsters();
    if (LOW(dungeon_index) >= STORED_DUNGEONS)
        return;
    packed = (uint16_t *)(level_room_bitmaps + SWAP(level_map_offsets[dungeon_index << 3 | dungeon_level]));
    for (i = 0; i < LEVEL_BITMAP_WORDS; i++)
        *packed++ = empty_squares[i];
    for (i = 0; i < LEVEL_BITMAP_WORDS; i++)
        *packed++ = visited_rooms[i];
    for (i = 0; i < TEMPLATE_EXIT_WORDS; i++)
        *packed++ = ((uint16_t *)template_exit_masks)[i];
    for (i = 0; i < PLACED_ROOMS_MAX; i++)
        packed[i] = 0;
    rooms_left = PLACED_ROOMS_MAX;
    for (y = MAP_LAST_ROW; y >= 0; y--)
        for (x = MAP_LAST_ROW; x >= 0; x--) {
            room = level_room_map[y * MAP_SIZE + x];
            if (room & SIGN_BIT)                            /* corridor or empty */
                continue;
            *packed++ = room & KEEP_HIGH_BYTE | x << 4 | y;
            if (--rooms_left == 0)
                return;
        }
}

/* Tail of check_army_encounter (c4b2): the army keeps the rest of the reserve as strength, the party stops,
   and the overland map goes on */
static void finish_army_encounter(void)
{
    NearbyArmy nearby = find_nearby_army();
    uint8_t rest = LOW(monster_reserve);

    if (monster_reserve & SIGN_BIT_WORD)                       /* destroyed, or 7fh after the party hid */
        nearby.army->strength = rest >= RESERVE_SPENT ? RESERVE_SPENT : MOB_STRENGTH_MAX;
    else
        nearby.army->strength = rest >= MOB_STRENGTH_MAX ? MOB_STRENGTH_MAX : rest;
    nearby.party->steps_left = -1;
    nearby.party->dest.xy = nearby.party->grid.xy;
    nearby.party->target_x = nearby.party->x;
    nearby.party->target_y = nearby.party->y;
    restart_at(AT_OVERLAND);
}

/* 9a28 Fights the field battle unless the party hid from the army */
void resolve_field_battle(void)
{
    field_battle_flag = FIELD_NEW;
    if (monster_reserve & RESERVE_ARMY_AVOIDED) {
        finish_army_encounter();
        return;
    }
    load_monster_sprites();
    run_dungeon();
    after_field_battle();
}

/* 9a40 Back from the battle: Enemy Banner scene with the result. A party that fled loses its horses */
void after_field_battle(void)
{
    SteedType steed;

    clear_back_buffer();
    floor_purge_wilderness();
    if (!load_enemy_banner_scene()) {
        open_scene(SCENE_ENEMY_BANNER, 0);
        draw_location_bottom_panel();
        draw_ornate_window(MENU_WINDOW_X, MENU_WINDOW_Y, MENU_WINDOW_WIDTH, MENU_WINDOW_HEIGHT);
        print_centred_word(W_ENEMY_BANNER, 3, MENU_TITLE_COLOUR);
        text_colour = MENU_TEXT_COLOUR;
        text_background_colour = TEXT_PAPER;
        if (monster_reserve & RESERVE_ARMY_AVOIDED)     /* negative reserve: here the army is destroyed */
            print_text(txt_army_destroyed);
        else {
            steed = steed_type;
            steed_type = 0;
            if (steed)
                print_text(txt_horses_eaten);
            print_text(txt_army_moves_on);
        }
        present_full_screen();
        wait_key_with_town_animation();
    }
    finish_army_encounter();
}

/* 9aaa Waits for a key or click while the location picture keeps animating */
void wait_key_with_town_animation(void)
{
    uint8_t clicked;
    ScanCode key;

    tick_countdown = FRAME_TICKS_TOWN;
    while (tick_countdown != 0)
        ;
    tick_scene_animation();
    pointer_button_state = 0;
    do {
        last_scancode = KEY_NONE;
        do {
            if (tick_countdown == 0) {
                tick_countdown = FRAME_TICKS_TOWN;
                tick_scene_animation();
                present_full_screen();
            }
            clicked = pointer_button_state & POINTER_CLICK;
            key = last_scancode;
        } while (!clicked && key == KEY_NONE);
    } while (key & SIGN_BIT);
}
