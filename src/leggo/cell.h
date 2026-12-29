/* Cells of the 10 x 10 room, for the modules that move heroes and monsters */
#define NOT_THERE 0x80                                      /* bit of Cell.x: not in the room (yet); of Cell.y: dead */
#define ON_MAP(cell) (!((cell).x & NOT_THERE))
#define SAME_CELL(a, b) ((a).x == (b).x && (a).y == (b).y)
#define PACKED_XY(cell) ((uint8_t)((cell).x << 4 | (cell).y))
#define CELL_INDEX(cell) ((cell).y * ROOM_SIZE + (cell).x)
#define TILE_AT(cell) room_tiles[(uint8_t)CELL_INDEX(cell)]
#define IS_MONSTER(actor_index) ((actor_index) >= ACTOR_FIRST_MONSTER)
#define IS_FREE_SLOT(monster) (DATA_OFFSET(monster) == NO_POINTER)
