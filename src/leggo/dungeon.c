/* The dungeon and battle screen: main loop, keyboard and mouse orders, walking by mouse, use of equipped items,
   entering and leaving */
#include "leg.h"

/* Inner entries of cast_prepared_spell: in casting.c */
void release_prepared_spell(HeroRecord *hero, uint8_t spell_slot, uint16_t target_cell);
void cast_with_given_power(HeroRecord *hero, uint8_t spell_slot, uint8_t power, uint16_t target_cell);

#define CELL_NUMBER(cell) ((cell).y * ROOM_SIZE + (cell).x)
#define PACKED_CELL(cell) ((uint8_t)((cell).x << 4 | (cell).y))

/* 6348 Switches one order of the active hero on or off (based on the orders of hero) and shows it */
static void toggle_order(ActionIndex action, HeroRecord *hero)
{
    ActionBits orders = hero->order.action_mode ^ bit_masks_word[action];
    Segment old_target = draw_target_segment;

    get_active_hero()->order.action_mode = orders;
    draw_target_segment = work_buffer_segment;
    draw_quick_items();
    draw_action_bar();
    draw_target_segment = old_target;
}

/* 13a0 Enters a dungeon or a battle: graphics, music, first room; the main loop follows */
void run_dungeon(void)
{
    load_dungeon_fixture_gfx();
    load_dungeon_tile_gfx();
    last_scancode = KEY_NONE;
    pointer_button_state &= (uint8_t)~POINTER_CLICK;
    stop_all_sound();
    load_dungeon_music();
    init_dungeon_session();
    draw_dungeon_hud();
    enter_room();
    draw_room_floor();
    draw_floor_items();
    restart_at(AT_DUNGEON_FRAME);
}

static void run_dungeon_command(handler command, HeroRecord *hero)
{
    switch (command) {
    case H_CLICK_ROOM_VIEW:         click_room_view(hero); break;
    case H_SHOW_DUNGEON_MAP:        show_dungeon_map(); break;
    case H_RUN_INVENTORY_SCREEN:    run_inventory_screen(); break;
    case H_ORDER_PARTY_RETREAT:     order_party_retreat(hero); break;
    case H_USE_OFFHAND_ITEM:        use_offhand_item(hero); break;
    case H_USE_WEAPON_ITEM:         use_weapon_item(hero); break;
    case H_USE_EQUIPPED_MAGIC_ITEM: use_equipped_magic_item(hero); break;
    case H_CMD_GATHER_AND_ATTACK:   cmd_gather_and_attack(hero); break;
    case H_SELECT_BERSERKER:        select_berserker(); break;
    case H_SELECT_TROUBADOUR:       select_troubadour(); break;
    case H_SELECT_ASSASSIN:         select_assassin(); break;
    case H_SELECT_RUNEMASTER:       select_runemaster(); break;
    case H_ORDER_PUSH:              order_push(hero); break;
    case H_ORDER_TAKE:              order_take(hero); break;
    case H_ORDER_LOOK:              order_look(hero); break;
    case H_ORDER_OPEN:              order_open(hero); break;
    case H_ORDER_SHUT:              order_shut(hero); break;
    case H_ORDER_CLASS_ABILITY:     order_class_ability(hero); break;
    case H_UNUSED_KEY_COMMAND:      unused_key_command(); break;
    }
}

/* Rest of the frame time: mouse and keys, if the active hero is in the room and alive */
static void handle_dungeon_input(void)
{
    HeroRecord *hero;
    HotAreaHit hit;

    do {
        hero = get_active_hero();
        if (!((hero->cell.x | hero->cell.y) & NOT_THERE)) {
            if (pointer_button_state & POINTER_CLICK) {
                hit = hit_test_rects(DUNGEON_AREAS_BYTES / 2 - 1, dungeon_hot_areas);
                if (!hit.none) {
                    run_dungeon_command(dungeon_click_handlers[hit.index], hero);
                    hero = get_active_hero();
                }
                pointer_button_state &= (uint8_t)~POINTER_CLICK;
            }
            check_quit_key();
            handle_dungeon_key(hero);
        }
    } while (tick_countdown != 0);
}

