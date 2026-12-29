/* Orders of the player to the heroes (action bar, F keys, gather) and how a hero carries them out:
   push, take, look, open, shut, attack; doors with keys and containers. */
#include "leg.h"
#include "cell.h"

#define UNLISTED_KEY 0                                      /* no item opens the door */
#define IS_FIXTURE(occupancy) ((occupancy) >= OCC_FIXTURE && (occupancy) < OCC_FIXTURE_END)

/* 20fa Gather and fight: all heroes come to the active one and those with a weapon or a bare fist attack; ends a retreat */
void cmd_gather_and_attack(HeroRecord *hero)
{
    HeroRecord *member = heroes;
    uint8_t weapon;
    int16_t i;

    if (!ON_MAP(hero->cell)) return;
    highlight_action(ACTION_CALL_PARTY, hero);
    for (i = 0; i < HERO_COUNT; i++, member++) {
        if (member->cell.y & NOT_THERE) continue;
        if (ON_MAP(member->cell) && room_tiles[CELL_INDEX(member->cell)] >= TILE_FIRST_FLOOR) {
            member->target = hero->cell;
            member->path_steps_left = PATH_NOT_PLANNED;
        }
        member->order.action_mode &= ACT_CLASS;
        weapon = member->equipment[SLOT_WEAPON];
        if (weapon & SIGN_BIT || member->inventory[weapon] == ITEM_NONE || get_item_category(member->inventory[weapon]) == CATEGORY_WEAPON)
            member->order.action_mode |= ACT_ATTACK;
    }
    hero->delay++;
    room_state_flags &= ~(ROOM_UNTOUCHED | ROOM_PARTY_RETREATING);
}

/* 2160 */
void select_berserker(void)
{
    select_active_hero(HERO_BERSERKER);
}

/* 2165 */
void select_troubadour(void)
{
    select_active_hero(HERO_TROUBADOUR);
}

/* 216a */
void select_assassin(void)
{
    select_active_hero(HERO_ASSASSIN);
}

/* 216f */
void select_runemaster(void)
{
    select_active_hero(HERO_RUNEMASTER);
}

/* 2172 Not possible while the old or the new hero stands in an exit, or for a hero that is not in the room */
void select_active_hero(HeroIndex hero_index)
{
    HeroRecord *hero;

    last_scancode = KEY_NONE;
    if (selected_hero == hero_index) return;
    hero = get_active_hero();
    if (!(hero->cell.y & NOT_THERE) && TILE_AT(hero->cell) == TILE_EXIT_FIRST) return;
    hero = get_hero_by_index(hero_index);
    if (!ON_MAP(hero->cell) || TILE_AT(hero->cell) == TILE_EXIT_FIRST) return;
    set_active_hero_redraw(hero_index);
}

/* 21ba */
void set_active_hero_redraw(HeroIndex hero_index)
{
    draw_target_segment = work_buffer_segment;
    selected_hero = hero_index;
    restore_and_draw_party_panel();
    draw_quick_items();
    draw_action_bar();
    draw_target_segment = SEG_BACK_BUFFER;
    draw_status_strip();
}

/* 21e8 */
void order_push(HeroRecord *hero)
{
    toggle_hand_action(ACTION_PUSH, hero);
}

/* 21ee */
void order_take(HeroRecord *hero)
{
    toggle_hand_action(ACTION_TAKE, hero);
}

/* 21f4 */
void order_look(HeroRecord *hero)
{
    toggle_hand_action(ACTION_LOOK, hero);
}

/* 21fa */
void order_open(HeroRecord *hero)
{
    toggle_hand_action(ACTION_OPEN, hero);
}

/* 2200 */
void order_shut(HeroRecord *hero)
{
    toggle_hand_action(ACTION_SHUT, hero);
}

/* Orders of the active hero; the action bar shows them */
static void set_active_orders(ActionBits orders)
{
    Segment saved_target;

    get_active_hero()->order.action_mode = orders;
    saved_target = draw_target_segment;
    draw_target_segment = work_buffer_segment;
    draw_quick_items();
    draw_action_bar();
    draw_target_segment = saved_target;
}

