/* Blitters for pictures with four planes (final palette colours), the room objects drawn with them
   and the list of everything that is visible in a room. */
#include "leg.h"

/* Both segments change during a blit, so the target is addressed through ES, loaded once per word. */
typedef ES_PTR(PlanarWords) TargetWords;
typedef ES_PTR(PlanarBytes) TargetBytes;

#define REVERSED(w) (((uint16_t)bit_reverse_table[LOW(w)] << 8) | bit_reverse_table[HIGH(w)])

/* Moves one plane right by `bit` pixels. A word holds the left 8 pixels in its low byte: the pixels that leave it on the right
   come out in the low byte of the rotated word and wait in `carry` for the next word */
#define SHIFT_PLANE(plane, carry) \
    pixels = (plane >> bit) | (plane << back); \
    plane = (pixels & stay) | carry; \
    carry = pixels & leave;

/* Puts 16 pixels over the target, colour 0 is transparent */
#define PUT_PIXELS(target_segment) \
    pixels = ~(out.plane0 | out.plane1 | out.plane2 | out.plane3); \
    LOAD_ES(target_segment); \
    target->plane0[0] = (target->plane0[0] & pixels) | out.plane0; \
    target->plane1[0] = (target->plane1[0] & pixels) | out.plane1; \
    target->plane2[0] = (target->plane2[0] & pixels) | out.plane2; \
    target->plane3[0] = (target->plane3[0] & pixels) | out.plane3;

/* 7048 Copies a 4-plane picture to an offset of the back buffer */
void blit4_opaque(uint8_t width_words, uint8_t rows, uint8_t far *image, Offset dst)
{
    blit4_opaque_es(width_words, rows, (Pixels4 far *)image, dst, SEG_BACK_BUFFER);
}

/* 704d The same for any buffer */
void blit4_opaque_es(uint8_t width_words, uint8_t rows, Pixels4 far *image, Offset dst, Segment dst_segment)
{
    register TargetWords target;
    register uint16_t words_left;
    PlaneWords out;

    do {
        target = ES_PTR_AT(PlanarWords, dst);
        words_left = width_words;
        do {
            out.plane0 = image->plane0;
            out.plane1 = image->plane1;
            out.plane2 = image->plane2;
            out.plane3 = image->plane3;
            LOAD_ES(dst_segment);
            target->plane0[0] = out.plane0;
            target->plane1[0] = out.plane1;
            target->plane2[0] = out.plane2;
            target->plane3[0] = out.plane3;
            ADVANCE(TargetWords, target, 2);
            image++;
        } while (--words_left != 0);
        dst += SCREEN_ROW_BYTES;
    } while (--rows != 0);
}

/* 707c Draws a 4-plane picture at a pixel position of the back buffer, colour 0 transparent */
void blit4_masked(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image)
{
    register TargetWords target;
    register uint16_t pixels;
    Pixels4 far *source = (Pixels4 far *)image;
    PlaneWords out, carry;
    PixelAddress start;
    Offset row_offset;
    uint16_t words_left, keep, bit, back, leave, stay;

    start = pixel_to_offset(x, y);
    row_offset = start.offset;
    bit = start.bit;
    back = WORD_BITS - bit;
    leave = BYTE_ALL_PIXELS & ~(BYTE_ALL_PIXELS >> bit);
    stay = ~leave;
    do {
        target = ES_PTR_AT(PlanarWords, row_offset);
        carry.plane0 = carry.plane1 = carry.plane2 = carry.plane3 = 0;
        words_left = width_words;
        do {
            out.plane0 = source->plane0;
            out.plane1 = source->plane1;
            out.plane2 = source->plane2;
            out.plane3 = source->plane3;
            if (bit) {
                SHIFT_PLANE(out.plane0, carry.plane0)
                SHIFT_PLANE(out.plane1, carry.plane1)
                SHIFT_PLANE(out.plane2, carry.plane2)
                SHIFT_PLANE(out.plane3, carry.plane3)
            }
            PUT_PIXELS(SEG_BACK_BUFFER)
            ADVANCE(TargetWords, target, 2);
            source++;
        } while (--words_left != 0);
        keep = ~(carry.plane0 | carry.plane1 | carry.plane2 | carry.plane3);
        if (keep != WORD_ALL_PIXELS) {
            LOAD_ES(SEG_BACK_BUFFER);
            ((TargetBytes)target)->plane0[0] = (((TargetBytes)target)->plane0[0] & keep) | carry.plane0;
            ((TargetBytes)target)->plane1[0] = (((TargetBytes)target)->plane1[0] & keep) | carry.plane1;
            ((TargetBytes)target)->plane2[0] = (((TargetBytes)target)->plane2[0] & keep) | carry.plane2;
            ((TargetBytes)target)->plane3[0] = (((TargetBytes)target)->plane3[0] & keep) | carry.plane3;
        }
        row_offset += SCREEN_ROW_BYTES;
    } while (--rows != 0);
}