/* 13c7 Main loop of dungeons and battles: picture, actions of all figures, input. Never returns */
void dungeon_frame_loop(void)
{
    for (;;) {
        if (game_over_countdown != 0 && --game_over_countdown == 0)
            party_defeated();
        tick_countdown = FRAME_TICKS;
        frame_counter++;
        animate_corner_mascot();
        build_room_draw_list();
        build_draw_list();
        animate_room_objects();
        draw_room();
        draw_damage_popups();
        animate_retreat_icon();
        present_screen();
        regenerate_hero_hp();
        update_continuous_spells();
        advance_burst_effects();
        update_missile_spells();
        spawn_reinforcements();
        update_all_heroes();
        update_all_monsters();
        current_actor_index = selected_hero & 3;
        handle_dungeon_input();
    }
}

/* 14be Keys 1 to 0 make the Runemaster cast a prepared spell. While he is busy the key stays in last_scancode */
static void cast_spell_by_key(uint8_t key)
{
    HeroRecord *hero = get_active_hero();

    if (hero->hero_class != CLASS_RUNEMASTER) {
        hero = &heroes[HERO_RUNEMASTER];
        if ((hero->cell.x | hero->cell.y) & NOT_THERE) {
            last_scancode = KEY_NONE;
            return;
        }
        set_active_hero_redraw(HERO_RUNEMASTER);
    }
    if (!(hero->flags & ACTOR_AIMING_SPELL) && hero->delay != 0)
        return;
    last_scancode = KEY_NONE;
    cast_prepared_spell(hero, key - KEY_1);
    toggle_order(ACTION_CLASS, hero);
}

/* 14f3 The minus key of the keypad stops the game until another key; plus leaves the key in last_scancode */
static void pause_game(void)
{
    ScanCode key;

    do {
        last_scancode = KEY_NONE;
        do
            key = last_scancode;
        while (key == KEY_NONE);
    } while (key == KEY_KP_MINUS);
    if (key != KEY_KP_PLUS)
        last_scancode = KEY_NONE;
}

/* 1466 Esc retreat, Enter gather, F1-F4 choose a hero, F5-F9 orders, F10 or space class ability, 1-0 spells, - pause */
void handle_dungeon_key(HeroRecord *hero)
{
    uint8_t key = last_scancode;
    uint8_t command;

    if (key == KEY_SPACE)
        key = KEY_F10;
    if (key == KEY_KP_MINUS) {
        pause_game();
        return;
    }
    if (key >= KEY_1 && key <= KEY_0) {
        cast_spell_by_key(key);
        return;
    }
    if (key == KEY_ENTER)
        command = 0;
    else if (key == KEY_ESC)
        command = 1;
    else if (key < KEY_F1 || (key & SIGN_BIT))
        command = DUNGEON_KEY_COUNT;
    else {
        command = key - KEY_F1;
        if (command < FUNCTION_KEY_HEROES) {
            select_active_hero(command);
            command = DUNGEON_KEY_COUNT;
        }
    }
    if (command < DUNGEON_KEY_COUNT) {
        run_dungeon_command(dungeon_key_handlers[command], hero);
        pointer_button_state &= (uint8_t)~POINTER_CLICK;
    }
    last_scancode = KEY_NONE;
}

/* 14bd Entries 2 and 3 of dungeon_key_handlers; no key leads there */
void unused_key_command(void)
{
}

/* 150b The party is dead or the kingdom has fallen: only load or quit. Never returns */
void party_defeated(void)
{
    show_window_wait_input((TextWindow *)msg_party_defeated);
    do {
        game_over_countdown = FORCED_DISK_MENU;
        run_disk_menu();
    } while (game_over_countdown & SIGN_BIT);
    restart_at(AT_INVENTORY);
}

/* 1610 The hero walks to the cell. An exit is the target of the whole party, unless it is a door and open or shut is ordered */
static void set_walk_target(HeroRecord *hero, Cell goal)
{
    uint8_t tile;
    int16_t i;

    hero->target = goal;
    room_state_flags &= (uint8_t)~ROOM_UNTOUCHED;
    tile = room_tiles[CELL_NUMBER(goal)];
    if (tile == 0 || tile >= TILE_FIRST_FLOOR)
        return;
    if (hero->order.action_mode & ACTION_BITS_OPEN_SHUT) {
        if (door_count & SIGN_BIT_WORD)
            return;
        for (i = 0; (uint16_t)i <= door_count; i++)
            if (room_doors[i].cell_xy == PACKED_CELL(goal))
                return;
    }
    for (i = 0; i < HERO_COUNT; i++) {
        heroes[i].target = goal;
        heroes[i].path_steps_left = PATH_NOT_PLANNED;
    }
}

