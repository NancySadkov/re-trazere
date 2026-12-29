/* The inventory screen: its loop, moving, equipping, dropping and giving away items; map of the dungeon level; attributes
   and song of the party */
#include "leg.h"

#define CELL_XY(cell) ((uint8_t)((cell).x << 4 | (cell).y))
#define ROOM_DOT_GLYPHS 0x30        /* place of the 16 map glyphs of the templates 0 and 1 behind the frames in object_anim_frames */
#define IS_MYSTIC_ITEM(item) ((item) >= MYSTIC_FIRST && (item) < MYSTIC_END)
#define IS_QUEST_ITEM(item) ((item) >= QUEST_ITEM_KEY_FIRST && (item) < QUEST_ITEM_END)

/* 1806 Map of the level until a click or key. In a battle the map button leaves the battlefield */
void show_dungeon_map(void)
{
    int16_t i;
    uint8_t locks[4];
    TextCursor cursor;

    if (field_battle_flag & FIELD_POPULATED) {
        leave_dungeon();
        return;
    }
    draw_ornate_window(MAP_WINDOW_X, MAP_WINDOW_Y, MAP_WINDOW_WIDTH, MAP_WINDOW_HEIGHT);
    for (i = 0; i < 4; i++)
        locks[i] = random_room_door_locks[i];
    draw_dungeon_map_rooms();
    for (i = 0; i < 4; i++)
        random_room_door_locks[i] = locks[i];
    txt_map_town_name.town_word = LOW(current_site) + SITE_NAME_WORD;
    txt_map_town_name.column = (uint8_t)(MAP_TITLE_COLUMNS - find_word(txt_map_town_name.town_word).length) >> 1;
    cursor = print_message(0, (uint8_t *)&txt_map_town_name, 0);
    txt_map_level.digit = byte_to_hex(LOW(dungeon_level) + 1).low_digit;
    print_control_string_set_ds((uint8_t *)&txt_map_level, cursor.text_pos);
    pointer_button_state &= (uint8_t)~POINTER_CLICK;
    for (;;) {
        tick_countdown = FRAME_TICKS;
        frame_counter++;
        animate_corner_mascot();
        restore_mascot_corner();
        do {
            random_byte();
            random_below_six();
            present_full_screen();
            if ((pointer_button_state & POINTER_CLICK) || last_scancode != KEY_NONE) {
                last_scancode = KEY_NONE;
                pointer_button_state &= (uint8_t)~POINTER_CLICK;
                return;
            }
        } while (tick_countdown != 0);
    }
}

/* 18ae All rows of the map and the mark of the party */
void draw_dungeon_map_rooms(void)
{
    int16_t row;
    uint8_t mark_colour;

    select_colour_map(MAP_COLOURS);
    for (row = MAP_LAST_ROW; row >= 0; row--)
        draw_dungeon_map_row(row);
    mark_colour = video_type == VIDEO_CGA ? 0 : MAP_MARK_COLOUR;
    text_colour = mark_colour;
    text_background_opaque = 0;
    draw_char(MAP_MARK_CHAR, (uint16_t)LOW(room_map_y) * SCREEN_ROW_BYTES * 8 + room_map_x + MAP_MARK_OFFSET);
    text_background_opaque = TEXT_OPAQUE;
}

/* Glyph of a room: 1 + mask of its exits for corridors, 0 for other rooms */
static uint8_t map_glyph(uint16_t column, uint16_t row)
{
    uint16_t room = SWAP(level_room_map[row * MAP_SIZE + column]);
    uint8_t template_word = LOW(room);
    uint8_t glyph = 0;
    int16_t side;

    if (room & SIGN_BIT_WORD) {
        get_corridor_exits(column, row);
        for (side = 3; side >= 0; side--) {
            glyph <<= 1;
            if (corridor_exits[side] != 0)
                glyph |= 1;
        }
        return glyph + 1;
    }
    if ((template_word & ROOM_TEMPLATE_MASK) >= CORRIDOR_ROOM_DOTS)
        return 0;
    /* template 0 or 1 with its three transform bits */
    return object_anim_frames[ROOM_DOT_GLYPHS + ((template_word & 1) << 3 | template_word >> 5)] + 1;
}