/* Row of a list that the pointer is on, -1 none */
static int16_t pointed_row(uint16_t x, uint16_t x_end, uint16_t y, uint16_t rows)
{
    uint16_t pointer = pointer_x, row;

    if (pointer < x || pointer >= x_end) return -1;
    row = (uint16_t)(pointer_y - y) >> 3;
    return row < rows ? row : -1;
}

/* Row of the keys 1 to 0, -1 other keys */
static int16_t key_row(void)
{
    int16_t row = last_scancode - KEY_1;

    return row < MIXED_SPELL_SLOTS ? row : -1;
}

static void draw_known_songs(void)
{
    TextCursor cursor;
    Offset text_pos = SONG_TITLES_OFFSET;
    uint16_t width_left = SONG_WINDOW_WIDTH;
    uint8_t song;

    draw_ornate_window(SONG_WINDOW_X, SONG_WINDOW_Y, SONG_WINDOW_WIDTH, SONG_WINDOW_HEIGHT);
    print_control_string_set_ds(text_known_songs, 0);
    draw_spell_slot_number_range(-1, -1, SONG_NUMBERS_OFFSET, SONG_LAST_ROW_REV);
    text_colour = SONG_TITLE_COLOUR;
    for (song = 0; song < SONG_COUNT; song++, text_pos += TEXT_ROW_OFFSET) {
        if (!(songs_known & bit_masks_byte[song])) continue;
        cursor = print_word(SONG_TITLE_WORD + 2 * song, width_left, text_pos);
        cursor.text_pos = draw_char(BLANK, cursor.text_pos);
        cursor = print_word(SONG_TITLE_WORD + 2 * song + 1, cursor.width_left, cursor.text_pos);
        width_left = cursor.width_left;
    }
}

static int16_t wait_song_choice(void)
{
    int16_t row;
    ScanCode key;

    pointer_button_state &= ~POINTER_CLICK;
    do {
        last_scancode = KEY_NONE;
        do {
            row = pointed_row(SONG_LIST_X, SONG_LIST_X_END, SONG_LIST_Y, SONG_COUNT);
            draw_spell_slot_number_range(-1, row < 0 ? -1 : LAST_SLOT - row, SONG_NUMBERS_OFFSET, SONG_LAST_ROW_REV);
            present_screen();
            if (pointer_button_state & POINTER_CLICK) return row;
            key = last_scancode;
        } while (key == KEY_NONE);
    } while (key & SIGN_BIT);
    return key_row();
}

static int16_t wait_spell_choice(void)
{
    int16_t row;
    ScanCode key;

    pointer_button_state &= ~POINTER_CLICK;
    do {
        last_scancode = KEY_NONE;
        do {
            present_screen();
            row = pointed_row(CAST_LIST_X, CAST_LIST_X_END, CAST_LIST_Y, MIXED_SPELL_SLOTS);
            draw_spell_slot_numbers(-1, row < 0 ? -1 : LAST_SLOT - row);
            if (pointer_button_state & POINTER_CLICK) return row;
            key = last_scancode;
        } while (key == KEY_NONE);
    } while (key & SIGN_BIT);
    return key_row();
}

/* The Troubadour chooses a song; the same song again, or no instrument, means silence.
   Bug of the original: the keys 9 and 0 give the songs 8 and 9, looked up behind the table of 8 bits */
static void choose_song(HeroRecord *hero)
{
    int16_t song;
    uint8_t old_song;

    hero->order.action_mode |= ACT_CLASS;
    draw_action_bar();
    draw_known_songs();
    present_screen();
    song = wait_song_choice();
    hero->target = hero->cell;
    hero->path_steps_left = PATH_NOT_PLANNED;
    if (song < 0 || !(bit_masks_byte[song] & songs_known)) return;
    old_song = active_song;
    active_song = SONG_NONE;
    if (!(hero->equipment[SLOT_INSTRUMENT] & SIGN_BIT)) {
        active_song = hero->level << 3 | song;
        if (active_song == old_song) active_song = SONG_NONE;
    }
    recompute_party_stats();
    draw_status_strip();
}