/* 1675 Armed teleport to a free cell that could also be reached on foot (or to any with the cheat) */
static void teleport_to_cell(HeroRecord *hero, Cell goal)
{
    PathResult path;
    int16_t cell_number;

    path = find_path_through_actors(goal, goal.y, (Actor *)hero);
    hero->path_steps_left = PATH_NOT_PLANNED;
    if (!path.found && !(hero->misc_flags & MISC_INVULNERABLE))
        return;
    hero->flags &= (uint8_t)~ACTOR_TELEPORT;
    if (!(hero->delay & SIGN_BIT))
        hero->delay++;
    occupancy_map[CELL_NUMBER(goal)] = selected_hero | OCC_ACTOR;
    cell_number = CELL_NUMBER(hero->cell);
    occupancy_map[cell_number] = tile_to_occupancy(room_tiles[cell_number]);
    hero->cell = goal;
    hero->target = goal;
    add_tile_effect(PACKED_CELL(goal), EFFECT_KIND_TELEPORT);
}

/* Cell in front of a piece of furniture; the cell itself if that one is blocked */
static Cell cell_beside_fixture(Cell cell, OccupancyCode fixture)
{
    Cell beside = cell;
    uint8_t occupancy;

    if (room_fixtures[fixture - OCC_FIXTURE].gfx_other & GFX_FLIPPED)
        beside.x++;
    else
        beside.y++;
    occupancy = occupancy_map[CELL_NUMBER(beside)];
    return occupancy != OCC_FREE && occupancy < OCC_ACTOR ? cell : beside;
}

/* 152a Click on a cell of the room: target of the aimed spell, of the armed teleport or of a walk */
void click_room_view(HeroRecord *hero)
{
    int16_t x, y;
    uint16_t column, row;
    Cell goal, walk_goal;
    uint8_t old_flags, old_steps, axis_order;
    OccupancyCode occupancy;
    bool8 on_fixture = false;
    PathResult path;

    x = pointer_x;
    y = pointer_y;
    x -= ROOM_ORIGIN_X + ROOM_CLICK_X_HALF_TILE;
    y = (y - ROOM_ORIGIN_Y) * 2;
    column = (int16_t)(y + x) >> 5;
    row = (int16_t)(y - x) >> 5;
    if (column >= ROOM_SIZE || row >= ROOM_SIZE)
        return;
    goal.x = column;
    goal.y = row;

    old_flags = hero->flags;
    hero->flags &= (uint8_t)~ACTOR_AIMING_SPELL;
    if (old_flags & ACTOR_AIMING_SPELL) {
        if (hero->queued_spell & SIGN_BIT)
            cast_with_given_power(hero, hero->queued_spell, hero->queued_power, WORD(goal.y, goal.x));
        else
            release_prepared_spell(hero, hero->queued_spell, WORD(goal.y, goal.x));
        return;
    }
    occupancy = occupancy_map[CELL_NUMBER(goal)];
    if (occupancy == OCC_FREE && (hero->flags & ACTOR_TELEPORT)) {
        teleport_to_cell(hero, goal);
        return;
    }
    old_steps = hero->path_steps_left;
    walk_goal = goal;
    if (occupancy >= OCC_FIXTURE && occupancy < OCC_FIXTURE_END) {
        on_fixture = true;
        walk_goal = cell_beside_fixture(goal, occupancy);
    }
    hero->path_steps_left = PATH_NOT_PLANNED;
    if (hero->cell.x != walk_goal.x || hero->cell.y != walk_goal.y) {
        axis_order = random_byte();
        path = find_path_through_actors(walk_goal, axis_order, (Actor *)hero);
        if (path.status != PATH_FOUND) {
            hero->path_steps_left = old_steps;
            if (!on_fixture)
                return;
            hero->path_steps_left = PATH_NOT_PLANNED;
        }
    }
    set_walk_target(hero, goal);
}

/* Slot for the corpse of a hero: free slot of the active hero, any free slot, any thing that is not needed for the quest,
   and last the slot with the number of the dead hero */
static Item *find_corpse_place(uint16_t dead_hero)
{
    HeroRecord *hero = get_active_hero();
    PartyItemPlace place;
    int16_t i, slot;

    for (slot = INVENTORY_LAST; slot >= 0; slot--)
        if (hero->inventory[slot] == ITEM_NONE)
            return &hero->inventory[slot];
    place = find_party_item(ITEM_NONE);
    if (!place.missing)
        return &place.hero->inventory[place.slot];
    for (i = 0; i < HERO_COUNT; i++)
        for (slot = INVENTORY_LAST; slot >= 0; slot--)
            if (heroes[i].inventory[slot] < QUEST_ITEM_KEY_FIRST || heroes[i].inventory[slot] >= QUEST_ITEM_END)
                return &heroes[i].inventory[slot];
    return &get_active_hero()->inventory[dead_hero];
}