/* 18fd One row of the map; only visited rooms are drawn */
void draw_dungeon_map_row(uint16_t row)
{
    uint16_t visited = visited_rooms[row];
    uint16_t column;
    uint8_t glyph;

    for (column = 0; column < MAP_SIZE; column++) {
        if (visited & SIGN_BIT_WORD) {
            glyph = map_glyph(column, row);
            draw_big_char(glyph, row * 8 + MAP_ROOMS_Y, column * 8 + MAP_ROOMS_X);
        }
        visited <<= 1;
    }
}

/* 197b Opens the inventory; its loop follows */
void run_inventory_screen(void)
{
    selected_character_saved = selected_hero;
    screen_mode_flags |= MODE_INVENTORY;
    draw_inventory_screen();
    present_full_screen();
    pointer_button_state &= (uint8_t)~POINTER_CLICK;
    restart_at(AT_INVENTORY_POLL);
}

static void run_inventory_command(handler command, HeroRecord *hero)
{
    switch (command) {
    case H_CLICK_INVENTORY_SLOT: click_inventory_slot(hero); break;
    case H_CLICK_EQUIP_ICON:     click_equip_icon(hero); break;
    case H_CLICK_DROP_ICON:      click_drop_icon(hero); break;
    case H_CLICK_DISK_ICON:      click_disk_icon(); break;
    case H_CLICK_EXIT_INVENTORY: click_exit_inventory(); break;
    case H_CLICK_PORTRAIT_HERO0: click_portrait_hero0(hero); break;
    case H_CLICK_PORTRAIT_HERO1: click_portrait_hero1(hero); break;
    case H_CLICK_PORTRAIT_HERO2: click_portrait_hero2(hero); break;
    case H_CLICK_PORTRAIT_HERO3: click_portrait_hero3(hero); break;
    }
}

/* 1997 Waits for a click on an area, or Num Lock for the disk menu. Never returns */
void inventory_poll_loop(void)
{
    HotAreaHit hit;
    int16_t button;

    for (;;) {
        if (last_scancode == KEY_NUMLOCK) {
            button = DISK_BUTTON_INDEX;
            break;
        }
        if (pointer_button_state & POINTER_CLICK) {
            pointer_button_state &= (uint8_t)~POINTER_CLICK;
            hit = hit_test_rects(INVENTORY_AREAS_BYTES / 2 - 1, inventory_hot_areas);
            if (!hit.none) {
                button = hit.index;
                break;
            }
        }
    }
    run_inventory_command(inventory_click_handlers[button], get_active_hero());
    inventory_refresh_and_poll();
}

/* 19d2 Shows the changes and goes on waiting */
void inventory_refresh_and_poll(void)
{
    refresh_inventory_contents();
    present_full_screen();
    restart_at(AT_INVENTORY_POLL);
}

/* 19da Click on a slot: picks an item up, puts it back or exchanges two items */
void click_inventory_slot(HeroRecord *hero)
{
    int16_t x = pointer_x;
    uint16_t y = pointer_y;
    uint8_t slot, held;
    Item item;
    int16_t i;

    slot = (y >= GRID_ROW2_Y ? SLOT_COLUMNS : 0) + (uint8_t)((int16_t)(x - GRID_X) / SLOT_SIZE);
    held = hero->held_index;
    if (held & SIGN_BIT) {
        if (hero->inventory[slot] != ITEM_NONE)
            hero->held_index = slot;
        return;
    }
    if (slot != held) {
        item = hero->inventory[slot];
        hero->inventory[slot] = hero->inventory[held];
        hero->inventory[held] = item;
        for (i = EQUIP_SLOT_LAST; i >= 0; i--)
            if (hero->equipment[i] == slot)
                hero->equipment[i] = held;
            else if (hero->equipment[i] == held)
                hero->equipment[i] = slot;
    }
    hero->held_index = NOT_HELD;
}

/* 1a38 Category = equipment slot of an item; 0 also for no item */
ItemCategory get_item_category(Item item)
{
    int16_t category;

    for (category = EQUIP_SLOT_LAST; category > 0; category--)
        if (item >= item_category_thresholds[category])
            break;
    return category;
}

