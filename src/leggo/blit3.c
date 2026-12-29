/* Blitters for pictures with three planes: every source colour is replaced through the current colour map.
   Also the colour maps themselves and the floor cells, which use the same expansion. */
#include "leg.h"

/* Both segments change during a blit, so the target is addressed through ES, loaded once per word. */
typedef ES_PTR(PlanarWords) TargetWords;
typedef ES_PTR(PlanarBytes) TargetBytes;

#define REVERSED(w) (((uint16_t)bit_reverse_table[LOW(w)] << 8) | bit_reverse_table[HIGH(w)])

/* The planes of the palette colour behind each source colour: ffff = plane set. colours[1] is the replacement of the outline */
typedef PlaneWords ColourPlanes[8];

/* Adds the pixels of one source colour to the four planes */
#define ADD_COLOUR(mask, colour) \
    if ((pixels = (mask)) != 0) { \
        out.plane0 |= pixels & colours[colour].plane0; \
        out.plane1 |= pixels & colours[colour].plane1; \
        out.plane2 |= pixels & colours[colour].plane2; \
        out.plane3 |= pixels & colours[colour].plane3; \
    }

/* 16 source pixels in.plane0-2 to the palette colours in out.plane0-3. Colour 0 is transparent, 1 the outline */
#define EXPAND_PIXELS() \
    out.plane0 = out.plane1 = out.plane3 = 0; \
    out.plane2 = in.plane0 & ~(in.plane1 | in.plane2); \
    if ((group = in.plane1 & ~in.plane2) != 0) { \
        ADD_COLOUR(group & ~in.plane0, 2) \
        ADD_COLOUR(group & in.plane0, 3) \
    } \
    if (in.plane2) { \
        ADD_COLOUR(in.plane2 & ~(in.plane0 | in.plane1), 4) \
        ADD_COLOUR(in.plane2 & in.plane0 & ~in.plane1, 5) \
        ADD_COLOUR(in.plane2 & in.plane1 & ~in.plane0, 6) \
        ADD_COLOUR(in.plane2 & in.plane1 & in.plane0, 7) \
    }

/* What recolour_outline does: pixels that are only in plane 2 get the planes of colours[1] */
#define REPLACE_OUTLINE() \
    if ((pixels = out.plane2 & ~(out.plane0 | out.plane1 | out.plane3)) != 0) { \
        out.plane0 |= pixels & colours[1].plane0; \
        out.plane1 |= pixels & colours[1].plane1; \
        out.plane2 = (out.plane2 & ~pixels) | (pixels & colours[1].plane2); \
        out.plane3 |= pixels & colours[1].plane3; \
    }

/* Moves one plane right by `bit` pixels. A word holds the left 8 pixels in its low byte: the pixels that leave it on the right
   come out in the low byte of the rotated word and wait in `carry` for the next word */
#define SHIFT_PLANE(plane, carry) \
    pixels = (plane >> bit) | (plane << back); \
    plane = (pixels & stay) | carry; \
    carry = pixels & leave;

/* Places of the stubs behind the first one, 74e3 */
#define STUB_COLOUR_0  0x4
#define STUB_COLOUR_1  0x2
#define STUB_COLOUR_2  0x9
#define STUB_COLOUR_3  0x0
#define STUB_COLOUR_4  0xe
#define STUB_COLOUR_5  0xc
#define STUB_COLOUR_6  0x7
#define STUB_COLOUR_7  0x5
#define STUB_COLOUR_8  0x13
#define STUB_COLOUR_9  0x11
#define STUB_COLOUR_10 0x18
#define STUB_COLOUR_11 0x16
#define STUB_COLOUR_12 0x1f
#define STUB_COLOUR_13 0x1d
#define STUB_COLOUR_14 0x26
#define BRIGHT(colour) (PLANE3_BIT | (colour))              /* colours 8-15 */

/* Palette colour (bit n = plane n) that a patched call operand stands for. The operand is the low byte of the distance to one of
   the routines that stood at 74e3-750f; colour_stub_offsets holds their places for the 16 logical colours */