/* Opening and closing doors: 7 frames up to the open door, 7 back; at 0 the door gets its normal picture again */
static void animate_doors(void)
{
    RoomObject *door;
    int16_t left;
    uint8_t type, phase;

    for (left = door_count, door = room_doors; left >= 0; left--, door++) {
        type = door->gfx_other & DOOR_GFX_MASK;
        phase = door->state & DOOR_PHASE_MASK;
        if (type < DOOR_FIRST_TYPE || phase == 0 || phase == DOOR_PHASE_OPEN) continue;
        type -= DOOR_FIRST_TYPE;
        if (type >= DOOR_LOCK_BIAS) type -= DOOR_LOCK_BIAS;
        door->gfx = object_anim_frames[(uint8_t)(type * DOOR_PHASES + phase)] | (door->gfx_other & GFX_FLIPPED);
        phase = (phase + 1) & DOOR_PHASE_MASK;
        door->state = phase;
        if (phase == 0) door->gfx = door->gfx_other;
    }
}

/* 7569 Next frame of the moving doors and of the fixtures with a cyclic animation */
void animate_room_objects(void)
{
    RoomObject *fixture;
    int16_t left;
    uint8_t animation, cycle;

    animate_doors();
    cycle = frame_counter & CYCLE_FRAME_MASK;
    for (left = fixture_count, fixture = room_fixtures; left >= 0; left--, fixture++) {
        animation = object_frames[fixture->gfx_other & DOOR_GFX_MASK].animation & OBJECT_ANIM_MASK;
        if (animation)
            fixture->gfx = object_cycle_frames[animation * 8 + cycle] ^ (fixture->gfx_other & GFX_FLIPPED);
    }
}

/* 760a Copies the background to the back buffer and draws the sorted list of all objects on it. In this list the first byte
   is the drawing order number of the cell. Original bug: a number of 80h or more (step across the border of the room) leaves a 1 in the
   high byte of the object code, so the routine reads the data 100h entries further on; such a missile is mostly not drawn */
void draw_room(void)
{
    DrawEntry *entry;
    uint16_t entries_left;

    compose_frame();
    entry = (DrawEntry *)shop_stock;
    for (entries_left = draw_list_count + 1; entries_left; entries_left--, entry++)
        draw_display_object(entry->id | (entry->cell_xy & SIGN_BIT) << 1, cell_screen_offsets[entry->cell_xy]);
}