/* 1af6 A bag of reagents is emptied into the stock of the party */
static void empty_reagent_bag(HeroRecord *hero, uint8_t slot)
{
    uint16_t *stock = &reagent_stock[(uint8_t)((uint8_t)(hero->inventory[slot] - REAGENT_BAG_FIRST) ^ REAGENT_INDEX_REVERSE)];
    uint16_t amount;

    hero->inventory[slot] = ITEM_NONE;
    amount = (random_byte() & REAGENT_BAG_RANDOM) + REAGENT_BAG_BASE + (quest_stage & QUEST_STAGE_MASK) + *stock;
    *stock = amount < REAGENT_LIMIT ? amount : REAGENT_LIMIT;
}

/* 1b26 The Craven Image (9 tries) and the Holy Relic (17 tries) raise the luck, the higher it is the less */
static void use_luck_item(HeroRecord *hero, uint8_t slot)
{
    uint8_t luck = hero->luck_max;
    int16_t tries = (hero->inventory[slot] - LUCK_ITEM_FIRST) * 8 + LUCK_TRIES;

    hero->inventory[slot] = ITEM_NONE;
    for (; tries != 0; tries--)
        if (random_byte() >> 3 >= luck)
            luck++;
    hero->luck = luck;
    hero->luck_max = luck;
}

/* 1a47 Equips the held item or takes it off. Usable items go to the off-hand, or into the weapon hand if the off-hand is
   full; a quick item (selected_slot) can only be one at a time */
void click_equip_icon(HeroRecord *hero)
{
    uint8_t held = hero->held_index;
    uint8_t new_index = held;
    Item item;
    ItemType *type;
    uint16_t slot;

    if (held & SIGN_BIT)
        return;
    hero->held_index = NOT_HELD;
    item = hero->inventory[held];
    type = &item_types[item];
    if (bit_masks_byte[hero->hero_class] & type->flags) {
        txt_held_item_line[0] = MSG_CLOSE;              /* "can't use that" */
        return;
    }
    slot = get_item_category(item);
    if (slot == CATEGORY_USABLE) {
        if (item < USABLE_BAG_END) {
            empty_reagent_bag(hero, held);
            return;
        }
        if (item >= LUCK_ITEM_FIRST && item < LUCK_ITEM_END) {
            use_luck_item(hero, held);
            return;
        }
        if (held == hero->equipment[SLOT_WEAPON]
            || (!(hero->equipment[SLOT_OFFHAND] & SIGN_BIT) && held != hero->equipment[SLOT_OFFHAND] && (hero->equipment[SLOT_WEAPON] & SIGN_BIT)))
            slot = SLOT_WEAPON;
    }
    if (hero->equipment[slot] == held)
        new_index = SLOT_NONE;                          /* was equipped: take it off */
    if (item == ITEM_MIXING_BOWL || ((slot == CATEGORY_INSTRUMENT || slot == CATEGORY_HELM || slot == CATEGORY_SHIELD || slot == CATEGORY_HANDS)
                                     && (type->flags & ITEMF_TYPE_BITS) >= ITEMF_TYPE_SPELL)) {
        if (!(hero->selected_slot & SIGN_BIT))
            hero->equipment[hero->selected_slot] = SLOT_NONE;
        hero->selected_slot = (new_index & SIGN_BIT) ? SLOT_NONE : slot;
    } else if (slot == CATEGORY_INSTRUMENT || slot == CATEGORY_HELM || slot == CATEGORY_SHIELD || slot == CATEGORY_HANDS) {
        if (hero->selected_slot == slot)
            hero->selected_slot = SLOT_NONE;
    }
    hero->equipment[slot] = new_index;
}

/* 1b79 Draws the inventory; its loop follows */
void enter_inventory_screen(void)
{
    draw_inventory_screen();
    inventory_refresh_and_poll();
}

/* 1d34 Drops the held item, unless it is equipped. In towns and on the map it is lost, keys and other quest items cannot be
   dropped there; on a battlefield only corpses of them. The mystic items vanish */