static uint8_t palette_colour(uint8_t call_operand, uint8_t first_stub)
{
    switch ((uint8_t)(call_operand - first_stub)) {
    case STUB_COLOUR_1:   return 1;
    case STUB_COLOUR_0:   return 0;
    case STUB_COLOUR_2:   return 2;
    case STUB_COLOUR_3:   return 3;
    case STUB_COLOUR_4:   return 4;
    case STUB_COLOUR_5:   return 5;
    case STUB_COLOUR_6:   return 6;
    case STUB_COLOUR_7:   return 7;
    case STUB_COLOUR_8:   return BRIGHT(0);
    case STUB_COLOUR_9:   return BRIGHT(1);
    case STUB_COLOUR_10:  return BRIGHT(2);
    case STUB_COLOUR_11:  return BRIGHT(3);
    case STUB_COLOUR_12:  return BRIGHT(4);
    case STUB_COLOUR_13:  return BRIGHT(5);
    case STUB_COLOUR_14:  return BRIGHT(6);
    default:              return BRIGHT(7);                      /* stub 24h */
    }
}

static void set_planes(PlaneWords far *planes, uint8_t colour)
{
    planes->plane0 = colour & PLANE0_BIT ? WORD_ALL_PIXELS : 0;
    planes->plane1 = colour & PLANE1_BIT ? WORD_ALL_PIXELS : 0;
    planes->plane2 = colour & PLANE2_BIT ? WORD_ALL_PIXELS : 0;
    planes->plane3 = colour & PLANE3_BIT ? WORD_ALL_PIXELS : 0;
}

/* Prepares the current colour map for EXPAND_PIXELS and the outline colour for REPLACE_OUTLINE */
static void get_colour_planes(PlaneWords far *colours)
{
    set_planes(colours + 1, outline_colour_bits);
    set_planes(colours + 2, palette_colour(colour_2_call_operand, STUB_CALL_COLOUR_2));
    set_planes(colours + 3, palette_colour(colour_3_call_operand, STUB_CALL_COLOUR_3));
    set_planes(colours + 4, palette_colour(colour_4_call_operand, STUB_CALL_COLOUR_4));
    set_planes(colours + 5, palette_colour(colour_5_call_operand, STUB_CALL_COLOUR_5));
    set_planes(colours + 6, palette_colour(colour_6_call_operand, STUB_CALL_COLOUR_6));
    set_planes(colours + 7, palette_colour(colour_7_call_operand, STUB_CALL_COLOUR_7));
}

/* Must REPLACE_OUTLINE follow EXPAND_PIXELS? The original patched the RET at the end of expand_3plane_word for this */
static bool8 outline_replaced(void)
{
    return expand_end_or_outline_hook != OPCODE_RET && outline_colour_bits != OUTLINE_UNCHANGED;
}

/* The common part of the blitters: `target_offset` is the first byte, `bit` the pixel in it, `row_step` the distance of the
   rows in the target (negative = upwards). `mirrored` turns every row round */
static void draw_pixels3(uint8_t far *image, Segment target_segment, Offset target_offset, uint16_t bit, uint8_t width_words, uint8_t rows, int16_t row_step, bool8 mirrored)
{
    register TargetWords target;
    register uint16_t pixels;
    uint16_t group, words_left, keep;
    PlaneWords out, carry;
    ColourPlanes colours;
    Pixels3 in;
    Pixels3 far *source;
    uint16_t back = WORD_BITS - bit, leave = BYTE_ALL_PIXELS & ~(BYTE_ALL_PIXELS >> bit), stay = ~leave;
    int16_t source_step = mirrored ? -1 : 1;
    bool8 outline = outline_replaced();

    get_colour_planes(colours);
    if (mirrored) image += (width_words - 1) * sizeof(Pixels3);
    do {
        source = (Pixels3 far *)image;
        target = ES_PTR_AT(PlanarWords, target_offset);
        carry.plane0 = carry.plane1 = carry.plane2 = carry.plane3 = 0;
        words_left = width_words;
        do {
            in.plane0 = source->plane0;
            in.plane1 = source->plane1;
            in.plane2 = source->plane2;
            if (in.plane0 | in.plane1 | in.plane2 | carry.plane0 | carry.plane1 | carry.plane2 | carry.plane3) {
                if (mirrored) {
                    in.plane0 = REVERSED(in.plane0);
                    in.plane1 = REVERSED(in.plane1);
                    in.plane2 = REVERSED(in.plane2);
                }
                EXPAND_PIXELS()
                if (outline) { REPLACE_OUTLINE() }
                if (bit) {
                    SHIFT_PLANE(out.plane0, carry.plane0)
                    SHIFT_PLANE(out.plane1, carry.plane1)
                    SHIFT_PLANE(out.plane2, carry.plane2)
                    SHIFT_PLANE(out.plane3, carry.plane3)
                }
                pixels = ~(out.plane0 | out.plane1 | out.plane2 | out.plane3);
                LOAD_ES(target_segment);
                target->plane0[0] = (target->plane0[0] & pixels) | out.plane0;
                target->plane1[0] = (target->plane1[0] & pixels) | out.plane1;
                target->plane2[0] = (target->plane2[0] & pixels) | out.plane2;
                target->plane3[0] = (target->plane3[0] & pixels) | out.plane3;
            }
            ADVANCE(TargetWords, target, 2);
            source += source_step;
        } while (--words_left != 0);
        keep = ~(carry.plane0 | carry.plane1 | carry.plane2 | carry.plane3);
        if (keep != WORD_ALL_PIXELS) {
            LOAD_ES(target_segment);
            ((TargetBytes)target)->plane0[0] = (((TargetBytes)target)->plane0[0] & keep) | carry.plane0;
            ((TargetBytes)target)->plane1[0] = (((TargetBytes)target)->plane1[0] & keep) | carry.plane1;
            ((TargetBytes)target)->plane2[0] = (((TargetBytes)target)->plane2[0] & keep) | carry.plane2;
            ((TargetBytes)target)->plane3[0] = (((TargetBytes)target)->plane3[0] & keep) | carry.plane3;
        }
        target_offset += row_step;
        image += width_words * sizeof(Pixels3);
    } while (--rows != 0);
}