static void toggle_rage(HeroRecord *hero)
{
    hero->flags |= FLAGS_RAGE;
    if (hero->order.action_mode & ACT_CLASS) hero->flags &= ~FLAGS_RAGE;
    hero->target = hero->cell;
    hero->path_steps_left = PATH_NOT_PLANNED;
    room_state_flags &= ~ROOM_UNTOUCHED;
}

/* The Runemaster casts a mixed spell. Returns 0 if he is not ready */
static bool8 choose_spell(HeroRecord *hero)
{
    int16_t slot;

    if (!(hero->flags & ACTOR_AIMING_SPELL && hero->delay == CAST_WAITING) && hero->delay >= CAST_DELAY_LIMIT) return false;
    hero->delay = 0;
    hero->order.action_mode |= ACT_CLASS;
    draw_action_bar();
    draw_spell_list_panel();
    slot = wait_spell_choice();
    hero = get_active_hero();
    hero->flags &= ~ACTOR_AIMING_SPELL;
    if (slot >= 0) cast_prepared_spell(hero, slot);
    return true;
}

/* 2206 Class button: hide, sing, rage or cast; not in an exit */
void order_class_ability(HeroRecord *hero)
{
    if (room_tiles[CELL_INDEX(hero->cell)] < TILE_FIRST_FLOOR) return;
    switch (hero->hero_class) {
    case CLASS_ASSASSIN:
        hero->flags ^= ACTOR_HIDDEN;
        break;
    case CLASS_TROUBADOUR:
        choose_song(hero);
        break;
    case CLASS_BERSERKER:
        toggle_rage(hero);
        break;
    default:
        if (!choose_spell(hero)) return;
    }
    hero = get_active_hero();
    pointer_button_state &= ~POINTER_CLICK;
    last_scancode = KEY_NONE;
    set_active_orders(hero->order.action_mode ^ ACT_CLASS);
}

/* Index of the fixture on the cell, -1 none */
static int16_t fixture_at(Cell cell)
{
    OccupancyCode occupancy = occupancy_map[CELL_INDEX(cell)];

    return IS_FIXTURE(occupancy) ? occupancy - OCC_FIXTURE : -1;
}

/* Things ahead lie on the far cell of furniture that covers two cells */
static uint8_t far_cell_ahead(Cell cell)
{
    int16_t fixture = fixture_at(cell);
    uint16_t index = CELL_INDEX(cell);

    if (fixture >= 0) {
        if (room_fixtures[fixture].gfx & GFX_FLIPPED) {
            if (occupancy_map[index + ROOM_SIZE] == (int16_t)(OCC_FIXTURE + fixture)) cell.y++;
        } else if (occupancy_map[index + 1] == (int16_t)(OCC_FIXTURE + fixture)) cell.x++;
    }
    return PACKED_XY(cell);
}

/* A hero has unlocked the door with a key: the key is used up, the door stays unlocked */
static void unlock_door(RoomObject *door, DoorLock lock, EquipSlot slot, HeroRecord *hero)
{
    TemplateObject *object;
    uint8_t place = hero->equipment[slot];
    int16_t i;

    door->gfx -= GFX_LOCKED_DELTA;
    door->gfx_other -= GFX_LOCKED_DELTA;
    lock.lock->key = KEY_USED;
    hero->equipment[slot] = SLOT_NONE;
    hero->inventory[place] = ITEM_NONE;
    if (hero->held_index == place) hero->held_index = NOT_HELD;
    hero->delay = UNLOCK_DELAY;
    play_sound_effect(door->gfx + SFX_UNLOCK_BIAS);
    if (current_room_id & ROOM_GENERATED) {
        lock.template_door->gfx -= GFX_LOCKED_DELTA;
        return;
    }
    object = room_templates[current_room_id & ROOM_TEMPLATE_MASK].objects;
    for (i = 0; i < OBJ_PER_TEMPLATE; i++, object++) {
        if (object->cell_xy == door->cell_xy) {
            object->gfx = door->gfx;
            break;
        }
    }
}