void click_drop_icon(HeroRecord *hero)
{
    uint8_t held;
    Item item;
    int16_t i;

    if ((hero->cell.x | hero->cell.y) & NOT_THERE)
        return;
    room_state_flags &= (uint8_t)~ROOM_UNTOUCHED;
    held = hero->held_index;
    if (held & SIGN_BIT)
        return;
    hero->held_index = NOT_HELD;
    for (i = EQUIP_SLOT_LAST; i >= 0; i--)
        if (hero->equipment[i] == held)
            return;
    item = hero->inventory[held];
    if (IS_QUEST_ITEM(item)) {
        if (!(screen_mode_flags & MODE_DUNGEON))
            return;
        if (field_battle_flag & FIELD_POPULATED) {
            if (item < CORPSE_FIRST)
                return;
            dead_heroes_mask |= bit_masks_byte[item - CORPSE_FIRST & 3];
        }
    }
    hero->inventory[held] = ITEM_NONE;
    if (!IS_MYSTIC_ITEM(item) && (screen_mode_flags & MODE_DUNGEON))
        floor_add_item(CELL_XY(hero->cell), item, 1);
}

/* 1dca Closes the inventory. Without an instrument the Troubadour's song ends. Never returns */
void click_exit_inventory(void)
{
    screen_mode_flags &= (uint8_t)~MODE_INVENTORY;
    selected_hero = selected_character_saved;
    if (heroes[HERO_TROUBADOUR].equipment[SLOT_INSTRUMENT] & SIGN_BIT)
        active_song = SONG_NONE;
    recompute_party_stats();
    restart_at((screen_mode_flags & MODE_DUNGEON) ? AT_DUNGEON_VIEW : AT_TOWN_REENTER);
}

/* 1df9 Attributes of all heroes; in a dungeon also the music of a new song */
void recompute_party_stats(void)
{
    int16_t i;

    for (i = 0; i < HERO_COUNT; i++)
        compute_effective_stats((HeroStatView *)&heroes[i]);
    if ((screen_mode_flags & MODE_DUNGEON) && active_song != playing_song)
        play_song_music(active_song);
}

/* 1e28 Tune of a song, silence for ffh */
void play_song_music(uint8_t song)
{
    playing_song = song;
    if (song == SONG_NONE)
        stop_all_sound();
    else
        play_music(song_tune_map[song & SONG_MASK]);
}

/* 1e41 */
void click_portrait_hero0(HeroRecord *hero)
{
    select_or_give_to_hero(0, hero);
}

/* 1e45 */
void click_portrait_hero1(HeroRecord *hero)
{
    select_or_give_to_hero(1, hero);
}

/* 1e49 */
void click_portrait_hero2(HeroRecord *hero)
{
    select_or_give_to_hero(2, hero);
}

/* 1e4d */
void click_portrait_hero3(HeroRecord *hero)
{
    select_or_give_to_hero(HERO_RUNEMASTER, hero);
}

/* 1e4f Selects a hero, or gives him the held item if he has a free slot. The mystic items vanish */
void select_or_give_to_hero(HeroIndex target_index, HeroRecord *hero)
{
    HeroRecord *receiver;
    uint8_t held = hero->held_index;
    Item item;
    int16_t slot;

    if (target_index == selected_hero)
        return;
    if (held & SIGN_BIT) {
        selected_hero = target_index;
        draw_inventory_header();
        refresh_inventory_contents();
        return;
    }
    receiver = get_hero_by_index(target_index);
    for (slot = INVENTORY_LAST; receiver->inventory[slot] != ITEM_NONE; slot--)
        if (slot == 0)
            return;
    item = hero->inventory[held];
    hero->inventory[held] = ITEM_NONE;
    if (!IS_MYSTIC_ITEM(item))
        receiver->inventory[slot] = item;
    hero->held_index = NOT_HELD;
    for (slot = EQUIP_SLOT_LAST; slot >= 0; slot--)
        if (hero->equipment[slot] == held) {
            hero->equipment[slot] = SLOT_NONE;
            if (hero->selected_slot == slot)
                hero->selected_slot = SLOT_NONE;
            return;
        }
}
