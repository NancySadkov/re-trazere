/* Animated picture of a town scene: its frame, and the interpreter of the animation scripts
   (unpacked A0x.PAC file at the start of the work buffer, big-endian words). */
#include "leg.h"

#define work_word(offset)  (*FARPTR(uint16_t, work_buffer_segment, (offset)))
#define work_bytes(offset) FARPTR(uint8_t, work_buffer_segment, (offset))
#define scene_header       FARPTR(SceneHeader, work_buffer_segment, 0)
#define active_anims       ((ActiveAnim *)quick_tile_save)     /* shares the memory of the dungeon screen */
#define ANIMS_END          0xffff
#define SCENE_PICTURE_X    16
#define SCENE_PICTURE_Y    16

/* b3a0 Picture frame of a scene: an outer and an inner layer */
void draw_scene_frame(SceneId scene)
{
    draw_scene_frame_layer(scene, SCENE_BORDER_OUTER, SCENE_COLOUR_OUTER);
    draw_scene_frame_layer(scene, SCENE_BORDER_INNER, SCENE_COLOUR_INNER);
}

/* b3b3 One layer of the frame in the colours of the scene, and the picture at the right border */
void draw_scene_frame_layer(SceneId scene, Offset border_offset, uint16_t colour_index_base)
{
    uint8_t map_index = ((uint8_t far *)border_colour_maps)[2 * scene + colour_index_base];
    uint8_t far *image = FARPTR(uint8_t, SEG_OBJECT_GFX, border_offset);
    int16_t i;

    for (i = 0; i < 6; i++)
        scene_colour_map[i] = border_colour_maps[map_index].colours[i];
    set_colour_map((ColourMap *)scene_colour_map);
    blit3_four_way_mirror(SCENE_RIGHT_X, 0, SCENE_BOTTOM_Y, 0, LOW(FRAME_CORNER_DIMS), HIGH(FRAME_CORNER_DIMS), image);
    image += SCENE_BORDER_EDGE_H;
    for (i = 0; i < 9; i++) {
        blit3(0, SCENE_CORNER_SIZE + i * SCENE_BORDER_STEP, LOW(FRAME_EDGE_H_DIMS), HIGH(FRAME_EDGE_H_DIMS), image);
        blit3_flip_v(SCENE_BOTTOM_Y, SCENE_CORNER_SIZE + i * SCENE_BORDER_STEP, LOW(FRAME_EDGE_H_DIMS), HIGH(FRAME_EDGE_H_DIMS), image);
    }
    image += SCENE_BORDER_EDGE_V_STEP;
    for (i = 0; i < 3; i++) {
        blit3((uint8_t)(SCENE_CORNER_SIZE + i * SCENE_BORDER_STEP), 0, LOW(FRAME_EDGE_V_DIMS), HIGH(FRAME_EDGE_V_DIMS), image);
        blit3_mirror_h((uint8_t)(SCENE_CORNER_SIZE + i * SCENE_BORDER_STEP), SCENE_RIGHT_X, LOW(FRAME_EDGE_V_DIMS), HIGH(FRAME_EDGE_V_DIMS), image);
    }
    blit4_masked(SCENE_RIGHT_IMAGE_Y, SCENE_RIGHT_X, LOW(SCENE_RIGHT_IMAGE_DIMS), HIGH(SCENE_RIGHT_IMAGE_DIMS), border_corner_gfx);
}

/* b455 Draws the frame, unpacks a scene from save_block_segment, starts its first animations and shows the first frame */
void open_scene(SceneId scene, Offset packed_offset)
{
    uint16_t far *list;
    uint16_t id;
    int16_t i;

    current_scene = scene & SCENE_MASK;
    draw_scene_frame(scene);
    unpack_from_scene_buffer(packed_offset, work_bytes(0));
    for (i = 0; i < 4; i++)
        anim_active_bits[i] = 0;
    active_anims[0].anim_id = ANIMS_END;
    id = scene_header->initial_animations;
    list = &work_word(SWAP(id));
    for (;;) {
        id = *list++;
        id = SWAP(id);
        if (id & SIGN_BIT_WORD) break;
        start_scene_anim(id);
    }
    tick_scene_animation();
}

/* Script of an animation */
static uint8_t far *anim_script(uint16_t id)
{
    uint16_t scripts = SWAP(scene_header->script_offsets);

    return work_bytes(scripts + SWAP(work_word(scripts + 2 * id)));
}

