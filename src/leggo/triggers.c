/* LEGGO: cell triggers of the fixed rooms, one function per trigger type.
   A trigger acts on room templates, doors, fixtures, the level map or other triggers, often in a room far away. */
#include "leg.h"

/* Room cell of a packed position (x<<4)+y */
static Cell unpack_cell(uint8_t cell_xy)
{
    Cell cell;

    cell.x = cell_xy >> 4;
    cell.y = cell_xy & CELL_LOW_NIBBLE;
    return cell;
}

/* Index y*10+x of a packed position in room_tiles and occupancy_map */
static uint8_t packed_cell_index(uint8_t cell_xy)
{
    return (uint8_t)((cell_xy & CELL_LOW_NIBBLE) * ROOM_SIZE + (cell_xy >> 4));
}

/* The square of a room (x<<4)+y as index y*16+x of level_room_map */
static uint8_t room_map_index(uint8_t room_xy)
{
    return (uint8_t)(room_xy << 4 | room_xy >> 4);
}

/* Copies a changed template into the current room and draws the floor again */
static void show_template_tiles(RoomTemplate *template_room)
{
    uint16_t *source = (uint16_t *)template_room->tiles, *dest = (uint16_t *)room_tiles;
    int16_t count;

    for (count = ROOM_CELL_WORDS; count != 0; count--)
        *dest++ = *source++;
    shape_wall_tiles();
    draw_room_floor();
    draw_floor_items();
}

/* Type 0: args level, room, cell. The door loses its lock; on the same level it starts opening.
   Original bug: only the level is compared, so a door on the same cell of another room of this level reacts too. */
static void trigger_unlock_door(RoomTrigger *trigger)
{
    uint8_t room = trigger->args[1], cell_xy = trigger->args[2];
    LockSearch search;
    TemplateSearch in_template;
    ObjectSearch live;

    search = find_locked_door_entry(trigger->args[0], room, cell_xy);
    if (search.lock->dungeon_level == LOCK_TABLE_END)
        return;
    search.lock->key = KEY_USED;
    in_template = find_template_object(cell_xy, room);
    if (in_template.found && (in_template.object->gfx & GFX_TYPE_MASK) >= GFX_LOCKED_DOOR)
        in_template.object->gfx = (in_template.object->gfx & GFX_FLIPPED) + 1;
    if (trigger->dungeon_level != trigger->args[0])
        return;
    live = find_live_door(cell_xy);
    if (live.found && (live.object->gfx_other & GFX_TYPE_MASK) >= GFX_LOCKED_DOOR) {
        live.object->gfx -= GFX_LOCKED_DELTA;
        live.object->gfx_other -= GFX_LOCKED_DELTA;
        live.object->state = 1;             /* opening */
    }
}

/* Type 1: args level, room, cell, key. The door gets a lock; on the same level it starts closing (same bug as type 0) */
static void trigger_lock_door(RoomTrigger *trigger)
{
    uint8_t room = trigger->args[1], cell_xy = trigger->args[2], gfx;
    LockSearch search;
    TemplateSearch in_template;
    ObjectSearch live;

    search = find_locked_door_entry(trigger->args[0], room, cell_xy);
    if (search.lock->dungeon_level == LOCK_TABLE_END)
        return;
    search.lock->key = trigger->args[3];
    in_template = find_template_object(cell_xy, room);
    if (in_template.found) {
        gfx = in_template.object->gfx & GFX_TYPE_MASK;
        if (gfx < GFX_LOCKED_DOOR) {
            if (gfx == 1)                   /* an open doorway gets a plain door */
                gfx = 3;
            in_template.object->gfx = (uint8_t)((in_template.object->gfx & GFX_FLIPPED) + gfx + GFX_LOCKED_DELTA);
        }
    }
    if (trigger->dungeon_level != trigger->args[0])
        return;
    live = find_live_door(cell_xy);
    if (!live.found)
        return;
    gfx = live.object->gfx_other & GFX_TYPE_MASK;
    if (gfx >= GFX_LOCKED_DOOR)
        return;
    if (gfx == 1)
        gfx = 3;
    gfx = (uint8_t)(gfx + GFX_LOCKED_DELTA) | (live.object->gfx_other & GFX_FLIPPED);
    live.object->gfx_other = gfx;
    live.object->gfx = gfx;
    live.object->state = 9;                 /* closing */
}