/* Needs the key in one of the hands. The hand that held it gets nothing to do: the order for the OTHER hand is added to orders */
static CommandResult open_locked_door(RoomObject *door, HeroRecord *hero, ActionBits far *orders)
{
    DoorLock lock;
    EquipSlot slot;
    uint8_t place;

    lock = get_door_key_item(door);
    for (slot = SLOT_OFFHAND; slot >= SLOT_WEAPON; slot--) {
        place = hero->equipment[slot];
        if (place & SIGN_BIT || hero->inventory[place] != lock.key_item) continue;
        unlock_door(door, lock, slot, hero);
        *orders |= bit_masks_byte[slot ^ 1];
        return COMMAND_RETRY;
    }
    text_background_colour = 0;
    if (lock.key_item == UNLISTED_KEY) print_message_line(msg_door_will_not_budge);
    else {
        append_item_name(lock.key_item, 5, msg_door_locked_with);
        print_message_line(msg_door_locked_with);
    }
    return COMMAND_DONE;
}

/* Starts the movement of the door, or turns it round */
static void move_door(RoomObject *door, uint8_t open_or_shut, HeroRecord *hero)
{
    uint8_t phase = door->state & DOOR_PHASE_MASK, rest = open_or_shut == FRAME_CAN_SHUT ? DOOR_PHASE_OPEN : 0;

    if (phase == rest) {
        door->state = door->state & ~DOOR_PHASE_MASK | phase + 1;
        hero->target = hero->cell;
        hero->path_steps_left = PATH_NOT_PLANNED;
        play_sound_effect(door->gfx_other + SFX_DOOR_BIAS);
    } else if (open_or_shut == FRAME_CAN_SHUT ? phase != 0 && phase < DOOR_PHASE_OPEN : phase > DOOR_PHASE_OPEN)
        door->state ^= DOOR_PHASE_MASK;
}

/* Body of open and shut: the door on the hero's cell, or ahead if the hero wants to go on; without a door the container ahead.
   orders are the pending orders of the hero; unlocking a door adds one */
static CommandResult open_or_shut(uint8_t open_or_shut, HeroRecord *hero, ActionBits far *orders)
{
    RoomObject *door;
    uint8_t own_xy = PACKED_XY(hero->cell), door_xy = own_xy, facing = hero->facing;
    bool8 at_door = PACKED_XY(hero->target) == own_xy, flipped;
    int16_t i;

    if (!at_door) door_xy += dir_packed_delta[facing];
    for (i = door_count, door = room_doors; i >= 0; i--, door++) if (door->cell_xy == door_xy) break;
    if (i < 0 || (door->gfx_other & GFX_TYPE_MASK) == (GFX_DOORWAY_FLIPPED & GFX_TYPE_MASK)) return operate_container_ahead(open_or_shut, hero);

    flipped = (door->gfx_other & GFX_FLIPPED) != 0;
    if (at_door) {
        if (facing == FACE_NORTH || facing == FACE_WEST || flipped != (facing & 1)) {
            if (facing == FACE_NORTH || facing == FACE_WEST) facing ^= 1;
            else facing = flipped ? FACE_EAST : FACE_SOUTH;
            hero->facing = facing;
            hero->sprite_frame = facing;
            return COMMAND_RETRY;
        }
    } else if (flipped != (facing & 1)) return operate_container_ahead(open_or_shut, hero);

    if ((door->gfx_other & GFX_TYPE_MASK) < GFX_LOCKED_DOOR) move_door(door, open_or_shut, hero);
    else if (open_or_shut == FRAME_CAN_OPEN) return open_locked_door(door, hero, orders);
    return operate_container_ahead(open_or_shut, hero);
}

/* hero_command_table */
static CommandResult run_command(handler routine, HeroRecord *hero, ActionBits far *orders)
{
    switch (routine) {
    case H_DO_PUSH: return do_push(hero);
    case H_DO_TAKE: return do_take(hero);
    case H_DO_LOOK: return do_look(hero);
    case H_DO_OPEN: return open_or_shut(FRAME_CAN_OPEN, hero, orders);
    case H_DO_SHUT: return open_or_shut(FRAME_CAN_SHUT, hero, orders);
    default: return do_attack_nearest(hero);
    }
}

