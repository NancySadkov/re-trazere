/* LEGGO: path search. Waves of cells spread from the goal over a copy of the occupancy map until one reaches the actor.
   Also builds the occupancy map itself. path_grid: 80h + direction towards the goal, 80h and more = visited or blocked. */
#include "leg.h"
#include "cell.h"

#define AXIS_Y_FIRST 0x80                   /* flag in the wave counter */

/* 4974 Writes code to path_grid under every figure; only called with 0: figures do not block */
void path_mark_actors(uint8_t code)
{
    int16_t i;

    for (i = 0; i < HERO_COUNT; i++)
        path_mark_one_actor(code, path_grid, (Actor *)&heroes[i]);
    for (i = 0; i < MONSTER_SLOTS; i++)
        if (!IS_FREE_SLOT(monster_actors[i]))
            path_mark_one_actor(code, path_grid, (Actor *)monster_actors[i]);
}

/* 49a6 Dead and absent figures are left out. (The original also used code as high byte of the index, harmless as it is 0) */
void path_mark_one_actor(uint8_t code, uint8_t *grid, Actor *actor)
{
    if (ON_MAP(actor->cell) && !(actor->cell.y & NOT_THERE))
        grid[CELL_INDEX(actor->cell)] = code;
}

/* 49bd find_path for an actor that other actors do not stop */
PathResult find_path_through_actors(Cell goal, uint8_t axis_order, Actor *actor)
{
    return find_path(goal, false, axis_order, actor);
}

/* 49bf Shortest path to a cell, stored in the actor. axis_order: bit 0 = try north and south before east and west */
PathResult find_path(Cell goal, uint8_t actors_block, uint8_t axis_order, Actor *actor)
{
    PathResult result;
    Cell none;

    result.status = PATH_ACTOR_ABSENT;
    if (ON_MAP(actor->cell) && !(actor->cell.y & NOT_THERE)) {
        none.x = none.y = LOW(CELL_NONE);
        result.status = flood_fill_path(actor->cell, goal, none, PATH_WAVES_UNLIMITED, actors_block, axis_order, actor).status;
    }
    result.found = result.status == PATH_FOUND;
    return result;
}

/* 49d6 Spreads max_waves waves from one or two cells through the room, figures do not block. status = PATH_NONE when all of them were done;
   wave .. wave_end is the last one */
FloodResult flood_from_cell(Cell start, Cell second_start, uint8_t max_waves, uint8_t axis_order, Actor *actor)
{
    FloodPathResult flood;
    FloodResult result;
    Cell corner;

    corner.x = corner.y = 0;                /* a goal that is never reached: the corner is wall */
    flood = flood_fill_path(corner, start, second_start, max_waves, false, axis_order, actor);
    result.status = flood.waves_left;
    result.wave = flood.wave;
    result.wave_end = flood.wave_end;
    return result;
}

/* For actors who are about to teleport: locked doors block. The two cells of the door can be entered from one side only */
static void path_mark_locked_doors(void)
{
    RoomObject *door = room_doors;
    int16_t i;
    uint8_t side, index;

    for (i = door_count; i >= 0; i--, door++) {
        if ((door->gfx & GFX_TYPE_MASK) < GFX_LOCKED_DOOR)
            continue;
        side = door->gfx & GFX_FLIPPED ? SIDE_EAST : SIDE_SOUTH;
        index = (uint8_t)((door->cell_xy & CELL_LOW_NIBBLE) * ROOM_SIZE + (door->cell_xy >> 4));
        path_grid[index] = side << 1;
        path_grid[(uint8_t)(index + dir_cell_delta[side])] = door_back_directions[side];
    }
}

/* Follows the marks from the actor to the goal: up to 16 directions of 2 bits, the first one in the top bits of path_hi.
   Returns the last direction */