/* Type 2: args room, cell. The fixture vanishes and its cell becomes free (only one cell, also for furniture of two) */
static void trigger_remove_fixture(RoomTrigger *trigger)
{
    uint8_t cell_xy = trigger->args[1];
    TemplateSearch in_template;
    ObjectSearch live;

    in_template = find_template_object(cell_xy, trigger->args[0]);
    if (!in_template.found)
        return;
    in_template.object->gfx = 0;
    if (trigger->args[0] != trigger->room)
        return;
    live = find_live_fixture(cell_xy);
    if (!live.found)
        return;
    live.object->gfx = 0;
    live.object->gfx_other = 0;
    occupancy_map[packed_cell_index(cell_xy)] = OCC_FREE;
}

/* Type 3: args room, cell, type. Changes a fixture or adds one, unless an actor stands there.
   Original bug: when the fixture existed and an actor covers its cell, the last fixture of the room is dropped. */
static void trigger_place_fixture(RoomTrigger *trigger)
{
    uint8_t cell_xy = trigger->args[1], index;
    TemplateSearch in_template;
    TemplateObject *object;
    ObjectSearch live;
    RoomObject *fixture;
    int16_t count;

    in_template = find_template_object(cell_xy, trigger->args[0]);
    object = in_template.object;
    if (!in_template.found) {               /* first empty place of the template */
        object -= OBJ_PER_TEMPLATE;
        for (count = OBJ_PER_TEMPLATE; *(uint16_t *)object != 0; object++)
            if (--count == 0)
                return;
        object->cell_xy = cell_xy;
    }
    object->gfx = trigger->args[2];
    if (trigger->room != trigger->args[0])
        return;
    live = find_live_fixture(cell_xy);
    fixture = live.object;
    if (!live.found) {
        fixture_count++;
        fixture = &room_fixtures[fixture_count];
        fixture->cell_xy = cell_xy;
    }
    fixture->gfx = trigger->args[2];
    fixture->gfx_other = trigger->args[2];
    fixture->state = 0;
    index = packed_cell_index(cell_xy);
    if (occupancy_map[index] < OCC_ACTOR)
        occupancy_map[index] = (uint8_t)(OCC_FIXTURE + (fixture - room_fixtures));
    else
        fixture_count--;
}

/* Type 4: args room, cell. Turns a fixture to the other axis */
static void trigger_flip_fixture(RoomTrigger *trigger)
{
    uint8_t cell_xy = trigger->args[1];
    TemplateSearch in_template;
    ObjectSearch live;

    in_template = find_template_object(cell_xy, trigger->args[0]);
    if (!in_template.found)
        return;
    in_template.object->gfx ^= GFX_FLIPPED;
    if (trigger->room != trigger->args[0])
        return;
    live = find_live_fixture(cell_xy);
    if (live.found) {
        live.object->gfx ^= GFX_FLIPPED;
        live.object->gfx_other ^= GFX_FLIPPED;
    }
}

/* Type 5: args room, cell, tile */
static void trigger_set_tile(RoomTrigger *trigger)
{
    set_room_tile(trigger->args[1], trigger->args[2], trigger->args[0], trigger);
}

/* Type 6: args room (low nibble) and direction (bits 4-5), cell, tile there, tile of the neighbour in that direction */
static void trigger_set_tile_pair(RoomTrigger *trigger)
{
    uint8_t room = trigger->args[0], cell_xy = trigger->args[1];

    set_room_tile(cell_xy, trigger->args[2], room, trigger);
    set_room_tile((uint8_t)(cell_xy + dir_packed_delta[room >> 4 & 3]), trigger->args[3], room, trigger);
}

/* Type 7: args cell of the platform, direction variable (bit7 = initialised), first direction, home cell.
   Moves a floor tile one cell over the void if nobody stands on it; a platform that is gone starts again at home.
   No test for the room border (the shipped rooms do not need it). */