/* 33f3 The hero stands on its target: shut, open, look, take, push (in this order, one per frame), else attack if the hand holds no
   other thing than a weapon. In a rage the Berserker always attacks */
void run_pending_hero_command(HeroRecord *hero)
{
    ActionBits orders = hero->order.action_mode;
    CommandResult result;
    uint8_t weapon;
    int16_t action;

    if (hero->hero_class != CLASS_BERSERKER && hero->hero_class != CLASS_ASSASSIN) orders &= ~ACT_CLASS;
    for (action = ACTION_SHUT; action >= 0; action--) if (orders & bit_masks_byte[action]) break;
    if (action < 0) {
        orders &= ACT_CLASS | ACT_ATTACK;
        if (orders & ACT_ATTACK) {
            action = ACTION_CLASS;                          /* entry 5 of the table is the attack */
            weapon = hero->equipment[SLOT_WEAPON];
            if (!(weapon & SIGN_BIT) && hero->inventory[weapon] != ITEM_NONE && get_item_category(hero->inventory[weapon]) != CATEGORY_WEAPON) {
                action = -1;
                orders &= ~ACT_ATTACK;
                hero->flags &= ~ACTOR_BERSERK;
                if (hero->hero_class == CLASS_BERSERKER) orders &= ~ACT_CLASS;
            }
        } else if (hero->flags & ACTOR_BERSERK) {
            action = ACTION_CLASS;
            orders |= ACT_ATTACK;
        }
    }
    if (action >= 0) {
        result = run_command(hero_command_table[action], hero, &orders);
        if (result == COMMAND_DONE) orders &= ~bit_masks_word[action];
        else if (result & SIGN_BIT) {
            orders = ACT_NONE;
            hero->flags &= ACTOR_REGENERATION | ACTOR_ANTIMAGE;
        }
    }
    if (hero->order.action_mode == orders) return;
    if (LOW(current_actor_index) == selected_hero) set_active_orders(orders);
    else hero->order.action_mode = orders;
}

/* 3492 Order 0: moves a lever or button on the north or west wall and fires its trigger */
CommandResult do_push(HeroRecord *hero)
{
    CellAhead ahead;
    RoomObject *fixture;
    int16_t number;
    uint8_t gfx;

    if (hero->facing != FACE_NORTH && hero->facing != FACE_WEST) return COMMAND_DONE;
    ahead = get_cell_ahead((Actor *)hero);
    if (!ahead.inside) return COMMAND_DONE;
    number = fixture_at(ahead.cell);
    if (number < 0) return COMMAND_DONE;
    fixture = &room_fixtures[number];
    gfx = fixture->gfx & GFX_TYPE_MASK;
    if (((fixture->gfx & GFX_FLIPPED) != 0) != (hero->facing & 1) || gfx < GFX_LEVER || gfx >= GFX_LEVER_END) return COMMAND_DONE;
    fixture->gfx ^= 1;
    play_sound_effect(gfx < GFX_BUTTON ? SFX_LEVER : SFX_BUTTON);
    fire_cell_trigger(fixture->cell_xy, ahead.cell.x, ahead.cell.y, (Actor *)hero);
    return COMMAND_DONE;
}

/* 34ea Order 1: one thing from the cell of the hero, else from the cell ahead (opens a container first).
   After the last gold on a cell the hero goes on to other gold in the room */