/* Starts an animation unless it or one that excludes it is running, or its script is empty.
   Returns what the original leaves in the register of the caller's animation number, see step_anim_script */
static uint16_t try_start_anim(uint16_t animation, uint16_t caller_number)
{
    uint8_t *flags = &anim_active_bits[(animation ^ ANIMATION_MASK) >> 3];
    uint8_t bit = bit_masks_byte[animation & 7];
    uint8_t far *excluded;
    ActiveAnim *free;
    int16_t i;

    if (*flags & bit) return caller_number;
    excluded = work_bytes(SWAP(scene_header->exclusion_masks) + 4 * animation);
    for (i = 3; i >= 0; i--)
        if (excluded[i] & anim_active_bits[i]) return SWAP(scene_header->exclusion_masks);
    if (*anim_script(animation) == ANIMATION_END) return SWAP(scene_header->script_offsets);
    for (free = active_anims; free->anim_id != ANIMS_END; free++) ;
    free->anim_id = animation;
    free->script_pos = 0;
    free[1].anim_id = ANIMS_END;
    *flags |= bit;
    return SWAP(scene_header->script_offsets);
}

/* b4a0 */
void start_scene_anim(uint16_t animation)
{
    try_start_anim(animation, 0);
}

/* Copies picture number frame (1...) to its place in the back buffer */
static void draw_anim_frame(uint8_t frame)
{
    Offset offset = SWAP(work_word(SWAP(scene_header->frame_offsets) + 2 * frame));
    SceneFrameRect far *rect = FARPTR(SceneFrameRect, work_buffer_segment,
                                      SWAP(scene_header->frame_rects) + 8 * (frame - 1));
    uint16_t x = SWAP(rect->x) + SCENE_PICTURE_X, y = SWAP(rect->y) + SCENE_PICTURE_Y;

    blit4_opaque((uint8_t)(rect->width_words_minus_1 + 1), (uint8_t)(rect->height_minus_1 + 1),
                 work_bytes(SWAP(scene_header->pictures) + offset), pixel_to_offset(x, y).offset);
}

/* Next picture number of a running animation, 0 = none; ANIMATION_END if the script is over.
   Other bytes with bit 7 start an animation; the own number repeats the script.
   Original bug: starting another animation destroys the own number. If the script ends in the same step, a bit somewhere
   behind anim_active_bits is cleared instead of its own, and the ended animation cannot start again (gate of Fagranc). */
static uint8_t step_anim_script(ActiveAnim *anim)
{
    uint8_t far *script = anim_script(anim->anim_id);
    uint16_t pos = anim->script_pos, number = anim->anim_id;
    uint8_t code;

    for (;;) {
        code = script[pos];
        if (!(code & SIGN_BIT)) break;
        if (code == ANIMATION_END) {
            anim_active_bits[(number ^ ANIMATION_MASK) >> 3] &= ~bit_masks_byte[number & 7];
            return ANIMATION_END;
        }
        code &= ANIMATION_MASK;
        if (code == number)
            pos = 0;
        else {
            number = try_start_anim(code, number);
            pos++;
        }
    }
    anim->script_pos = pos + 1;
    return code;
}

/* b522 One frame: background, perhaps a random animation, then one step of every running animation */
void tick_scene_animation(void)
{
    ActiveAnim *anim, *kept;
    uint16_t id;
    uint8_t chance, frame;

    blit4_opaque(LOW(SCENE_PICTURE_DIMS), HIGH(SCENE_PICTURE_DIMS), work_bytes(SWAP(scene_header->pictures)), SCENE_PICTURE_OFFSET);
    id = seeded_random_byte() & ANIMATION_MASK;
    chance = *work_bytes(SWAP(scene_header->start_chance) + id);
    if (chance < random_byte())
        start_scene_anim(id);
    kept = active_anims;                                /* finished animations are removed from the list */
    for (anim = active_anims; !(anim->anim_id & SIGN_BIT_WORD); anim++) {
        frame = step_anim_script(anim);
        if (frame == ANIMATION_END) continue;
        if (frame != 0) draw_anim_frame(frame);
        kept->anim_id = anim->anim_id;
        kept->script_pos = anim->script_pos;
        kept++;
    }
    kept->anim_id = ANIMS_END;
}
