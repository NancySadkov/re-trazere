/* The party enters a room: the room is built and the party placed at the entry; */
/* also the drawing order of the furniture and doors in it. */
#include "leg.h"
#include "cell.h"

/* First target when nobody is chased: a neighbour of the entry cell inside the room, in the same column or row */
static Cell find_cell_behind_entry(Actor *actor)
{
    FloodResult flood;
    Cell none;
    NEAR_PTR(Cell) cell;                /* may count down through offset 0 to the end of the segment */

    none.x = none.y = LOW(CELL_NONE);
    flood = flood_from_cell(room_entry_cell, none, 1, 0, actor);
    cell = flood.wave_end;
    for (;;) {
        cell--;
        if (cell == flood.wave) {
            if (SAME_CELL(*cell, room_entry_cell))
                cell++;
            break;
        }
        if (!SAME_CELL(*cell, room_entry_cell)
            && (cell->x == room_entry_cell.x || cell->y == room_entry_cell.y))
            break;
    }
    return *cell;
}

/* 52ea Queues the living heroes outside the entry, the leader first. They walk to the nearest inner cell, or,
   when monsters chase them, to a random other exit */
void place_party_at_entry(void)
{
    HeroRecord *hero, *leader;
    Actor *walker;
    ExitCell exit;
    Cell outside, goal;
    int16_t i;
    uint8_t delay;
    bool8 found = false;

    outside = room_entry_cell;
    outside.x |= NOT_THERE;
    for (i = 0; i < HERO_COUNT; i++)
        if (!(heroes[i].cell.y & NOT_THERE))
            heroes[i].cell = outside;
    rebuild_occupancy_grid();

    /* Original bug: without a flight no actor is chosen, the register still points to the map just rebuilt.
       flood_from_cell takes the code of cell 3,1 for actor flags and may treat locked doors as walls */
    walker = (Actor *)occupancy_map;
    if (room_state_flags & ROOM_PARTY_RETREATING) {
        exit = pick_random_exit_cell();
        if (exit.found) {
            walker = (Actor *)get_active_hero();
            walker->cell = room_entry_cell;
            goal = exit.cell;
            found = find_path_through_actors(goal, (uint8_t)exit.side, walker).found;
        }
    }
    if (!found) {
        room_state_flags &= (uint8_t)~ROOM_PARTY_RETREATING;
        goal = find_cell_behind_entry(walker);
    }

    leader = get_active_hero();
    delay = 4;
    for (i = 0, hero = heroes; i < HERO_COUNT; i++, hero++) {
        if (hero->cell.y & NOT_THERE)
            continue;
        hero->flags &= (uint8_t)~ACTOR_AIMING_SPELL;
        hero->order.action_mode &= ACT_CLASS;
        hero->path_steps_left = PATH_STEPS_NONE;
        hero->cell = outside;
        hero->target = goal;
        hero->facing = leader->facing;
        hero->sprite_frame = leader->facing;
        hero->action = ACTION_IDLE;
        if (hero != leader) {
            hero->delay = delay;
            delay += HERO_ENTER_DELAY_STEP;
        }
    }
    leader->delay = 0;
}

/* 5396 Opens the door at the entry cell. Doors on the south and east side belong to the cell before the last one */
void open_entry_door(void)
{
    RoomObject *door = room_doors;
    uint16_t left, side = SIDE_NONE;
    uint8_t cell_xy;

    if (room_entry_cell.x == ROOM_LAST)
        side = SIDE_WEST;
    if (room_entry_cell.y == ROOM_LAST)
        side = SIDE_NORTH;
    cell_xy = PACKED_XY(room_entry_cell);
    if (side != SIDE_NONE)
        cell_xy += dir_packed_delta[side];

    for (left = door_count + 1; left != 0; left--, door++)
        if (door->cell_xy == cell_xy) {
            door->gfx = (door->gfx & GFX_FLIPPED) + 1;
            door->state = DOOR_STATE_OPEN;
            return;
        }
}

/* The reserve of monsters grows with every room; it is released (bit15 clear) by chance, the larger the likelier */
static void grow_monster_reserve(uint16_t points)
{
    points += monster_reserve;
    monster_reserve = points | ((uint16_t)RESERVE_WAITING_BYTE << 8);
    if (HIGH(monster_reserve) < RESERVE_SPENT) {
        points &= ~SIGN_BIT_WORD;
        if ((random_byte() & RESERVE_ROLL_MASK) < points)
            monster_reserve = points;
    }
}

/* Marks the cells whose script trigger is fired by stepping on them; tiles b0-bf react to spells only */
static void mark_trigger_cells(void)
{
    RoomTrigger *trigger;
    uint8_t level_code = (uint8_t)((dungeon_index << 4) | dungeon_level);
    uint8_t cell, tile;

    for (trigger = room_triggers; !(trigger->dungeon_level & SIGN_BIT); trigger++) {
        if (trigger->dungeon_level != level_code || trigger->room != (uint8_t)current_room_id)
            continue;
        cell = (trigger->cell_xy & CELL_LOW_NIBBLE) * ROOM_SIZE + (trigger->cell_xy >> 4);
        tile = room_tiles[cell];
        if (tile < TILE_FIRST_SPELL || tile >= TILE_VOID)
            trigger_cell_map[cell] = TRIGGER_CELL_MARK;
    }
}