static void trigger_move_platform(RoomTrigger *trigger)
{
    RoomTemplate *template_room;
    uint8_t from, to, direction;

    if (!(trigger->args[1] & DIRECTION_VAR_SET)) {
        direction_variables[trigger->args[1] & DIRECTION_VARIABLE_MASK] = trigger->args[2];
        trigger->args[1] |= DIRECTION_VAR_SET;
    }
    template_room = &room_templates[trigger->room & ROOM_TEMPLATE_MASK];
    from = packed_cell_index(trigger->args[0]);
    if (template_room->tiles[from] == TILE_VOID) {
        trigger->args[0] = trigger->args[3];
        from = packed_cell_index(trigger->args[0]);
        direction_variables[trigger->args[1] & DIRECTION_VARIABLE_MASK] = trigger->args[2];
    }
    if (occupancy_map[from] != OCC_FREE)
        return;
    direction = direction_variables[trigger->args[1] & DIRECTION_VARIABLE_MASK] & 3;
    to = (uint8_t)(from + dir_cell_delta[direction]);
    if (template_room->tiles[to] != TILE_VOID)
        return;
    template_room->tiles[to] = template_room->tiles[from];
    template_room->tiles[from] = TILE_VOID;
    occupancy_map[from] = OCC_BLOCKED;
    occupancy_map[to] = OCC_FREE;
    trigger->args[0] += dir_packed_delta[direction];
    show_template_tiles(template_room);
}

/* Type 8: args variable, operation (0 next, 1 previous, else set), value to set, cell of the arrow tile (0 or ff none) */
static void trigger_change_direction_var(RoomTrigger *trigger)
{
    uint8_t *variable = &direction_variables[trigger->args[0] & DIRECTION_VARIABLE_MASK];
    uint8_t *arrow_tiles = &txt_experience_gold_line.gap_2a[1]; /* 4 tiles: last byte of this text and the 3 bytes behind it */
    uint8_t cell_xy = trigger->args[3];

    if (trigger->args[1] == 0)
        ++*variable;
    else if (trigger->args[1] == 1)
        --*variable;
    else
        *variable = trigger->args[2];
    if (cell_xy != 0 && cell_xy != CELL_UNUSED)
        set_room_tile(cell_xy, arrow_tiles[*variable & 3], trigger->room, trigger);
}

/* Type 9: args source, destination. Teleports whoever stands on the source cell */
static void trigger_teleport_cell(RoomTrigger *trigger)
{
    teleport_actor_between_cells(trigger->args[1], trigger->args[0]);
}

/* Type 0ah: up to 4 destinations, ended by ff. Teleports the actor of this trigger to the first free one */
static void trigger_teleport_stepper(RoomTrigger *trigger, Actor *actor)
{
    uint8_t source_xy = (uint8_t)(actor->cell.x << 4 | actor->cell.y);
    int16_t i;

    for (i = 0; i < 4; i++) {
        if (trigger->args[i] == CELL_UNUSED)
            return;
        if (teleport_actor_between_cells(trigger->args[i], source_xy))
            return;
    }
}

/* Clears (corridor) or sets (empty) the bit of a square in the map of its level, also in the copy for the current level if it is that one */
static void change_map_square(RoomTrigger *trigger, bool8 empty)
{
    LevelMapBit place;
    uint16_t mask, row;

    place = locate_level_map_bit(trigger);
    if (place.no_map)
        return;
    mask = *(uint16_t *)((uint8_t *)bit_masks_word + place.mask_offset);
    row = empty ? place.row_bits | mask : place.row_bits & ~mask;
    row = SWAP(row);
    *(uint16_t *)((uint8_t *)place.level_map + place.row_offset) = row;
    if (place.target_level == place.own_level)
        empty_squares[place.row_offset >> 1] = row;
}

/* Type 0bh: args level, room square. Makes the square a corridor */
static void trigger_open_map_square(RoomTrigger *trigger)
{
    change_map_square(trigger, false);
}

/* Type 0ch: args level, room square. Makes the square empty, without a corridor. Not used by the shipped table */
static void trigger_block_map_square(RoomTrigger *trigger)
{
    change_map_square(trigger, true);
}

/* Type 0dh: args room square, template. Puts a fixed room on the map of the level */
static void trigger_set_fixed_room(RoomTrigger *trigger)
{
    level_room_map[room_map_index(trigger->args[0])] = (uint16_t)trigger->args[1] << 8;
}

/* Type 0eh: args room square, empty. Takes the room off the level map; the square is left empty, or a corridor if empty is 0. Not used by the shipped table */
static void trigger_clear_fixed_room(RoomTrigger *trigger)
{
    uint8_t room_xy = trigger->args[0];
    uint16_t *map_row = &empty_squares[room_xy & MAP_LAST_ROW];
    uint16_t mask = bit_masks_word[room_xy >> 4 ^ MAP_LAST_ROW], row;

    level_room_map[room_map_index(room_xy)] = EMPTY_SQUARE;
    row = SWAP(*map_row) | mask;
    if (trigger->args[1] == 0)
        row ^= mask;
    *map_row = SWAP(row);
}

