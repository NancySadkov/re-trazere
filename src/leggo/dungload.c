/* Loads the pictures of the current dungeon: doors and furniture (F?.PAC), floor shapes (TILES2.PAC, TILESX.PAC).
   Both are put together from a common part and a part that depends on the dungeon. */
#include "leg.h"

/* 2016 Loads doors and furniture; the dungeon picks one of two files and two blocks of the common file */
void load_dungeon_fixture_gfx(void)
{
    uint16_t kind, i;
    uint16_t far *src, far *dst;

    require_game_disk();
    kind = dungeon_index;
    if (kind >= FIXTURE_SET_COUNT) kind = FIXTURE_SET_COUNT - 1;
    path_fixture_pac[6] = dungeon_fixture_file_digit[kind];
    load_packed_file((char *)path_fixture_pac, (uint8_t far *)object_frames);
    path_fixture_pac[6] = FIXTURE_FILE_COMMON;
    load_packed_file((char *)path_fixture_pac, FARPTR(uint8_t, work_buffer_segment, 0));

    src = FARPTR(uint16_t, work_buffer_segment, 0);
    dst = FARPTR(uint16_t, SEG_OBJECT_GFX, FIXTURE_COMMON_DEST);
    for (i = FIXTURE_COMMON_WORDS; i; i--) *dst++ = *src++;
    dst = copy_fixture_variant_block(fixture_variant_block_a[kind], (uint8_t far *)src, FIXTURE_BLOCK_A_WORDS, dst);
    copy_fixture_variant_block(fixture_variant_block_b[kind], (uint8_t far *)src + FIXTURE_BLOCKS_B, FIXTURE_BLOCK_B_WORDS, dst);
}

/* 207f Copies block number variant; returns the address after the copy */
uint16_t far *copy_fixture_variant_block(uint8_t variant, uint8_t far *src, uint16_t word_count, uint16_t far *dst)
{
    uint16_t far *from = (uint16_t far *)(src + variant * FIXTURE_BLOCK_BYTES);

    for (; word_count; word_count--) *dst++ = *from++;
    return dst;
}

/* 20a3 Loads the floor shapes, then the shapes and floor code tables of the dungeon set (dungeons after the last set use set 0) */
void load_dungeon_tile_gfx(void)
{
    uint16_t kind, i;
    uint16_t far *src, far *dst;

    check_cheat_name();
    load_packed_file((char *)path_tiles_pac, (uint8_t far *)floor_diamond_mask);
    load_packed_file((char *)path_tiles_extra_pac, FARPTR(uint8_t, work_buffer_segment, 0));
    kind = dungeon_index;
    if (kind >= TILE_SET_COUNT) kind = 0;
    dst = FARPTR(uint16_t, SEG_TILES, TILE_SHAPES_DEST);
    src = FARPTR(uint16_t, work_buffer_segment, kind * TILE_SHAPE_BYTES);
    for (i = TILE_SHAPE_WORDS; i; i--) *dst++ = *src++;
    src = FARPTR(uint16_t, work_buffer_segment, TILE_CODES + kind * TILE_CODE_BYTES);
    for (i = TILE_CODE_WORDS; i; i--) *dst++ = *src++;
}