/* draw_pixels3 at a pixel position */
static void draw_pixels3_at(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image, Segment target_segment, int16_t row_step, bool8 mirrored)
{
    PixelAddress start = pixel_to_offset(x, y);

    draw_pixels3(image, target_segment, start.offset, start.bit, width_words, rows, row_step, mirrored);
}

/* 6ff6 Draws a 3-plane picture and its vertical, horizontal and double mirror images (frames) */
void blit3_four_way_mirror(int16_t x_distance, uint8_t y, uint8_t y_distance, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image)
{
    blit3(y, x, width_words, rows, image);
    blit3_flip_v(y + y_distance, x, width_words, rows, image);
    blit3_mirror_h(y, x + x_distance, width_words, rows, image);
    blit3_flip_hv(y + y_distance, x + x_distance, width_words, rows, image);
}

/* 718f Item icon, 32 pixels wide; the height follows from the offset of the next icon */
void draw_item_icon(uint8_t y, int16_t x, uint16_t icon)
{
    uint16_t size = item_icon_offsets[icon + 1] - item_icon_offsets[icon];

    blit3(y + item_icon_y_adjust[icon], x, 2, size / ITEM_ICON_ROW_BYTES, item_icons + item_icon_offsets[icon]);
}

/* 71b2 32x32 picture of a hero */
void draw_hero_sprite(uint8_t y, int16_t x, ImageOffset image)
{
    draw_sprite32(y, x, image, SEG_HERO_SPRITES);
}

/* 71b7 32x32 picture through the current colour map */
void draw_sprite32(uint8_t y, int16_t x, ImageOffset image, Segment image_segment)
{
    blit3(y, x, LOW(SPRITE32_DIMS), HIGH(SPRITE32_DIMS), FARPTR(uint8_t, image_segment, image));
}

/* 71c0 blit3 upside down: the first row is drawn at y + rows - 1 */
void blit3_flip_v(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image)
{
    blit3_dir(y + rows - 1, DRAW_UPWARD, x, width_words, rows, image);
}

/* 71c8 blit3 at a byte offset. Only the offset of dst counts, the segment is always draw_target_segment */
void blit3_aligned(uint8_t width_words, uint8_t rows, uint8_t far *image, PlanarWords far *dst)
{
    draw_pixels3(image, draw_target_segment, OFFSET_IN(SEG_BACK_BUFFER, dst), 0, width_words, rows, SCREEN_ROW_BYTES, false);
}

/* 71d3 Draws a 3-plane picture through the current colour map, colour 0 transparent. Returns the address behind the picture */
uint8_t far *blit3(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image)
{
    draw_pixels3_at(y, x, width_words, rows, image, draw_target_segment, SCREEN_ROW_BYTES, false);
    return image + (uint16_t)rows * width_words * sizeof(Pixels3);
}

/* 71d5 blit3 downwards (0) or upwards (ff) from y */
void blit3_dir(uint8_t y, uint8_t upward, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image)
{
    blit3_es(y, upward, x, width_words, rows, image, draw_target_segment);
}

/* 71da blit3_dir into another buffer */
void blit3_es(uint8_t y, uint8_t upward, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image, Segment dst_segment)
{
    draw_pixels3_at(y, x, width_words, rows, image, dst_segment, upward ? -SCREEN_ROW_BYTES : SCREEN_ROW_BYTES, false);
}