CommandResult do_take(HeroRecord *hero)
{
    PickupResult pickup;
    CellAhead ahead;
    FloorItemSearch gold;
    uint8_t cell_xy = PACKED_XY(hero->cell);
    uint16_t amount;

    text_colour = 2;
    text_background_colour = 0;
    if (!floor_find_pile(cell_xy).found) {
        operate_container_ahead(FRAME_CAN_OPEN, hero);
        ahead = get_cell_ahead((Actor *)hero);
        if (!ahead.inside) return show_hero_message(msg_hero_sees_nothing_there);
        cell_xy = far_cell_ahead(ahead.cell);
    }
    pickup = pick_up_floor_item(cell_xy, hero);
    if (pickup & SIGN_BIT) return show_hero_message(msg_hero_cannot_carry_more);
    if (pickup != PICKUP_TAKEN) return show_hero_message(msg_hero_sees_nothing_there);

    hero->delay = TAKE_DELAY;
    if (last_item_taken == ITEM_GOLD) {
        amount = roll_n_plus_one_d8(4 * (monster_level + 1 + dungeon_level));
        amount += random_byte() & GOLD_RANDOM_MASK;
        hero->gold_lo += amount;
        if (hero->gold_lo < amount) hero->gold_hi++;
    }
    append_item_name(last_item_taken, 2, msg_hero_takes_item);
    show_hero_message(msg_hero_takes_item);
    draw_floor_cell(cell_xy & CELL_LOW_NIBBLE, cell_xy >> 4);
    draw_floor_items();
    if (floor_find_pile(cell_xy).found) return COMMAND_RETRY;
    if (last_item_taken != ITEM_GOLD) return COMMAND_DONE;
    gold = floor_record_find_item(ITEM_GOLD, ITEM_GOLD_BAG_END, floor_items_size, floor_items_db);
    if (gold.not_found) return COMMAND_DONE;
    hero->target.x = gold.cell_xy >> 4;
    hero->target.y = gold.cell_xy & CELL_LOW_NIBBLE;
    hero->delay = TAKE_NEXT_GOLD_DELAY;
    return COMMAND_RETRY;
}

/* 35fe The first word of the message becomes the name of the hero */
CommandResult show_hero_message(uint8_t *message)
{
    message[0] = LOW(current_actor_index) * 2 + HERO_NAME_WORD;
    print_message_line(message);
    return COMMAND_DONE;
}

/* 360d */
CommandResult say_hero_finds_treasure(void)
{
    return show_hero_message(msg_hero_finds_treasure);
}

/* Text of the plaque on the cell, 0 none */
static TextWindow *find_inscription(Cell cell)
{
    Inscription *entry;
    Offset offset;

    for (entry = room_inscriptions; !(entry->level & SIGN_BIT); entry++) {
        if (entry->level == LOW(dungeon_level) && entry->room == LOW(current_room_id) && entry->cell_xy == PACKED_XY(cell)) {
            offset = inscription_offsets[entry->text_index];
            return (TextWindow *)((uint8_t *)inscription_offsets + SWAP(offset));
        }
    }
    return 0;
}

/* 3612 Order 2: reads a plaque, else tells about treasure on the own cell or ahead, or who stands there */
CommandResult do_look(HeroRecord *hero)
{
    CellAhead ahead;
    TextWindow *text;
    OccupancyCode occupancy;
    uint16_t row;
    uint8_t gfx, cell_xy;

    ahead = get_cell_ahead((Actor *)hero);
    row = ahead.cell.y * ROOM_SIZE;                         /* the cell may lie outside the room */
    occupancy = occupancy_map[WORD(HIGH(row), row + ahead.cell.x)];
    if (IS_FIXTURE(occupancy)) {
        gfx = room_fixtures[occupancy - OCC_FIXTURE].gfx_other & GFX_TYPE_MASK;
        if (gfx >= GFX_PLAQUE && gfx < GFX_LEVER) {
            text = find_inscription(ahead.cell);
            if (text) return show_inscription(text, hero);
        }
    }
    text_colour = video_type == VIDEO_CGA ? COLOUR_LOOK_CGA : COLOUR_LOOK;
    text_background_colour = 0;
    if (floor_find_pile(PACKED_XY(hero->cell)).found) return say_hero_finds_treasure();
    if (!ahead.inside) return show_hero_message(msg_hero_finds_no_treasure);
    cell_xy = far_cell_ahead(ahead.cell);
    if (floor_find_pile(cell_xy).found) return say_hero_finds_treasure();
    occupancy = occupancy_map[(cell_xy & CELL_LOW_NIBBLE) * ROOM_SIZE + (cell_xy >> 4)];
    if (occupancy < OCC_ACTOR || occupancy == OCC_NOTHING) return show_hero_message(msg_hero_finds_no_treasure);
    occupancy -= OCC_ACTOR;
    msg_hero_sees_actor[2] = IS_MONSTER(occupancy) ? WORD_MONSTERS : occupancy * 2 + HERO_NAME_WORD;
    return show_hero_message(msg_hero_sees_actor);
}