static uint8_t store_path(uint8_t index, uint8_t waves, Actor *actor)
{
    uint32_t path = 0;
    uint8_t steps = waves & ~AXIS_Y_FIRST, direction;
    int16_t i;

    if (steps > PATH_STEPS_MAX)
        steps = PATH_STEPS_MAX;
    for (i = steps; i >= 0; i--) {
        direction = path_grid[index] & FACING_MASK;
        path = path << 2 | direction;
        index += dir_cell_delta[direction];
    }
    path <<= 2 * (PATH_STEPS_MAX - steps);
    actor->path_steps_left = steps;
    actor->path_hi = (uint16_t)(path >> WORD_BITS);
    actor->path_lo = (uint16_t)path;
    return direction;
}

/* 49da The search. status PATH_FOUND: path stored; PATH_NONE: nothing left to visit; else all waves done (then waves_left = 0ffh).
   Original bug: wave and wave_end are the last wave only if all waves were done, else leftovers of the registers. place_party_at_entry
   uses them without a test, so the leftovers are kept */
FloodPathResult flood_fill_path(Cell actor_cell, Cell start, Cell second_start, uint8_t max_waves, uint8_t actors_block, uint8_t axis_order, Actor *actor)
{
    FloodPathResult result;
    PathVisit visit;
    Cell *wave = path_queue, *next = path_queue_next, *cell, *swap, last;
    uint8_t goal_index = CELL_INDEX(actor_cell);
    uint8_t wave_number = axis_order & 1 ? AXIS_Y_FIRST : 0;
    int16_t i;

    path_queue[0] = start;
    path_queue[1] = second_start;
    path_queue[2].x = LOW(CELL_NONE);                 /* end of the list */
    for (i = 0; i < ROOM_CELL_WORDS; i++)
        ((uint16_t *)path_grid)[i] = ((uint16_t *)occupancy_map)[i];
    path_grid[goal_index] = 0;
    if (!actors_block)
        path_mark_actors(0);
    if (actor->flags & ACTOR_TELEPORT)
        path_mark_locked_doors();
    result.waves_left = max_waves;
    for (;;) {
        visit.queue = next;
        for (cell = wave; !(cell->x & NOT_THERE); cell++) {
            visit = path_expand_cell(*cell, goal_index, wave_number, 0, visit.queue);
            if (visit.goal_found) {
                result.status = PATH_FOUND;
                result.waves_left = 0;
                result.wave = (Cell *)dir_cell_delta;
                result.wave_end = DATA_PTR(Cell, store_path(goal_index, wave_number, actor));
                return result;
            }
        }
        visit.queue->x = LOW(CELL_NONE);
        result.wave = next;
        result.wave_end = visit.queue;
        if (visit.queue == next) {          /* wave_end = index of the last cell that was looked at */
            last = cell[-1];
            if (wave_number & AXIS_Y_FIRST)
                last.x += last.x == 0 ? 1 : -1;
            else
                last.y += last.y == 0 ? 1 : -1;
            result.wave_end = DATA_PTR(Cell, CELL_INDEX(last));
            result.status = PATH_NONE;
            return result;
        }
        swap = wave;
        wave = next;
        next = swap;
        wave_number++;
        result.waves_left--;
        if (result.waves_left & SIGN_BIT) {
            result.status = PATH_ACTOR_ABSENT;
            return result;
        }
    }
}

/* 4aed Visits one cell: if it is free it gets the direction back to where the search came from and joins the next wave */
#pragma argsused
PathVisit path_visit_cell(Cell cell, uint8_t goal_index, uint8_t direction, uint8_t zero, Cell *queue)
{
    PathVisit visit;
    uint8_t index = CELL_INDEX(cell), mark = path_grid[index];

    visit.queue = queue;
    visit.goal_found = false;
    if ((mark & PATH_CELL_TAKEN) || (mark & bit_masks_byte[direction]))
        return visit;
    path_grid[index] = direction | PATH_CELL_TAKEN;
    *visit.queue++ = cell;
    visit.goal_found = index == goal_index;
    return visit;
}