/* 72e4 blit3 mirrored both ways */
void blit3_flip_hv(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image)
{
    draw_pixels3_at(y + rows - 1, x, width_words, rows, image, draw_target_segment, -SCREEN_ROW_BYTES, true);
}

/* 72ec blit3 mirrored horizontally */
void blit3_mirror_h(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image)
{
    draw_pixels3_at(y, x, width_words, rows, image, draw_target_segment, SCREEN_ROW_BYTES, true);
}

/* 7449 16 source pixels to palette colours (single step of the blitters, which contain it as EXPAND_PIXELS) */
PlaneWords expand_3plane_word(Pixels3 far *src)
{
    uint16_t pixels, group;
    PlaneWords out;
    ColourPlanes colours;
    Pixels3 in;

    get_colour_planes(colours);
    in.plane0 = src->plane0;
    in.plane1 = src->plane1;
    in.plane2 = src->plane2;
    EXPAND_PIXELS()
    if (outline_replaced()) { REPLACE_OUTLINE() }
    return out;
}

/* 74b1 Gives the outline (pixels that are only in plane 2) the colour outline_colour_bits */
PlaneWords recolour_outline(uint16_t plane0, uint16_t plane1, uint16_t plane2, uint16_t plane3)
{
    uint16_t pixels;
    PlaneWords out;
    ColourPlanes colours;

    out.plane0 = plane0;
    out.plane1 = plane1;
    out.plane2 = plane2;
    out.plane3 = plane3;
    set_planes(colours + 1, outline_colour_bits);
    if (outline_colour_bits != OUTLINE_UNCHANGED) { REPLACE_OUTLINE() }
    return out;
}

/* 74e3 The routines the patched calls of expand_3plane_word led to: add pixels to the planes of palette colour 3 */
Planes01 or_planes_1_0(uint16_t mask, uint16_t plane0, uint16_t plane1)
{
    Planes01 planes;

    planes.plane0 = plane0 | mask;
    planes.plane1 = plane1 | mask;
    return planes;
}

/* 74e8 Palette colour 7 */
Planes012 or_planes_0_2_1(uint16_t mask, uint16_t plane0, uint16_t plane1, uint16_t plane2)
{
    Planes012 planes;

    planes.plane0 = plane0 | mask;
    planes.plane1 = plane1 | mask;
    planes.plane2 = plane2 | mask;
    return planes;
}

/* 74ea Palette colour 6 */
Planes12 or_planes_2_1(uint16_t mask, uint16_t plane1, uint16_t plane2)
{
    Planes12 planes;

    planes.plane1 = plane1 | mask;
    planes.plane2 = plane2 | mask;
    return planes;
}

/* 74ec Palette colour 2 */
uint16_t or_plane_1(uint16_t mask, uint16_t plane1)
{
    return plane1 | mask;
}

/* 74ef Palette colour 5 */
Planes02 or_planes_0_2(uint16_t mask, uint16_t plane0, uint16_t plane2)
{
    Planes02 planes;

    planes.plane0 = plane0 | mask;
    planes.plane2 = plane2 | mask;
    return planes;
}

/* 74f1 Palette colour 4 */
uint16_t or_plane_2(uint16_t pixels, uint16_t plane2)
{
    return plane2 | pixels;
}

/* 7510 Selects one of the general colour maps */
void select_colour_map(uint8_t map_index)
{
    select_colour_map_from(map_index, colour_maps);
}

/* 7513 Selects a colour map of a table */
void select_colour_map_from(uint8_t map_index, ColourMap *table)
{
    set_colour_map(table + map_index);
}

/* 751d Makes a colour map the current one: logical colours for the source colours 2-7. The state are the call operands the original
   patched into expand_3plane_word. The original took only an offset: the map is always in the main data segment */
void set_colour_map(ColourMap *colour_map)
{
    uint8_t *colour = colour_map->colours;

    colour_2_call_operand = colour_stub_offsets[colour[0] & INK_MASK] + STUB_CALL_COLOUR_2;
    colour_3_call_operand = colour_stub_offsets[colour[1] & INK_MASK] + STUB_CALL_COLOUR_3;
    colour_4_call_operand = colour_stub_offsets[colour[2] & INK_MASK] + STUB_CALL_COLOUR_4;
    colour_5_call_operand = colour_stub_offsets[colour[3] & INK_MASK] + STUB_CALL_COLOUR_5;
    colour_6_call_operand = colour_stub_offsets[colour[4] & INK_MASK] + STUB_CALL_COLOUR_6;
    colour_7_call_operand = colour_stub_offsets[colour[5] & INK_MASK] + STUB_CALL_COLOUR_7;
}