/* Type 0fh: args room square, sense. Turns a fixed room: next value of the 3 orientation bits */
static void trigger_rotate_room(RoomTrigger *trigger)
{
    uint16_t *square = &level_room_map[room_map_index(trigger->args[0])];
    uint8_t room, turn;

    if (*square & SIGN_BIT)                     /* corridor or empty */
        return;
    room = HIGH(*square);
    turn = room >> 5;
    if (trigger->args[1] != 0)
        turn += 8;
    *square = WORD((room & ROOM_KEEP_BITS) | room_rotation_table[turn], LOW(*square));
}

/* Type 10h: args stage. The quest goes on if this is its present stage; the flags of quest_stage are cleared */
static void trigger_advance_story(RoomTrigger *trigger)
{
    uint16_t stage = quest_stage & QUEST_STAGE_MASK;

    if (trigger->args[0] == stage)
        quest_stage = stage + 1;
}

/* Type 11h: args spell, source cell, target cell, power. Casts a rune sequence of trigger_spell_table */
static void trigger_cast_spell(RoomTrigger *trigger)
{
    Rune *source;
    Cell from, to;
    uint16_t target;
    TargetDirection aim;
    int16_t i;

    for (i = 0; i < SPELL_RUNES_MAX; i++)
        spell_scratch[i] = RUNE_END;
    source = trigger_spell_table[trigger->args[0]];
    for (i = 0; i < SPELL_RUNES_MAX; i++) {
        spell_scratch[i] = source[i];
        if (source[i] & SIGN_BIT)
            break;
    }
    from = unpack_cell(trigger->args[1]);
    to = unpack_cell(trigger->args[2]);
    target = WORD(to.y, to.x);
    spell_power = trigger->args[3];
    spell_caster = CASTER_MONSTER;
    aim = direction_to_target(WORD(from.y, from.x), target);
    if (aim.same_cell)
        target = CELL_NONE;
    run_spell_program(spell_scratch, from.x, from.y, aim.direction & 7, target);
}

/* Type 12h: args level, room, cell, new type. Changes the type of another trigger that is not spent (3fh = asleep) */
static void trigger_set_trigger_type(RoomTrigger *trigger)
{
    TriggerSearch other;

    other = find_room_trigger(trigger->args[0], trigger->args[1], trigger->args[2]);
    if (other.found)
        other.trigger->opcode = trigger->args[3];
}

/* Type 13h: closing text and picture, then the disk menu until a game is loaded */
static void trigger_win_game(void)
{
    clear_back_buffer();
    show_window_wait_input((TextWindow *)text_victory_window);
    show_victory_picture();
    wait_key_or_click();
    do {
        game_over_countdown = FORCED_DISK_MENU;
        run_disk_menu();
    } while (game_over_countdown & SIGN_BIT);
    restart_at(AT_INVENTORY);
}

/* Type 14h: the next new fixed room gets the boss of the dungeon */
static void trigger_request_boss(void)
{
    room_state_flags |= ROOM_BOSS_REQUESTED;
}

/* Type 15h: up to 4 cells, ended by 0 or ff. If nobody stands on them, void becomes floor and floor becomes void */
static void trigger_toggle_void_cells(RoomTrigger *trigger)
{
    RoomTemplate *template_room;
    CellActor occupant;
    uint8_t cell_xy, index;
    int16_t i;

    for (i = 0; i < 4; i++) {
        cell_xy = trigger->args[i];
        if (cell_xy == 0 || cell_xy == CELL_UNUSED)
            break;
        occupant = find_actor_at_cell(unpack_cell(cell_xy));
        if (!occupant.none)
            return;
    }
    template_room = &room_templates[trigger->room & ROOM_TEMPLATE_MASK];
    for (i = 0; i < 4; i++) {
        cell_xy = trigger->args[i];
        if (cell_xy == 0 || cell_xy == CELL_UNUSED)
            break;
        index = packed_cell_index(cell_xy);
        if (template_room->tiles[index] == TILE_VOID) {
            template_room->tiles[index] = TILE_VOID_OPEN;
            occupancy_map[index] = OCC_FREE;
        } else {
            template_room->tiles[index] = TILE_VOID;
            occupancy_map[index] = OCC_BLOCKED;
        }
    }
    show_template_tiles(template_room);
}