/* 3742 Order 3. run_pending_hero_command calls the body itself, because of the order that unlocking a door adds */
CommandResult do_open(HeroRecord *hero)
{
    ActionBits orders;

    return open_or_shut(FRAME_CAN_OPEN, hero, &orders);
}

/* 3746 Order 4 */
CommandResult do_shut(HeroRecord *hero)
{
    ActionBits orders;

    return open_or_shut(FRAME_CAN_SHUT, hero, &orders);
}

/* 38de Opens or shuts the container ahead: the open picture comes behind the shut one */
CommandResult operate_container_ahead(uint8_t open_or_shut, HeroRecord *hero)
{
    CellAhead ahead;
    RoomObject *fixture;
    int16_t number;
    int8_t step = open_or_shut == FRAME_CAN_OPEN ? 1 : -1;

    ahead = get_cell_ahead((Actor *)hero);
    if (!ahead.inside) return COMMAND_DONE;
    number = fixture_at(ahead.cell);
    if (number < 0) return COMMAND_DONE;
    fixture = &room_fixtures[number];
    if (object_frames[fixture->gfx_other & GFX_TYPE_MASK].flags & open_or_shut) {
        fixture->gfx += step;
        fixture->gfx_other += step;
        play_sound_effect(SFX_CONTAINER);
    }
    return COMMAND_DONE;
}

/* 392c Order 5: goes to the nearest enemy; without one all orders end */
CommandResult do_attack_nearest(HeroRecord *hero)
{
    return target_nearest_enemy_monster((Actor *)hero) ? COMMAND_CANCEL_ALL : COMMAND_RETRY;
}

/* 39c5 The cell in front of the actor */
CellAhead get_cell_ahead(Actor *actor)
{
    CellAhead ahead;

    ahead.facing = actor->facing;
    ahead.cell.x = actor->cell.x + dir_dx[ahead.facing];
    ahead.cell.y = actor->cell.y + dir_dy[ahead.facing];
    ahead.inside = ahead.cell.x < ROOM_SIZE && ahead.cell.y < ROOM_SIZE;
    return ahead;
}

/* 3a9d The key for a locked door, 0 if nothing opens it. The doors of a generated room are recorded in the fixed room behind them */
DoorLock get_door_key_item(RoomObject *door)
{
    DoorLock result;
    LockSearch search;
    AdjoiningDoor adjoining;
    uint8_t level_code = LOW(dungeon_index << 4 | dungeon_level);

    result.template_door = 0;
    if (current_room_id & ROOM_GENERATED) {
        adjoining = find_adjoining_door_record(door);
        result.template_door = adjoining.object;
        if (adjoining.not_found) {
            result.key_item = UNLISTED_KEY;
            result.lock = (LockedDoor *)adjoining.object;
            return result;
        }
        search = find_locked_door_entry(level_code, adjoining.template_no, adjoining.object->cell_xy);
    } else search = find_locked_door_entry(level_code, current_room_id & ROOM_TEMPLATE_MASK, door->cell_xy);
    result.key_item = search.key_item;
    result.lock = search.lock;
    return result;
}

/* 3aca */
LockSearch find_locked_door_entry(uint8_t level_code, uint8_t room, uint8_t cell_xy)
{
    LockSearch result;
    LockedDoor *lock;

    result.key_item = UNLISTED_KEY;
    for (lock = locked_door_table; !(lock->room & SIGN_BIT); lock++) {
        if (lock->dungeon_level != level_code || lock->room != room || lock->cell_xy != cell_xy) continue;
        if (lock->key < KEY_UNOPENABLE) result.key_item = lock->key + KEY_ITEM_BASE_MINUS_1 + 1;
        break;
    }
    result.lock = lock;
    return result;
}