/* 77a3 Draws all floor cells into the background buffer, the nearest first */
void draw_room_floor(void)
{
    int16_t row, col;

    for (row = ROOM_LAST_ROW; row >= 0; row--)
        for (col = ROOM_LAST_ROW; col >= 0; col--)
            draw_floor_cell(row, col);
}

/* 77b9 Blackens the diamond of a cell without floor */
static void clear_floor_cell(Offset cell_offset)
{
    register TargetWords target = ES_PTR_AT(PlanarWords, cell_offset);
    MaskRow32 far *mask = (MaskRow32 far *)floor_diamond_mask;
    uint16_t left, right;
    int16_t rows_left;

    for (rows_left = FLOOR_CELL_ROWS; rows_left; rows_left--, mask++) {
        left = mask->left;
        right = mask->right;
        LOAD_ES(work_buffer_segment);
        target->plane0[0] &= left;
        target->plane1[0] &= left;
        target->plane2[0] &= left;
        target->plane3[0] &= left;
        target->plane0[1] &= right;
        target->plane1[1] &= right;
        target->plane2[1] &= right;
        target->plane3[1] &= right;
        ADVANCE(TargetWords, target, SCREEN_ROW_BYTES);
    }
}

/* Colour map of a tile whose colour changes from cell to cell: drawn from one of five groups, always the same for this cell of this room */
static uint8_t random_floor_colour(uint8_t tile, uint8_t row, uint8_t col)
{
    uint16_t group, draws_left;
    uint8_t room_seed, random;

    if (tile < TILE_GROUP_WALL) group = 0;
    else if (tile < TILE_GROUP_3) group = 2;
    else if (tile < TILE_GROUP_1) group = 3;
    else if (tile == TILE_GROUP_1) group = 1;
    else group = 4;
    room_seed = seed_room_random();
    if (group < 2) room_rng_state = (col << 2) ^ row ^ room_seed;
    for (draws_left = group + 1; draws_left; draws_left--) random = seeded_random_byte();
    return floor_colour_groups[group * 8 + (random & 7)];
}

/* 77ee Draws one floor cell into the background buffer */
void draw_floor_cell(uint16_t row, uint16_t col)
{
    register TargetWords target;
    register uint16_t pixels;
    Offset cell_offset;
    uint16_t group, mask;
    Segment target_segment;
    int16_t rows_left, column;
    uint8_t tile, colour_map;
    MaskRow32 far *mask_row;
    Pixels3 far *source;
    Pixels3 in;
    PlaneWords out;
    ColourPlanes colours;
    bool8 outline;

    tile = room_tiles[row * ROOM_WIDTH + col];
    cell_offset = cell_screen_offsets[diagonal_start[row + col] + col];
    if (tile == 0) {
        clear_floor_cell(cell_offset);
        return;
    }
    colour_map = tile_property_table[tile].colour_map;
    if (colour_map == TILE_COLOUR_RANDOM) colour_map = random_floor_colour(tile, row, col);
    select_colour_map(colour_map & TILE_FIXED_COLOUR_MASK);
    get_colour_planes(colours);
    outline = outline_replaced();
    source = (Pixels3 far *)(floor_shapes + (tile_property_table[tile].graphic & TILE_FIXED_COLOUR_MASK) * (FLOOR_CELL_ROWS * 2 * sizeof(Pixels3)));
    mask_row = (MaskRow32 far *)floor_diamond_mask;
    target_segment = work_buffer_segment;
    for (rows_left = FLOOR_CELL_ROWS; rows_left; rows_left--, mask_row++) {
        target = ES_PTR_AT(PlanarWords, cell_offset);
        mask = mask_row->left;
        for (column = 0; column < 2; column++, source++) {
            in.plane0 = source->plane0;
            in.plane1 = source->plane1;
            in.plane2 = source->plane2;
            EXPAND_PIXELS()
            if (outline) { REPLACE_OUTLINE() }
            LOAD_ES(target_segment);
            target->plane0[0] = (target->plane0[0] & mask) | out.plane0;
            target->plane1[0] = (target->plane1[0] & mask) | out.plane1;
            target->plane2[0] = (target->plane2[0] & mask) | out.plane2;
            target->plane3[0] = (target->plane3[0] & mask) | out.plane3;
            ADVANCE(TargetWords, target, 2);
            mask = mask_row->right;
        }
        cell_offset += SCREEN_ROW_BYTES;
    }
}