/* Type 16h: args fixture cell, effect rune. The fixture shoots a missile in the direction it faces */
static void trigger_fixture_missile(RoomTrigger *trigger, uint8_t range)
{
    FixtureAim aim;

    aim = aim_fixture_at_param(range, trigger->args[1], trigger);
    run_spell_triggered(aim.program, aim.cell.x, aim.cell.y, aim.direction);
}

/* Type 17h: args fixture cell. The fixture passes on the spell that hit this cell: same effect, as many cells far as there were runes */
static void trigger_relay_spell(RoomTrigger *trigger, uint8_t range, Rune effect)
{
    FixtureAim aim;
    uint8_t x, y, steps;

    aim = aim_fixture_at_param(range, effect, trigger);
    x = aim.cell.x;
    y = aim.cell.y;
    steps = aim.range;
    do {
        x += dir_dx[aim.direction];
        y += dir_dy[aim.direction];
    } while (--steps != 0);
    run_spell_program(aim.program, aim.cell.x, aim.cell.y, aim.direction, WORD(y, x));
}

/* Type 18h: like 16h with its arguments in args 2 and 3; made from another type by a trigger of type 12h */
static void trigger_armed_fixture_missile(RoomTrigger *trigger, uint8_t range)
{
    FixtureAim aim;

    aim = aim_fixture_at_cell(range, trigger->args[3], trigger->args[2]);
    if (aim.program == 0)                   /* no fixture there: see aim_fixture_at_param */
        aim.program = (Rune *)trigger;
    run_spell_triggered(aim.program, aim.cell.x, aim.cell.y, aim.direction);
}

/* Type 19h: from now on monsters come to this dungeon without end */
static void trigger_enable_reinforcements(void)
{
    reinforcements_enabled = REINFORCEMENTS_ON;
    monster_reserve = RESERVE_UNLIMITED;
}

/* 3af1 Fires the trigger of a cell, if the room is a fixed one and not turned. A one-shot trigger is spent by it.
   spell_range and spell_effect: number and kind of the runes when a spell hit the cell; actor: who stepped or pushed */
void fire_cell_trigger(uint8_t cell_xy, uint8_t spell_range, Rune spell_effect, Actor *actor)
{
    uint8_t level_code = (uint8_t)(dungeon_index << 4 | dungeon_level);
    TriggerSearch search;
    RoomTrigger *trigger;
    TriggerType type;

    if (current_room_id & RANDOM_ROOM_BITS)
        return;
    search = find_room_trigger(level_code, LOW(current_room_id), cell_xy);
    if (!search.found)
        return;
    trigger = search.trigger;
    type = trigger->opcode;
    if (type & TRIG_ONE_SHOT)
        trigger->opcode |= TRIG_SPENT;
    type &= TRIG_DORMANT;
    if (type >= TRIGGER_TYPE_COUNT)
        return;
    switch (trigger_type_table[type]) {
    case H_TRIGGER_UNLOCK_DOOR:           trigger_unlock_door(trigger); break;
    case H_TRIGGER_LOCK_DOOR:             trigger_lock_door(trigger); break;
    case H_TRIGGER_REMOVE_FIXTURE:        trigger_remove_fixture(trigger); break;
    case H_TRIGGER_PLACE_FIXTURE:         trigger_place_fixture(trigger); break;
    case H_TRIGGER_FLIP_FIXTURE:          trigger_flip_fixture(trigger); break;
    case H_TRIGGER_SET_TILE:              trigger_set_tile(trigger); break;
    case H_TRIGGER_SET_TILE_PAIR:         trigger_set_tile_pair(trigger); break;
    case H_TRIGGER_MOVE_PLATFORM:         trigger_move_platform(trigger); break;
    case H_TRIGGER_CHANGE_DIRECTION_VAR:  trigger_change_direction_var(trigger); break;
    case H_TRIGGER_TELEPORT_CELL:         trigger_teleport_cell(trigger); break;
    case H_TRIGGER_TELEPORT_STEPPER:      trigger_teleport_stepper(trigger, actor); break;
    case H_TRIGGER_OPEN_MAP_SQUARE:       trigger_open_map_square(trigger); break;
    case H_TRIGGER_BLOCK_MAP_SQUARE:          trigger_block_map_square(trigger); break;
    case H_TRIGGER_SET_FIXED_ROOM:        trigger_set_fixed_room(trigger); break;
    case H_TRIGGER_CLEAR_FIXED_ROOM:      trigger_clear_fixed_room(trigger); break;
    case H_TRIGGER_ROTATE_ROOM:           trigger_rotate_room(trigger); break;
    case H_TRIGGER_ADVANCE_STORY:         trigger_advance_story(trigger); break;
    case H_TRIGGER_CAST_SPELL:            trigger_cast_spell(trigger); break;
    case H_TRIGGER_SET_TRIGGER_TYPE:      trigger_set_trigger_type(trigger); break;
    case H_TRIGGER_WIN_GAME:              trigger_win_game(); break;
    case H_TRIGGER_REQUEST_BOSS:          trigger_request_boss(); break;
    case H_TRIGGER_TOGGLE_VOID_CELLS:     trigger_toggle_void_cells(trigger); break;
    case H_TRIGGER_FIXTURE_MISSILE:       trigger_fixture_missile(trigger, spell_range); break;
    case H_TRIGGER_RELAY_SPELL:           trigger_relay_spell(trigger, spell_range, spell_effect); break;
    case H_TRIGGER_ARMED_FIXTURE_MISSILE: trigger_armed_fixture_missile(trigger, spell_range); break;
    case H_TRIGGER_ENABLE_REINFORCEMENTS: trigger_enable_reinforcements(); break;
    }
}

