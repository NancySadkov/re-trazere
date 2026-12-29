/* Builds the tiles, doors and furniture of a room: fixed rooms from the templates of the level file, */
/* random corridor rooms and the wilderness battlefield. */
#include "leg.h"

/* Room tables and random numbers depend on the place only: the same room always looks the same.
   seed_room_random also tells how many numbers (minus 1) are thrown away first; returns the last one */
static uint8_t start_room_random(bool8 odd_state)
{
    int16_t left = seed_room_random();
    uint8_t last;

    if (odd_state)
        room_rng_state |= 2;
    do
        last = seeded_random_byte();
    while (--left >= 0);
    return last;
}

/* 551f */
void build_fixed_room(uint16_t room_word)
{
    load_room_template(room_word);
    shape_wall_tiles();
}

/* Void walls beside this tile stay closed: its colour map has bit7 set and is not ff (random) */
static bool8 keeps_void_closed(uint8_t tile)
{
    uint8_t colour_map = tile_property_table[tile].colour_map;

    return (colour_map & TILE_KEEPS_UNDERLAY) && colour_map != TILE_COLOUR_RANDOM;
}

/* 5522 Gives every solid wall the shape that fits the tiles to the left, above and, if both are walls, diagonally */
void shape_wall_tiles(void)
{
    int16_t cell, above, column;
    uint8_t shape, tile;

    column = ROOM_LAST;
    for (cell = ROOM_LAST_CELL; cell >= 0; cell--) {
        if (room_tiles[cell] == TILE_VOID) {
            shape = TILE_VOID;
            if (column == 0)
                shape = TILE_WALL_OPEN_LEFT;
            else {
                tile = room_tiles[cell - 1];
                if (tile != TILE_VOID)
                    shape = keeps_void_closed(tile) ? TILE_WALL_VOID_LEFT : TILE_WALL_OPEN_LEFT;
            }

            /* Original bug: the first row looks at cell 0, and cell 0 itself (like the diagonal below) before the map */
            above = cell - ROOM_SIZE;
            if (cell > 0 && above < 0)
                above = 0;
            tile = room_tiles[above];
            if (tile != TILE_VOID) {
                if (shape == TILE_VOID)
                    shape = TILE_WALL_OPEN_ABOVE;
                shape += keeps_void_closed(tile) ? 1 : 2;
            }

            if (shape == TILE_VOID) {
                tile = room_tiles[cell - ROOM_SIZE - 1];
                if (tile != TILE_VOID)
                    shape += keeps_void_closed(tile) ? 1 : 2;
            }
            room_tiles[cell] = shape;
        }
        if (--column < 0)
            column = ROOM_LAST;
    }
}

/* Copies the tiles of a template, mirrored and transposed by the bits of the room word */
static void copy_template_tiles(RoomTemplate *layout, uint16_t room_word)
{
    int16_t row, column, to_row, to_column, swap;

    for (row = 0; row < ROOM_SIZE; row++)
        for (column = 0; column < ROOM_SIZE; column++) {
            to_row = room_word & ROOM_FLIP_Y ? ROOM_LAST - row : row;
            to_column = room_word & ROOM_FLIP_X ? ROOM_LAST - column : column;
            if (room_word & ROOM_TRANSPOSE) {
                swap = to_row;
                to_row = to_column;
                to_column = swap;
            }
            room_tiles[to_row * ROOM_SIZE + to_column] = layout->tiles[row * ROOM_SIZE + column];
        }
}

/* Appends an object to a list whose number of entries - 1 is in *last_index */
static void append_room_object(RoomObject *list, uint16_t *last_index, uint8_t cell_xy, uint8_t gfx)
{
    RoomObject *object = list + ++*last_index;

    object->cell_xy = cell_xy;
    object->gfx = gfx;
    object->gfx_other = gfx;
    object->state = 0;
}