/* 4b1b Visits the four neighbours of a cell */
PathVisit path_expand_cell(Cell cell, uint8_t goal_index, uint8_t wave, uint8_t zero, Cell *queue)
{
    PathVisit visit;

    if (wave & AXIS_Y_FIRST) {
        visit = path_expand_y(cell, goal_index, zero, queue);
        if (!visit.goal_found)
            visit = path_expand_x(cell, goal_index, zero, visit.queue);
    } else {
        visit = path_expand_x(cell, goal_index, zero, queue);
        if (!visit.goal_found)
            visit = path_expand_y(cell, goal_index, zero, visit.queue);
    }
    return visit;
}

/* 4b24 Visits the cells to the south (from there one goes north) and north */
PathVisit path_expand_y(Cell cell, uint8_t goal_index, uint8_t zero, Cell *queue)
{
    PathVisit visit;

    visit.queue = queue;
    visit.goal_found = false;
    cell.y++;
    if (cell.y < ROOM_SIZE)
        visit = path_visit_cell(cell, goal_index, SIDE_NORTH, zero, visit.queue);
    if (!visit.goal_found && cell.y >= 2) {
        cell.y -= 2;
        visit = path_visit_cell(cell, goal_index, SIDE_SOUTH, zero, visit.queue);
    }
    return visit;
}

/* 4b49 Visits the cells to the east and west */
PathVisit path_expand_x(Cell cell, uint8_t goal_index, uint8_t zero, Cell *queue)
{
    PathVisit visit;

    visit.queue = queue;
    visit.goal_found = false;
    cell.x++;
    if (cell.x < ROOM_SIZE)
        visit = path_visit_cell(cell, goal_index, SIDE_WEST, zero, visit.queue);
    if (!visit.goal_found && cell.x >= 2) {
        cell.x -= 2;
        visit = path_visit_cell(cell, goal_index, SIDE_EAST, zero, visit.queue);
    }
    return visit;
}

/* 4b67 Occupancy code of an empty tile: blocked, exit, floor plate or free */
OccupancyCode tile_to_occupancy(uint8_t tile)
{
    if (tile_property_table[tile].graphic & SIGN_BIT)
        return OCC_BLOCKED;
    if (tile < TILE_FIRST_FLOOR)
        return OCC_EXIT;
    if (tile >= TILE_TOGGLE && tile < TILE_TOGGLE_END)
        return OCC_TOGGLE_TILE;
    return OCC_FREE;
}

/* 4b98 Occupancy map of the room from its tiles, figures and fixtures */
void rebuild_occupancy_grid(void)
{
    RoomObject *fixture = room_fixtures;
    uint8_t code, type;
    int16_t i, index;

    for (i = 0; i < ROOM_CELL_COUNT; i++)
        occupancy_map[i] = tile_to_occupancy(room_tiles[i]);
    for (i = 0; i < HERO_COUNT; i++)
        occupancy_mark_actor(OCC_ACTOR + i, 0, (Actor *)&heroes[i]);
    for (i = 0; i < MONSTER_SLOTS; i++)
        if (!IS_FREE_SLOT(monster_actors[i]))
            occupancy_mark_actor(OCC_ACTOR + ACTOR_FIRST_MONSTER + i, 0, (Actor *)monster_actors[i]);
    code = OCC_FIXTURE;
    for (i = fixture_count; i >= 0; i--, fixture++, code++) {
        type = fixture->gfx_other & GFX_TYPE_MASK;
        if (type == GFX_FIRST_FURNITURE)    /* one can walk over this one */
            continue;
        index = (fixture->cell_xy & CELL_LOW_NIBBLE) * ROOM_SIZE + (fixture->cell_xy >> 4);
        occupancy_map[index] = code;
        if (type < GFX_ONE_CELL)            /* covers the cell to the west too, or to the north if flipped */
            occupancy_map[index - (fixture->gfx_other & GFX_FLIPPED ? ROOM_SIZE : 1)] = code;
    }
}

/* 4c26 Marks the cell of a figure that is in the room */
#pragma argsused
void occupancy_mark_actor(OccupancyCode code, uint8_t zero, Actor *actor)
{
    if (ON_MAP(actor->cell) && !(actor->cell.y & NOT_THERE))
        occupancy_map[CELL_INDEX(actor->cell)] = code;
}