/* 3b2e Finds a trigger that is not spent */
TriggerSearch find_room_trigger(uint8_t level_code, uint8_t room, uint8_t cell_xy)
{
    TriggerSearch search;
    RoomTrigger *trigger = room_triggers;

    search.found = false;
    for (; !(trigger->dungeon_level & SIGN_BIT); trigger++)
        if (trigger->dungeon_level == level_code && trigger->room == room && trigger->cell_xy == cell_xy
            && !(trigger->opcode & TRIG_SPENT)) {
            search.found = true;
            break;
        }
    search.trigger = trigger;
    return search;
}

/* 3d1c Changes a tile of a room template. In the room of the trigger itself the change is shown at once, but nothing happens while an
   actor stands there. Shaped void tiles are kept as plain void in the template */
void set_room_tile(uint8_t cell_xy, uint8_t tile, uint8_t room, RoomTrigger *trigger)
{
    uint8_t index = packed_cell_index(cell_xy);
    bool8 here;

    room &= ROOM_TEMPLATE_MASK;
    here = trigger->room == room;
    if (here && occupancy_map[index] >= OCC_ACTOR)
        return;
    room_templates[room].tiles[index] = tile >= TILE_VOID && tile < TILE_VOID_OPEN ? TILE_VOID : tile;
    if (here) {
        room_tiles[index] = tile;
        occupancy_map[index] = tile_to_occupancy(tile);
        draw_floor_cell(cell_xy & CELL_LOW_NIBBLE, cell_xy >> 4);
    }
}

/* 3ec3 Moves the actor of one cell to another one if that is free. Result: 1 = moved */
bool8 teleport_actor_between_cells(uint8_t dest_xy, uint8_t source_xy)
{
    CellActor occupant;
    Actor *actor;
    Cell old_cell;
    uint8_t index;

    occupant = find_actor_at_cell(unpack_cell(source_xy));
    if (occupant.none)
        return false;
    actor = occupant.actor;
    index = packed_cell_index(dest_xy);
    if (occupancy_map[index] != OCC_FREE)
        return false;
    occupancy_map[index] = occupant.index | OCC_ACTOR;
    old_cell = actor->cell;
    actor->cell = unpack_cell(dest_xy);
    actor->target = actor->cell;
    actor->path_steps_left = PATH_STEPS_NONE;
    actor->action = ACTION_IDLE;
    actor->sprite_frame = actor->facing;
    actor->flags &= ~ACTOR_TELEPORT;
    actor->delay = 1;
    index = (uint8_t)(old_cell.y * ROOM_SIZE + old_cell.x);
    occupancy_map[index] = tile_to_occupancy(room_tiles[index]);
    add_tile_effect(dest_xy, EFFECT_KIND_TELEPORT);
    return true;
}