/* 55d3 Tiles, furniture and doors of a fixed room. room_word: template number and the ROOM_ bits */
void load_room_template(uint16_t room_word)
{
    RoomTemplate *layout = &room_templates[room_word & ROOM_TEMPLATE_MASK];
    TemplateObject *object = layout->objects;
    PlacedObject placed;
    FurnitureRoll roll;
    int16_t left;
    uint8_t gfx, type;

    copy_template_tiles(layout, room_word);
    start_room_random(true);
    fixture_count = COUNT_NONE;
    door_count = COUNT_NONE;

    for (left = OBJ_PER_TEMPLATE; left != 0; left--, object++) {
        if (object->cell_xy == 0 && object->gfx == 0)
            break;
        gfx = object->gfx;
        type = gfx & GFX_TYPE_MASK;
        if (type >= GFX_LOCKED_DOOR && (room_word & ROOM_TRANSFORMED))
            gfx = (gfx & GFX_FLIPPED) | (type - GFX_LOCKED_DELTA);      /* only untransformed rooms have locked doors */
        placed = transform_object(object->cell_xy, gfx, (uint8_t)room_word);
        if (room_word & ROOM_RANDOM_FURNITURE) {
            roll = randomise_furniture(placed.cell_xy, placed.gfx);
            if (roll.dropped)
                continue;
            placed.cell_xy = roll.cell_xy;
            placed.gfx = roll.gfx;
        }
        type = placed.gfx & GFX_TYPE_MASK;
        if (type == 0)
            continue;
        if (type >= GFX_FIRST_FURNITURE && type < GFX_LOCKED_DOOR)
            append_room_object(room_fixtures, &fixture_count, placed.cell_xy, placed.gfx);
        else
            append_room_object(room_doors, &door_count, placed.cell_xy, placed.gfx);
    }
}

/* Is there no free floor for the second cell of a piece? It lies below, or to the right of a flipped piece */
static bool8 is_second_cell_blocked(uint8_t cell_xy, uint8_t gfx)
{
    uint8_t x = cell_xy >> 4;
    uint8_t y = cell_xy & CELL_LOW_NIBBLE;

    if (gfx & GFX_FLIPPED)
        x++;
    else
        y++;
    return x >= ROOM_SIZE || y >= ROOM_SIZE || (tile_to_occupancy(room_tiles[y * ROOM_SIZE + x]) & SIGN_BIT);
}

/* 56a4 Replaces a piece of furniture by a random one of the same size class from the table of the dungeon, or drops it.
   Doors are left alone */
FurnitureRoll randomise_furniture(uint8_t cell_xy, uint8_t gfx)
{
    FurnitureRoll roll;
    uint8_t type = gfx & GFX_TYPE_MASK;
    uint8_t new_type;
    uint16_t entry;

    roll.cell_xy = cell_xy;
    roll.gfx = gfx;
    roll.dropped = false;
    if (type < GFX_FIRST_FURNITURE)
        return roll;
    if (!(seeded_random_byte() & FURNITURE_KEEP_MASK)) {
        roll.cell_xy = 0;
        roll.dropped = true;
        return roll;
    }
    entry = dungeon_index * (FURNITURE_TYPE_MASK + 1) + (seeded_random_byte() & FURNITURE_TYPE_MASK);
    new_type = type < GFX_ONE_CELL ? furniture_small_by_dungeon[entry] : furniture_large_by_dungeon[entry];
    if (new_type == GFX_NONE) {
        roll.dropped = true;
        return roll;
    }
    roll.gfx = (gfx & GFX_FLIPPED) | new_type;
    if (new_type >= GFX_ONE_CELL && (seeded_random_byte() & 8))
        roll.gfx ^= GFX_FLIPPED;
    if (object_frames[new_type].flags & FRAME_TWO_CELLS)
        roll.dropped = is_second_cell_blocked(cell_xy, roll.gfx);
    return roll;
}

/* 5888 Mirrors and transposes the cell of an object. Two-cell objects are named by one of their cells: when they are
   mirrored along their length the other one takes its place */
PlacedObject transform_object(uint8_t cell_xy, uint8_t gfx, uint8_t transform)
{
    PlacedObject placed;
    uint8_t x = cell_xy >> 4;
    uint8_t y = cell_xy & CELL_LOW_NIBBLE;
    uint8_t swap;
    uint8_t type = gfx & GFX_TYPE_MASK;
    bool8 is_door = type < GFX_FIRST_FURNITURE;
    bool8 is_flipped = (gfx & GFX_FLIPPED) != 0;

    if (transform & ROOM_FLIP_Y) {
        y = ROOM_LAST - y;
        if (is_door && !is_flipped)
            y--;
        else if (!is_door && type < GFX_ONE_CELL && is_flipped)
            y++;
    }
    if (transform & ROOM_FLIP_X) {
        x = ROOM_LAST - x;
        if (is_door && is_flipped)
            x--;
        else if (!is_door && type < GFX_ONE_CELL && !is_flipped)
            x++;
    }
    if (transform & ROOM_TRANSPOSE) {
        swap = x;
        x = y;
        y = swap;
        gfx ^= GFX_FLIPPED;
    }
    placed.cell_xy = (x << 4) | y;
    placed.gfx = gfx;
    return placed;
}