/* 1742 End of a dungeon or battle. The living heroes recover; the corpses left on a battlefield come back into the
   baggage. Never returns */
void leave_dungeon(void)
{
    int16_t i;
    FieldBattle battle;
    uint8_t dead_heroes;

    require_world_disk();
    active_song = SONG_NONE;
    screen_mode_flags = MODE_LEFT_DUNGEON;
    dismiss_all_monsters();
    clear_missile_spells();
    clear_area_spells();
    for (i = 0; i < HERO_COUNT; i++)
        if (!(heroes[i].cell.y & NOT_THERE))
            heroes[i].hp = heroes[i].hp_max;
    if ((field_battle_flag & FIELD_POPULATED) && dead_heroes_mask != 0) {
        dead_heroes = dead_heroes_mask;
        for (i = HERO_COUNT - 1; i >= 0; i--)
            if ((bit_masks_byte[i] & dead_heroes) && find_party_item(CORPSE_FIRST + i).missing)
                *find_corpse_place(i) = CORPSE_FIRST + i;
    }
    load_overland_graphics();
    battle = field_battle_flag;
    field_battle_flag = FIELD_NEW;
    pointer_button_state &= (uint8_t)~POINTER_CLICK;
    last_scancode = KEY_NONE;
    if (battle & FIELD_POPULATED)
        after_field_battle();
    else {
        save_dungeon_level();
        restart_at(AT_TOWN_AFTER_DUNGEON);
    }
}

/* 1eac Every hero in the room runs to the cell where the party came in; not from an exit. Original bug: only the hero who
   gives the order forgets his old path */
void order_party_retreat(HeroRecord *hero)
{
    int16_t i;

    if (room_tiles[CELL_NUMBER(hero->cell)] < TILE_FIRST_FLOOR)
        return;
    for (i = 0; i < HERO_COUNT; i++)
        if (!(heroes[i].cell.x & NOT_THERE)) {
            hero->path_steps_left = PATH_NOT_PLANNED;
            heroes[i].target = room_entry_cell;
        }
    room_state_flags |= ROOM_PARTY_RETREATING;
}

/* 1ede */
void use_offhand_item(HeroRecord *hero)
{
    use_equipped_item(hero, SLOT_OFFHAND, ACTION_USE_OFFHAND);
}

/* 1ee7 Magic of the weapon; without an aimed spell the hero stops and attacks */
void use_weapon_item(HeroRecord *hero)
{
    room_state_flags &= (uint8_t)~ROOM_UNTOUCHED;
    use_equipped_item(hero, SLOT_WEAPON, ACTION_ATTACK);
    if (hero->flags & ACTOR_AIMING_SPELL)
        return;
    hero->target = hero->cell;
    hero->path_steps_left = PATH_NOT_PLANNED;
    toggle_order(ACTION_ATTACK, hero);
}

/* 1f0b The item shown as quick item; the Mixing Bowl of the Runemaster opens the spell mixing screen */
void use_equipped_magic_item(HeroRecord *hero)
{
    if (hero->selected_slot & SIGN_BIT)
        return;
    if (hero->hero_class != CLASS_RUNEMASTER || hero->selected_slot != SLOT_INSTRUMENT) {
        use_equipped_item(hero, hero->selected_slot, ACTION_USE_ITEM);
        return;
    }
    screen_mode_flags |= MODE_SPELL_MIXING;
    run_spell_mixing_screen();
    clear_back_buffer();
    present_full_screen();
    load_dungeon_fixture_gfx();
    set_game_palette();
    restart_at(AT_DUNGEON_VIEW);
}

/* 1f3c Back to the dungeon after another screen: draws the room again; the main loop follows */
void resume_dungeon_view(void)
{
    screen_mode_flags &= (uint8_t)~(MODE_SPELL_MIXING | MODE_INVENTORY | MODE_LEFT_DUNGEON);
    draw_dungeon_hud();
    draw_room_floor();
    draw_floor_items();
    ambient_anim_sequence = IDLE_SCRIPT_START;
    ambient_anim_frame = 1;
    animate_corner_mascot();
    draw_room();
    pointer_button_state &= (uint8_t)~POINTER_CLICK;
    last_scancode = KEY_NONE;
    dungeon_frame_loop();
}
