/* Leaving a room: which monsters follow, what happens to the things left behind, step to the next room.
   Also the list of everything that is drawn in the room. */
#include "leg.h"
#include "cell.h"

/* 2708 Fills the draw list (it shares its memory with shop_stock): flashes, continuous spells, missiles, heroes, monsters. A missile in the
   second half of its step is listed at the cell it flies to, if the step goes to the front */
void build_room_draw_list(void)
{
    DrawEntry *entry = (DrawEntry *)shop_stock;
    uint8_t draw_id, direction;
    int16_t i;

    draw_list_count = effect_flash_count + 1;
    for (i = 0; (uint16_t)i < (uint16_t)(effect_flash_count + 1); i++, entry++) {
        entry->cell_xy = effect_flashes[i].cell_xy;
        entry->id = OBJ_EFFECT_FLASH + i;
    }
    draw_list_count += continuous_spell_count + 1;
    for (i = 0; (uint16_t)i < (uint16_t)(continuous_spell_count + 1); i++, entry++) {
        entry->cell_xy = continuous_spell_list[i].cell_xy;
        entry->id = continuous_spell_list[i].slot + OBJ_STATIONARY_SPELL;
    }
    draw_list_count += missile_count + 1;
    for (i = 0; (uint16_t)i < (uint16_t)(missile_count + 1); i++, entry++) {
        entry->cell_xy = missile_list[i].cell_xy;
        entry->id = OBJ_MISSILE + i;
        if (missile_list[i].motion & MISSILE_HALF_STEP) {
            direction = missile_list[i].motion & MISSILE_LOW_DIRECTION_BITS;
            if (direction == 0 || direction == MISSILE_LOW_DIRECTION_BITS)
                entry->cell_xy += dir_packed_delta[missile_list[i].motion >> 4 & 7];
        }
    }
    draw_id = OBJ_ACTOR;
    for (i = 0; i < HERO_COUNT; i++, draw_id++)
        entry = add_actor_to_draw_list(draw_id, 0, (Actor *)&heroes[i], entry);
    for (i = 0; i < MONSTER_SLOTS; i++, draw_id++)
        if (!IS_FREE_SLOT(monster_actors[i])) entry = add_actor_to_draw_list(draw_id, 0, (Actor *)monster_actors[i], entry);
}

/* 27a5 Skips actors that are not in the room; in the first half of a step the actor is listed at the cell it comes from. zero is always 0 */
DrawEntry *add_actor_to_draw_list(uint8_t draw_id, uint8_t zero, Actor *actor, DrawEntry *entry)
{
    if (!ON_MAP(actor->cell)) return entry;
    entry->cell_xy = PACKED_XY(actor->cell);
    if (actor->action == zero && !(actor->sprite_frame & 2)) entry->cell_xy -= dir_packed_delta[actor->facing];
    entry->id = draw_id;
    draw_list_count++;
    return entry + 1;
}

/* An untouched room is forgotten and made again at the next visit; otherwise its floor record is kept, unless it is empty */
static void keep_or_forget_room(void)
{
    FloorRecord *record = (FloorRecord *)(floor_items_db + floor_items_size);

    if (floor_record_find_item(QUEST_ITEM_KEY_FIRST, QUEST_ITEM_END, floor_items_size, floor_items_db).found) room_state_flags &= ~ROOM_UNTOUCHED;
    if (room_state_flags & ROOM_UNTOUCHED) visited_rooms[room_map_y] &= ~bit_masks_word[room_map_x ^ (MAP_SIZE - 1)];
    else if (record->size != FLOOR_RECORD_HEADER) floor_items_size += record->size;
}

/* 27cc The hero stands on a cell; if it is an exit at the border of the room, the party goes to the next room.
   Returns 1 if the room was left */