/* 58f0 */
void get_corridor_exits_here(void)
{
    get_corridor_exits(room_map_x, room_map_y);
}

/* 58f8 Exit masks of a corridor square, taken from its four neighbours */
void get_corridor_exits(int16_t map_x, int16_t map_y)
{
    corridor_exits[SIDE_WEST] = get_neighbour_exit_mask(map_x - 1, SIDE_WEST, map_y);
    corridor_exits[SIDE_SOUTH] = get_neighbour_exit_mask(map_x, SIDE_SOUTH, map_y + 1);
    corridor_exits[SIDE_EAST] = get_neighbour_exit_mask(map_x + 1, SIDE_EAST, map_y);
    corridor_exits[SIDE_NORTH] = get_neighbour_exit_mask(map_x, SIDE_NORTH, map_y - 1);
}

/* 5929 Exits towards the square map_x, map_y that lies on the given side: bits 7-2 positions, bits 1-0 kind of door,
   0 nothing there. The template number of an untransformed fixed room is noted, its doors are the same as ours */
uint8_t get_neighbour_exit_mask(uint16_t map_x, Side side, uint16_t map_y)
{
    uint16_t square;
    uint8_t template_and_flips, template_no, side_code, mask, mirrored;
    int16_t i;

    if ((map_x | map_y) >= MAP_SIZE)
        return 0;
    square = level_room_map[map_y * MAP_SIZE + map_x];
    if (LOW(square) & SIGN_BIT)                             /* corridor or empty; a set bit in empty_squares: empty */
        return (SWAP(empty_squares[map_y]) & (SIGN_BIT_WORD >> map_x)) ? 0 : EXITS_CORRIDOR;

    template_and_flips = HIGH(square);
    template_no = template_and_flips & ROOM_TEMPLATE_MASK;
    if (template_no == template_and_flips)
        random_room_door_locks[side] = template_no;
    side_code = transform_side_map[((template_and_flips >> 3) & TRANSFORM_ROW_MASK) + (side ^ 2)] + template_no * 4;
    mask = template_exit_masks[side_code & EXIT_INDEX_MASK];
    if (!(side_code & SIGN_BIT))
        return mask;
    mirrored = mask & DOOR_KIND_MASK;                   /* the positions run in the other direction */
    for (i = 0; i < EXIT_POSITIONS; i++)
        if (mask & (EXIT_BIT_FIRST >> i))
            mirrored |= EXIT_BIT_LAST << i;
    return mirrored;
}

/* Random coordinate of the inner battlefield, 2-9; the caller rejects 8 and 9 */
static uint8_t random_field_coordinate(void)
{
    return (seeded_random_byte() & 7) + 2;
}

/* Up to 16 solid blocks on the battlefield */
static void place_battlefield_blocks(void)
{
    int16_t left;
    uint8_t x, y, cell;

    for (left = (seeded_random_byte() & SCENERY_ROLL_MASK) + 1; left != 0; left--) {
        x = random_field_coordinate();
        if (x >= ROOM_INNER)
            continue;
        y = random_field_coordinate();
        if (y >= ROOM_INNER)
            continue;
        cell = y * ROOM_SIZE + x;
        room_tiles[cell] = TILE_VOID;
        occupancy_map[cell] = OCC_BLOCKED;
    }
}