/* 53e1 Builds the room at room_map_x, room_map_y with everything in it. Monsters and loot only on the first visit */
void enter_room(void)
{
    uint16_t column_bit, visited, reserve_points;
    uint16_t *map_square;
    int16_t i;

    floor_open_room_record();
    if (field_battle_flag & FIELD_POPULATED) {
        build_wilderness_battlefield();
        room_state_flags |= ROOM_FIRST_VISIT;
    } else {
        map_square = &level_room_map[room_map_y * MAP_SIZE + room_map_x];
        current_room_id = SWAP(*map_square);
        column_bit = bit_masks_word[room_map_x ^ MAP_LAST_ROW];
        visited = visited_rooms[room_map_y] & column_bit;
        visited_rooms[room_map_y] |= column_bit;
        room_state_flags |= ROOM_FIRST_VISIT;
        reserve_points = 1;
        if (visited)
            room_state_flags &= (uint8_t)~(ROOM_UNTOUCHED | ROOM_FIRST_VISIT);
        else if (!(current_room_id & ROOM_GENERATED))
            reserve_points = roll_n_plus_one_d6(0);
        grow_monster_reserve(reserve_points);
        if (current_room_id & ROOM_GENERATED)
            build_corridor_room();
        else
            build_fixed_room(current_room_id);
    }

    open_entry_door();
    carry_monsters_to_next_room();
    clear_missile_spells();
    clear_area_spells();
    effect_flash_count = COUNT_NONE;
    place_party_at_entry();
    if (room_state_flags & ROOM_FIRST_VISIT) {
        rebuild_occupancy_grid();
        populate_room_monsters();
        place_container_loot();
    }
    rebuild_occupancy_grid();

    for (i = 0; i < ROOM_CELL_COUNT; i++)
        trigger_cell_map[i] = 0;
    if (!(current_room_id & ROOM_TRANSFORMED))
        mark_trigger_cells();
}

/* Appends the objects of one list to the draw list and returns its new end */
static DrawEntry *add_objects_to_draw_list(DrawEntry *entry, RoomObject *object, uint16_t last_index, uint8_t id)
{
    int16_t left;

    for (left = last_index + 1; left > 0; left--, object++, entry++) {
        entry->cell_xy = object->cell_xy;
        entry->id = id++;
    }
    return entry;
}

/* Is this draw list entry a piece of furniture or a door that covers two cells? */
static bool8 is_two_cell_object(uint8_t id)
{
    uint8_t type;

    if (id < DRAW_IDS_PER_KIND)
        type = room_doors[id].gfx_other;
    else if (id >= DRAW_FURNITURE && id < DRAW_FURNITURE + DRAW_IDS_PER_KIND)
        type = room_fixtures[id - DRAW_FURNITURE].gfx_other;
    else
        return false;
    return type < GFX_ONE_CELL;                         /* false for flipped objects too (bit7) */
}

/* 5765 Adds furniture (id 80+n) and doors (id n) to the draw list, replaces the cells by isometric depth keys,
   sorts the list, and moves two-cell objects in front of what stands on their second cell */
void build_draw_list(void)
{
    DrawEntry *list = (DrawEntry *)shop_stock;          /* the draw list shares its memory with the shop goods */
    DrawEntry *end, *entry;
    DrawEntry moved;
    int16_t left;
    uint8_t x, y;

    end = list + draw_list_count;                       /* here still the number of entries, from now on minus 1 */
    end = add_objects_to_draw_list(end, room_fixtures, fixture_count, DRAW_FURNITURE);
    end = add_objects_to_draw_list(end, room_doors, door_count, 0);
    draw_list_count = end - list - 1;
    if ((int16_t)draw_list_count < 0)
        return;

    for (entry = list; entry != end; entry++) {
        x = entry->cell_xy >> 4;
        y = entry->cell_xy & CELL_LOW_NIBBLE;
        entry->cell_xy = diagonal_start[x + y] + x;
    }
    sort_draw_list();

    entry = list + draw_list_count;
    for (left = draw_list_count; left > 0; left--, entry--)
        if (is_two_cell_object(entry->id) && entry[-1].cell_xy == (uint8_t)(entry->cell_xy - 1)) {
            moved = entry[-1];
            entry[-1] = entry[0];
            entry[0] = moved;
        }
}

/* Are two neighbours of the draw list in the wrong order, or equal? */
static bool8 near must_swap(uint16_t first, uint16_t second)
{
    if (LOW(first) != LOW(second))
        return LOW(first) > LOW(second);
    return HIGH(second) >= HIGH(first);
}

/* 582c Cocktail sort of the draw list: low byte ascending, then high byte descending. Also used for shop goods and map mobs */
void sort_draw_list(void)
{
    uint16_t *entry = shop_stock;
    int16_t span = draw_list_count;
    int16_t left;
    uint16_t first, second;
    bool8 swapped;

    if (span <= 0)
        return;
    for (;;) {
        swapped = false;
        for (left = span; left != 0; left--, entry++) {
            first = entry[0];
            second = entry[1];
            if (must_swap(first, second)) {
                entry[0] = second;
                entry[1] = first;
                swapped = true;
            }
        }
        if (!swapped || --span == 0)
            return;
        entry--;                                        /* the last entry is in place */
        swapped = false;
        for (left = span; left != 0; left--, entry--) {
            first = entry[-1];
            second = entry[0];
            if (must_swap(first, second)) {
                entry[-1] = second;
                entry[0] = first;
                swapped = true;
            }
        }
        if (!swapped || --span == 0)
            return;
        entry++;                                        /* the first one too */
    }
}
