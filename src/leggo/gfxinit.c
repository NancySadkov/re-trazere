/* Tables that are computed once at program start, the mouse pointer for CGA and Tandy,
   and the items that lie in the dungeons of a new game. */
#include "leg.h"

/* bit_reverse_table[n] = n with its 8 bits mirrored */
static void init_bit_reverse_table(void)
{
    uint16_t value;
    uint8_t rest, reversed, i;

    for (value = 0; value < sizeof(bit_reverse_table); value++) {
        rest = value;
        reversed = 0;
        for (i = 0; i < 8; i++) {
            reversed = (reversed << 1) | (rest & 1);
            rest >>= 1;
        }
        bit_reverse_table[value] = reversed;
    }
}

/* No mixed spells, no runes used, no spell programs */
static void init_spells(void)
{
    int16_t i;

    for (i = 0; i < 2 * EFFECT_RUNE_WORDS; i++) rune_use_counters[i] = 0;
    for (i = 0; i < MIXED_SPELL_SLOTS; i++) {
        prepared_spells[i] = NO_ADDRESS(Rune);
        prepared_spell_charges[i] = 0;
    }
    for (i = 0; i < NODE_LISTS; i++) missile_spell_nodes[i] = continuous_spell_nodes[i] = NO_ADDRESS(SpellProgram);
    spell_node_free_list = NO_ADDRESS(SpellNode);
    spell_node_heap_top = (SpellNode *)node_pool;
}

/* Screen offsets of the floor cells in drawing order */
static void init_cell_offsets(void)
{
    PixelAddress address;
    int16_t row, col;

    for (row = ROOM_LAST; row >= 0; row--)
        for (col = ROOM_LAST; col >= 0; col--) {
            address = pixel_to_offset((col - row) * CELL_HALF_WIDTH + ROOM_ORIGIN_X, (row + col) * CELL_HALF_HEIGHT + ROOM_ORIGIN_Y);
            cell_screen_offsets[diagonal_start[row + col] + col] = address.offset;
        }
}

static void copy_words(uint16_t far *target, uint16_t far *source, uint16_t words)
{
    while (words--) *target++ = *source++;
}

/* The CGA pointer exists four times, each copy 2 bits (one pixel) further right than the one before; here three are made from the first.
   The second half of the colour table is a copy of the first */
static void init_cga(void)
{
    uint8_t far *source = pointer_sprite_tandy_cga;
    uint8_t far *target = (uint8_t far *)pointer_planes_ega;            /* directly behind the first pointer */
    uint8_t first, second, third, rows_left;

    for (rows_left = CGA_POINTER_ROWS; rows_left; rows_left--) {
        first = *source++;
        second = *source++;
        third = *source++;
        *target++ = (first >> 2) | (third << 6);
        *target++ = (second >> 2) | (first << 6);
        *target++ = (third >> 2) | (second << 6);
    }
    copy_words(FARPTR(uint16_t, SEG_BACK_BUFFER, CGA_TABLE_PLANE1), FARPTR(uint16_t, SEG_BACK_BUFFER, 0), CGA_TABLE_WORDS);
}

/* Puts the items of the list that stands in room_templates before the first level is loaded into their rooms */
static void place_initial_items(void)
{
    InitialItem *item;

    for (item = (InitialItem *)room_templates; !(item->dungeon_level & SIGN_BIT); item++) {
        dungeon_level = item->dungeon_level & CELL_LOW_NIBBLE;
        dungeon_index = item->dungeon_level >> 4;
        room_map_y = item->map_xy & MAP_LAST_ROW;
        room_map_x = item->map_xy >> 4;
        floor_open_room_record();
        floor_add_item(item->cell_xy, item->item, 1);
        floor_items_size += ((FloorRecord *)(floor_items_db + floor_items_size))->size;
    }
}

/* 6a6d Everything that is prepared once at program start */
void init_tables_and_spell_pools(void)
{
    draw_target_segment = SEG_BACK_BUFFER;
    init_bit_reverse_table();
    init_spells();
    init_cell_offsets();
    if (video_type == VIDEO_CGA) init_cga();
    else if (video_type < VIDEO_FIRST_PLANAR)
        copy_words((uint16_t far *)pointer_sprite_tandy_cga, &pointer_sprite_tandy_src, TANDY_POINTER_WORDS);
    place_initial_items();
}

/* 6cd0 Mirrors 16 pixels */
uint16_t reverse_word_bits(uint16_t bits)
{
    return WORD(bit_reverse_table[LOW(bits)], bit_reverse_table[HIGH(bits)]);
}