/* One try to place a piece of scenery on free cells of the battlefield. Returns true if it was placed */
static bool8 place_scenery(void)
{
    uint8_t x, y, cell, second_cell, gfx, type;

    x = random_field_coordinate();
    if (x >= ROOM_INNER)
        return false;
    y = random_field_coordinate();
    if (y >= ROOM_INNER)
        return false;
    cell = y * ROOM_SIZE + x;
    if (occupancy_map[cell] != OCC_FREE)
        return false;
    gfx = seeded_random_byte() & GFX_FLIPPED;
    type = wilderness_scenery[seeded_random_byte() & sizeof(wilderness_scenery) - 1];
    gfx |= type;
    if (type < GFX_ONE_CELL) {
        second_cell = cell - (gfx & GFX_FLIPPED ? ROOM_SIZE : 1);
        if (second_cell < 2 * ROOM_SIZE || second_cell % ROOM_SIZE < 2 || occupancy_map[second_cell] != OCC_FREE)
            return false;
        occupancy_map[second_cell] = OCC_BLOCKED;
    }
    occupancy_map[cell] = OCC_BLOCKED;
    append_room_object(room_fixtures, &fixture_count, (x << 4) | y, gfx);
    return true;
}

/* 59aa An open field with exits on all edges, random blocks and scenery */
void build_wilderness_battlefield(void)
{
    int16_t i, x, y, tries, pieces_left;

    start_room_random(false);
    door_count = COUNT_NONE;
    fixture_count = COUNT_NONE;
    for (i = 0; i < ROOM_CELL_COUNT; i++) {
        room_tiles[i] = 0;
        occupancy_map[i] = OCC_FREE;
    }
    for (y = 1; y <= ROOM_INNER; y++)
        for (x = 1; x <= ROOM_INNER; x++)
            room_tiles[y * ROOM_SIZE + x] = TILE_BATTLE_FLOOR;
    for (i = 2; i < 2 + EXIT_POSITIONS; i++) {
        room_tiles[i] = TILE_BATTLE_EXIT;
        room_tiles[ROOM_ROW9_OFFSET + i] = TILE_BATTLE_EXIT;
        room_tiles[i * ROOM_SIZE] = TILE_BATTLE_EXIT;
        room_tiles[i * ROOM_SIZE + ROOM_LAST] = TILE_BATTLE_EXIT;
    }
    place_battlefield_blocks();

    pieces_left = SCENERY_LAST + 1;
    for (tries = (seeded_random_byte() & SCENERY_TRIES_MASK) + SCENERY_TRIES_MIN; tries >= 0; tries--)
        if (place_scenery() && --pieces_left == 0)
            break;
    shape_wall_tiles();
}

/* One piece of furniture somewhere on the inner 3 x 3 cells of a corridor room */
static void place_corridor_furniture(void)
{
    uint8_t type, gfx, x, y;

    type = corridor_furniture_by_dungeon[dungeon_index * 8 + (seeded_random_byte() & 7)];
    gfx = (seeded_random_byte() & GFX_FLIPPED) | type;
    y = seeded_random_byte() & 3;
    if (y == 3)
        y = 0;
    x = seeded_random_byte() & CORRIDOR_FURNITURE_MASK;
    if (x == CORRIDOR_FURNITURE_MASK)
        x = 0;
    room_fixtures[0].gfx = gfx;
    room_fixtures[0].gfx_other = gfx;
    room_fixtures[0].cell_xy = CORRIDOR_FURNITURE_CELL + x + y;     /* the state is not set */
    fixture_count = 0;
}

static void lay_corridor_floor(uint8_t *cells, int16_t count)
{
    while (count-- != 0)
        room_tiles[*cells++] = TILE_CORRIDOR_FLOOR;
}

/* Floor of one arm of a corridor room. Exits next to the corners make it wider there, more so if there are doors */
static void lay_corridor_arm(Side side, uint8_t exits)
{
    uint8_t *corners = &corridor_corner_cells[(SIDE_WEST - side) * 8];  /* west first, north last */

    lay_corridor_floor(&corridor_arm_cells[side * CORRIDOR_ARM_CELLS], CORRIDOR_ARM_CELLS);
    if (exits & DOOR_KIND_MASK) {
        if (exits & EXIT_BIT_FIRST)
            lay_corridor_floor(corners, 4);
        else if (exits & EXIT_BIT_SECOND)
            lay_corridor_floor(corners + 2, 2);
        if (exits & EXIT_BIT_LAST)
            lay_corridor_floor(corners + 4, 4);
        else if (exits & EXIT_BIT_FIFTH)
            lay_corridor_floor(corners + 6, 2);
    } else {
        if (exits & EXIT_BIT_FIRST)
            lay_corridor_floor(corners + 2, 2);
        if (exits & EXIT_BIT_LAST)
            lay_corridor_floor(corners + 6, 2);
    }
}