/* 3fa0 Finds the bit of a room (args level, room square) in the level maps. The rows are stored with the high byte first */
LevelMapBit locate_level_map_bit(RoomTrigger *trigger)
{
    LevelMapBit place;
    Offset offset;

    place.target_level = trigger->args[0];
    place.own_level = trigger->dungeon_level;
    offset = level_map_offsets[(place.target_level >> 4) * 8 + (place.target_level & CELL_LOW_NIBBLE)];
    offset = SWAP(offset);
    place.no_map = offset >> WORD_BITS - 1;
    if (place.no_map) {                     /* the other fields mean nothing */
        place.row_bits = place.mask_offset = place.row_offset = 0;
        place.level_map = 0;
        return place;
    }
    place.level_map = (uint16_t *)((uint8_t *)level_room_bitmaps + offset);
    place.row_offset = (trigger->args[1] & MAP_LAST_ROW) * 2;
    place.row_bits = *(uint16_t *)((uint8_t *)place.level_map + place.row_offset);
    place.row_bits = SWAP(place.row_bits);
    place.mask_offset = (trigger->args[1] >> 4 ^ MAP_LAST_ROW) * 2;
    return place;
}

/* 412e Loads the picture of the happy end (again and again until it works) and shows it */
void show_victory_picture(void)
{
    while (load_file_to_segment(work_buffer_segment, path_victory_pac))
        ;
    unpack_pac(FARPTR(uint8_t, work_buffer_segment, 0), FARPTR(uint8_t, SEG_BACK_BUFFER, 0));
    present_full_screen();
}

/* 4205 Prepares a missile of the fixture named by args[0] of the trigger.
   Original bug: without a fixture on that cell the trigger record itself is run as rune program */
FixtureAim aim_fixture_at_param(uint8_t range, Rune effect, RoomTrigger *trigger)
{
    FixtureAim aim;

    aim = aim_fixture_at_cell(range, effect, trigger->args[0]);
    if (aim.program == 0)
        aim.program = (Rune *)trigger;
    return aim;
}

/* 4208 Prepares a missile with one effect rune, power 1, starting at a fixture: south, or east if the fixture is flipped.
   program = 0: no fixture there, the other fields are what the registers of the original held */
FixtureAim aim_fixture_at_cell(uint8_t range, Rune effect, uint8_t cell_xy)
{
    FixtureAim aim;
    uint8_t index = packed_cell_index(cell_xy), fixture = (uint8_t)(occupancy_map[index] - OCC_FIXTURE);

    if (fixture >= FIXTURES_MAX) {
        aim.cell.x = range;
        aim.cell.y = effect;
        aim.direction = cell_xy >> 4;
        aim.effect = cell_xy & CELL_LOW_NIBBLE;
        aim.range = index;
        aim.fixture_offset = fixture;
        aim.program = 0;
        return aim;
    }
    aim.cell = unpack_cell(cell_xy);
    aim.direction = room_fixtures[fixture].gfx_other & GFX_FLIPPED ? SIDE_EAST : SIDE_SOUTH;
    aim.effect = effect;
    aim.range = range;
    aim.fixture_offset = fixture * sizeof(RoomObject);
    aim.program = spell_scratch;
    spell_scratch[0] = RUNE_MISSILE;
    spell_scratch[1] = effect;
    spell_scratch[2] = RUNE_END;
    spell_scratch[3] = RUNE_END;
    spell_power = 1;
    spell_caster = CASTER_MONSTER;
    return aim;
}

/* 426b Door or fixture of a room template */
TemplateSearch find_template_object(uint8_t cell_xy, uint8_t room)
{
    TemplateSearch search;
    int16_t count;

    search.object = room_templates[room & ROOM_TEMPLATE_MASK].objects;
    search.found = false;
    for (count = OBJ_PER_TEMPLATE; count != 0; count--, search.object++)
        if (search.object->cell_xy == cell_xy) {
            search.found = true;
            break;
        }
    return search;
}

/* Door or fixture on a cell of the current room; last = number of objects - 1 */
static ObjectSearch find_live_object(uint8_t cell_xy, RoomObject *object, int16_t last)
{
    ObjectSearch search;

    search.found = false;
    for (; last >= 0; last--, object++)
        if (object->cell_xy == cell_xy) {
            search.found = true;
            break;
        }
    search.object = object;
    return search;
}

/* 4282 */
ObjectSearch find_live_door(uint8_t cell_xy)
{
    return find_live_object(cell_xy, room_doors, door_count);
}

/* 4287 */
ObjectSearch find_live_fixture(uint8_t cell_xy)
{
    return find_live_object(cell_xy, room_fixtures, fixture_count);
}