bool8 try_leave_room(HeroRecord *hero)
{
    Cell cell;
    uint8_t side, exit_tile;
    uint16_t x, y;

    cell = hero->cell;
    if (cell.y == 0) side = FACE_NORTH;
    else if (cell.x == ROOM_LAST) side = FACE_EAST;
    else if (cell.y == ROOM_LAST) side = FACE_SOUTH;
    else if (cell.x == 0) side = FACE_WEST;
    else return false;
    exit_tile = room_tiles[CELL_INDEX(cell)];
    if (exit_tile >= TILE_FIRST_FLOOR) return false;

    hero->facing = side;
    if (LOW(current_actor_index) != selected_hero) {
        set_active_hero_redraw(LOW(current_actor_index));
        hero = get_active_hero();
    }
    collect_pursuing_monsters(cell);
    clear_status_and_cancel_actions(hero);
    keep_or_forget_room();

    room_state_flags &= ~ROOM_PREVIOUS_UNTOUCHED;
    if (room_state_flags & ROOM_UNTOUCHED) room_state_flags |= ROOM_PREVIOUS_UNTOUCHED;
    room_state_flags |= ROOM_UNTOUCHED;
    if (room_state_flags & ROOM_PARTY_RETREATING) room_state_flags &= ~ROOM_UNTOUCHED;

    side = hero->facing;
    x = (uint8_t)(room_map_x + dir_dx[side]);
    y = (uint8_t)(room_map_y + dir_dy[side]);
    if (field_battle_flag & FIELD_POPULATED) {
        if (x == 0 || x == MAP_SIZE - 1) x ^= BATTLE_MAP_WRAP;
        if (y == 0 || y == MAP_SIZE - 1) y ^= BATTLE_MAP_WRAP;
    }
    room_map_x = x;
    room_map_y = y;
    if (y == BYTE_MAX) {                                        /* north of the first row: the way out */
        leave_dungeon();
        return true;
    }
    if (!(entry_x_after_exit[side] & SIGN_BIT)) cell.x = entry_x_after_exit[side];
    if (!(entry_y_after_exit[side] & SIGN_BIT)) cell.y = entry_y_after_exit[side];
    room_entry_cell = cell;
    if (exit_tile >= TILE_LEVEL_EXIT) change_dungeon_level(side);
    enter_room();
    draw_room_floor();
    draw_floor_items();
    ambient_anim_sequence = random_byte() & 3;
    ambient_anim_frame = 0;
    return true;
}

/* Direction (0-3) of the last step of the actor's path; path_hi:path_lo hold 16 directions, the first at the top */
static uint8_t last_path_direction(Actor *actor)
{
    uint32_t path = (uint32_t)actor->path_hi << WORD_BITS | actor->path_lo;

    return (uint8_t)(path >> 2 * (PATH_STEPS_MAX - actor->path_steps_left)) & 3;
}

/* 28ff Monsters that can walk to the exit stay in the list and follow the party, the others go back to the reserve.
   With 6 or more monsters only about half of those that are still entering are taken into account */
void collect_pursuing_monsters(Cell exit_cell)
{
    Actor *actor;
    MonsterStats *stats;
    uint8_t alive = 0, axis_order;
    bool8 follows;
    int16_t i;

    if (field_battle_flag & FIELD_POPULATED) return;
    room_entry_cell = exit_cell;
    for (i = 0; i < MONSTER_SLOTS; i++) if (!IS_FREE_SLOT(monster_actors[i])) alive++;
    axis_order = get_active_hero()->facing;                 /* the original uses what is left in BX: first the side of the exit */
    for (i = 0; i < MONSTER_SLOTS; i++) {
        actor = (Actor *)monster_actors[i];
        if (IS_FREE_SLOT(actor)) continue;
        if (alive < MONSTERS_ALL_FOLLOW || random_byte() & SIGN_BIT) {
            actor->cell.x &= CELL_LOW_NIBBLE;
            actor->cell.y &= CELL_LOW_NIBBLE;
        }
        follows = false;
        if (!((actor->cell.x | actor->cell.y) & NOT_THERE)) {
            actor->flags |= ACTOR_TELEPORT;                 /* locked doors block */
            follows = find_path_through_actors(room_entry_cell, axis_order, actor).status == PATH_FOUND;
            actor->flags &= ~ACTOR_TELEPORT;
            if (follows) axis_order = last_path_direction(actor);
        }
        if (!follows) {
            monster_reserve += RESERVE_PER_LOST_MONSTER;
            stats = actor->order.monster;
            free_node16((SpellNode *)actor);
            free_node16((SpellNode *)stats);
            monster_actors[i] = NO_ADDRESS(Monster);
            axis_order = LOW(DATA_OFFSET(stats));
        }
    }
}