/* A door for every exit of one side; the kind of door 1-3 gives the types 2-4 */
static void place_corridor_doors(Side side, uint8_t exits)
{
    uint16_t start = corridor_door_start[side];
    uint8_t cell_xy = HIGH(start);
    uint8_t gfx = LOW(start) | ((exits & DOOR_KIND_MASK) + 1);
    uint8_t step = side & 1 ? 1 : PACKED_COLUMN_STEP;
    int16_t i;

    for (i = 0; i < EXIT_POSITIONS; i++, cell_xy += step)
        if (exits & (EXIT_BIT_FIRST >> i))
            append_room_object(room_doors, &door_count, cell_xy, gfx);
}

/* Turns the edge cells of the exits into exit tiles */
static void place_corridor_exits(Side side, uint8_t exits)
{
    uint8_t cell = corridor_edge_start[side];
    uint8_t step = side & 1 ? ROOM_SIZE : 1;
    int16_t i;

    for (i = 0; i < EXIT_POSITIONS; i++, cell += step)
        if (exits & (EXIT_BIT_FIRST >> i))
            room_tiles[cell] = TILE_EXIT_FIRST;
}

/* 5adc A random corridor or junction: the centre, an arm for every side with exits, doors, 3/4 chance of one piece of furniture */
void build_corridor_room(void)
{
    AdjoiningDoor adjoining;
    RoomObject *door;
    uint8_t random, exits;
    uint16_t left;
    int16_t i, side;

    random = start_room_random(false);
    door_count = COUNT_NONE;
    fixture_count = COUNT_NONE;
    for (i = 0; i < 4; i++)
        random_room_door_locks[i] = DOOR_NOT_CHOSEN;
    if (random & CORRIDOR_FURNITURE_MASK)
        place_corridor_furniture();
    get_corridor_exits_here();

    for (i = 0; i < ROOM_CELL_COUNT; i++)
        room_tiles[i] = 0;
    lay_corridor_floor(corridor_centre_cells, CORRIDOR_CENTRE_LAST + 1);
    for (side = SIDE_WEST; side >= SIDE_NORTH; side--) {
        exits = corridor_exits[side];
        if (exits == 0)
            continue;
        lay_corridor_arm(side, exits);
        if (exits & DOOR_KIND_MASK)
            place_corridor_doors(side, exits);
        place_corridor_exits(side, exits);
    }

    /* the doors to fixed rooms look as they do from the other side */
    for (left = door_count + 1, door = room_doors; left != 0; left--, door++) {
        adjoining = find_adjoining_door_record(door);
        if (!adjoining.not_found) {
            door->gfx = adjoining.object->gfx;
            door->gfx_other = adjoining.object->gfx;
        }
    }
}

/* 5c87 Finds the door of a corridor room in the template of the neighbouring fixed room, so that both share one state */
AdjoiningDoor find_adjoining_door_record(RoomObject *door)
{
    AdjoiningDoor adjoining;
    Side side;
    uint8_t cell_xy = door->cell_xy;
    int16_t left;

    if ((cell_xy & CELL_LOW_NIBBLE) == 0)
        side = SIDE_NORTH;
    else if ((cell_xy & CELL_LOW_NIBBLE) == ROOM_INNER)
        side = SIDE_SOUTH;
    else if ((cell_xy & CELL_HIGH_NIBBLE) == 0)
        side = SIDE_WEST;
    else
        side = SIDE_EAST;

    adjoining.not_found = true;
    adjoining.object = DATA_PTR(TemplateObject, side);          /* not an object: the register still holds the side */
    adjoining.template_no = random_room_door_locks[side];
    if (adjoining.template_no & SIGN_BIT)
        return adjoining;                               /* no fixed room there */
    cell_xy ^= door_other_side_xor[side];
    adjoining.object = room_templates[adjoining.template_no].objects;
    for (left = OBJ_PER_TEMPLATE; left != 0; left--, adjoining.object++)
        if (adjoining.object->cell_xy == cell_xy) {
            adjoining.not_found = false;
            break;
        }
    return adjoining;
}