/* 7634 Draws one entry of the list: door, effect flash, continuous spell, missile, fixture or figure */
void draw_display_object(uint16_t object_code, Offset cell_offset)
{
    RoomObject *object;
    ObjectFrame far *frame;
    uint8_t gfx, image_a, image_b, width;
    uint8_t code = LOW(object_code);

    if (code < OBJ_CODE_FLASH) object = room_doors + object_code;
    else if (code < OBJ_CODE_CONTINUOUS) {
        draw_burst_effect(object_code);
        return;
    } else if (code < OBJ_CODE_MISSILE) {
        draw_stationary_spell(object_code, cell_offset);
        return;
    } else if (code < OBJ_CODE_FIXTURE) {
        draw_spell_missile(object_code);
        return;
    } else if (code >= OBJ_CODE_ACTOR) {
        draw_actor_sprite(object_code);
        return;
    } else object = room_fixtures + (object_code - OBJ_CODE_FIXTURE);
    gfx = object->gfx;
    if ((gfx & DOOR_GFX_MASK) == 0) return;
    frame = object_frames + (gfx & DOOR_GFX_MASK);
    image_a = frame->image_a;
    image_b = frame->image_b;
    width = draw_object_image(image_a, gfx, IMAGE_NONE, cell_offset);
    draw_object_image(image_b, gfx, width, cell_offset);
}

/* Draws a picture mirrored: from the right end of each row to the left */
static void blit4_mirrored(Pixels4 far *source, Offset right_offset, uint8_t width_words, uint8_t rows)
{
    register TargetWords target;
    register uint16_t pixels;
    PlaneWords out;
    uint16_t words_left;

    do {
        target = ES_PTR_AT(PlanarWords, right_offset);
        words_left = width_words;
        do {
            out.plane0 = REVERSED(source->plane0);
            out.plane1 = REVERSED(source->plane1);
            out.plane2 = REVERSED(source->plane2);
            out.plane3 = REVERSED(source->plane3);
            PUT_PIXELS(SEG_BACK_BUFFER)
            ADVANCE(TargetWords, target, -2);
            source++;
        } while (--words_left != 0);
        right_offset += SCREEN_ROW_BYTES;
    } while (--rows != 0);
}

/* 768f Draws one of the two pictures of a door or fixture, mirrored if bit 7 of mirror_flag is set. previous_width is the width of the
   first picture (ff none); it places a mirrored picture in the 32 pixel wide cell. Returns the width in words */
uint8_t draw_object_image(uint8_t image, int8_t mirror_flag, int8_t previous_width, Offset cell_offset)
{
    uint16_t far *size;                                                 /* words - 1 and rows - 1, then 4 * offset upwards */
    Pixels4 far *pixels;
    uint8_t width, rows;

    if (image == IMAGE_NONE) return previous_width;                     /* the original returned a leftover value here */
    pixels = (Pixels4 far *)(object_image_data + SWAP(((uint16_t far *)object_image_offsets)[image]));
    size = (uint16_t far *)object_image_dims + 2 * image;
    width = LOW(size[0]) + 1;
    rows = HIGH(size[0]) + 1;
    cell_offset -= (int16_t)SWAP(size[1]) >> 2;
    if (mirror_flag >= 0) {
        blit4_masked_aligned(width, rows, pixels, cell_offset, SEG_BACK_BUFFER);
        return width;
    }
    if (previous_width < 0 || previous_width == FULL_CELL_WORDS) {
        if (width != FULL_CELL_WORDS) cell_offset += 2;
    } else {
        cell_offset += 2;
        if (width == FULL_CELL_WORDS) cell_offset += 2;
    }
    blit4_mirrored(pixels, cell_offset + 2 * (width - 1), width, rows);
    return width;
}

/* 7757 Draws a 4-plane picture at a byte offset, colour 0 transparent */
void blit4_masked_aligned(uint8_t width_words, uint8_t rows, Pixels4 far *src, Offset dst, Segment dst_segment)
{
    register TargetWords target;
    register uint16_t pixels;
    PlaneWords out;
    uint16_t words_left;

    do {
        target = ES_PTR_AT(PlanarWords, dst);
        words_left = width_words;
        do {
            out.plane0 = src->plane0;
            out.plane1 = src->plane1;
            out.plane2 = src->plane2;
            out.plane3 = src->plane3;
            PUT_PIXELS(dst_segment)
            ADVANCE(TargetWords, target, 2);
            src++;
        } while (--words_left != 0);
        dst += SCREEN_ROW_BYTES;
    } while (--rows != 0);
}
