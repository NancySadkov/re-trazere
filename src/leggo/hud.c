/* The fixed parts of the dungeon screen: stone tiles and hand signs, action bar, status icons, corner walls.
   Also the wallpaper of the inventory screen. */
#include "leg.h"

#define TILES(type, offset) FARPTR(type, SEG_TILES, offset)
#define REVERSED(w) (((uint16_t)bit_reverse_table[LOW(w)] << 8) | bit_reverse_table[HIGH(w)])

/* 6802 Draws one of the 16 HUD objects, a list of pictures, in the current colours */
void draw_hud_object(uint16_t object)
{
    HudPart far *part = TILES(HudPart, hud_object_parts[object]);
    uint8_t parts_left, image;
    uint16_t dims;

    for (parts_left = hud_object_part_count[object]; parts_left; parts_left--, part++) {
        image = part->image & WITHOUT_SIGN_BIT;
        dims = hud_image_dims[image];
        blit3_optional_mirror(part->image, part->y, part->x, LOW(dims), HIGH(dims), hud_images + hud_image_offsets[image]);
    }
}

/* 683b blit3, mirrored if bit 7 of mirror_flag is set */
void blit3_optional_mirror(uint8_t mirror_flag, uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image)
{
    if (mirror_flag & SIGN_BIT) blit3_mirror_h(y, x, width_words, rows, image);
    else blit3(y, x, width_words, rows, image);
}

static void set_action_text_colours(bool8 lit)
{
    uint8_t *colours = action_text_colours_normal;

    if (video_type == VIDEO_CGA) colours += 2;
    if (lit) colours = action_text_colours_lit;
    set_colour_map((ColourMap far *)colours);
}

/* 6845 Draws the bar at the bottom for the selected hero: 8 slabs, lit by the bits of action_mode, with PUSH, TAKE, LOOK, OPEN, SHUT
   and the class action */
void draw_action_bar(void)
{
    HeroRecord *hero;
    uint8_t actions, hero_class;
    int16_t x, i;

    present_flags |= PRESENT_ACTION_BAR;
    hero = get_active_hero();
    actions = LOW(hero->order.action_mode);
    hero_class = hero->hero_class;
    for (i = ACTION_SLABS_LAST, x = 0; i >= 0; i--, x += ACTION_SLOT_WIDTH) {
        set_colour_map((ColourMap far *)(action_bar_masks[i] & actions ? slab_colours_lit : slab_colours_normal));
        blit3(ACTION_BAR_Y, x, LOW(ACTION_SLAB_DIMS), HIGH(ACTION_SLAB_DIMS), action_slab);
    }
    for (i = 2, x = ACTION_JOINT_LAST_X; i; i--, x -= ACTION_SLOT_WIDTH)
        blit3(ACTION_BAR_Y, x, LOW(ACTION_JOINT_DIMS), HIGH(ACTION_JOINT_DIMS), action_slab_joint);
    for (i = ACTION_TEXTS_LAST, x = ACTION_TEXT_X; i >= 0; i--, x += ACTION_SLOT_WIDTH) {
        set_action_text_colours((action_bar_masks[i + 3] & actions) != 0);
        print_big_text(ACTION_TEXT_Y, x, (uint8_t *)action_words + i * 5);
    }
    set_action_text_colours((actions & ACT_CLASS_BYTE) != 0);
    print_big_text(ACTION_TEXT_Y, x, class_action_names[hero_class & 3]);
}

/* 6913 Draws the icons at the right of the message area: song, regeneration, antimage */
void draw_status_strip(void)
{
    HeroRecord *hero;
    int16_t y = STATUS_STRIP_Y;

    present_flags |= PRESENT_ALL;
    present_flags &= ~PRESENT_MESSAGES_CLEARED;
    fill_rect(STATUS_STRIP_X, STATUS_STRIP_Y, STATUS_STRIP_WIDTH, MSG_PANEL_ROWS, 0);
    hero = get_active_hero();
    if (active_song != SONG_NONE) {
        select_colour_map(song_icon_colours[active_song & SONG_MASK]);
        y = draw_status_icon(y, STATUS_ICONS);
    }
    select_colour_map(STATUS_ICON_COLOURS);
    if (hero->flags & ACTOR_REGENERATION) y = draw_status_icon(y, STATUS_ICONS + STATUS_ICON_BYTES);
    if (hero->flags & ACTOR_ANTIMAGE) draw_status_icon(y, STATUS_ICONS + 2 * STATUS_ICON_BYTES);
}

/* 6967 Draws one 16x8 icon of the status strip, returns the y of the next */
int16_t draw_status_icon(int16_t y, Offset icon)
{
    blit3(y, STATUS_STRIP_X, LOW(STATUS_ICON_DIMS), HIGH(STATUS_ICON_DIMS), TILES(uint8_t, icon));
    return y + STATUS_ICON_ROWS;
}

/* 6ebb Adds the brick walls to the corners of planes 0 and 2, moves everything 8 rows up and 16 pixels left,
   then mirrors the left half of the screen to the right */
void draw_corner_walls(void)
{
    PlanarWords far *target, far *source;
    int16_t row, i, right;

    draw_wall_triangle(CORNER_TOP_LAST_TILE, SCREEN_ROW_BYTES, (uint16_t far *)corner_wall_top, FARPTR(PlanarWords, SEG_BACK_BUFFER, 0), WALL_ROW_STEP);
    draw_wall_triangle(CORNER_BOTTOM_LAST_TILE, SCREEN_ROW_BYTES, (uint16_t far *)corner_wall_bottom,
                       FARPTR(PlanarWords, SEG_BACK_BUFFER, CORNER_BOTTOM_OFFSET), -WALL_ROW_STEP);
    for (row = 0; row < WALL_SCROLL_ROWS; row++) {
        target = FARPTR(PlanarWords, SEG_BACK_BUFFER, row * SCREEN_ROW_BYTES);
        source = FARPTR(PlanarWords, SEG_BACK_BUFFER, row * SCREEN_ROW_BYTES + WALL_SCROLL_SOURCE);
        for (i = 0; i < HALF_ROW_WORDS; i++) target->plane0[i] = source->plane0[i];
        for (i = 0; i < HALF_ROW_WORDS; i++) target->plane2[i] = source->plane2[i];
    }
    for (row = 0; row <= MIRROR_LAST_ROW; row++) {
        target = FARPTR(PlanarWords, SEG_BACK_BUFFER, row * SCREEN_ROW_BYTES);
        for (i = 0, right = SCREEN_WIDTH_WORDS - 1; i < HALF_ROW_WORDS; i++, right--) {
            target->plane2[right] = REVERSED(target->plane2[i]);
            target->plane0[right] = REVERSED(target->plane0[i]);
        }
    }
}

/* 6f3b Triangle of wall tiles (48x22, 2 planes, 32 pixels apart): last_tile + 1 tiles in the first row, one less in every further row */
void draw_wall_triangle(int16_t last_tile, uint16_t row_bytes, uint16_t far *tile, PlanarWords far *dst, int16_t row_step)
{
    uint16_t far *source;
    PlanarWords far *line;
    int16_t i, rows_left, column;

    for (; last_tile >= 0; last_tile--) {
        for (i = 0; i <= last_tile; i++) {
            source = tile;
            line = (PlanarWords far *)(dst->plane0 + 2 * i);
            for (rows_left = WALL_TILE_ROWS; rows_left; rows_left--) {
                for (column = 0; column < 3; column++) {
                    line->plane2[column] |= *source++;
                    line->plane0[column] |= *source++;
                }
                line = (PlanarWords far *)((uint8_t far *)line + row_bytes);
            }
        }
        dst = (PlanarWords far *)((uint8_t far *)dst + row_step);
    }
}

/* 6f76 Fills the back buffer with 6x10 tiles, alternately upright and upside down */
void draw_inventory_wallpaper(void)
{
    Offset row_offset = WALLPAPER_START, start = WALLPAPER_LAST_ROW_OFFSET;
    int16_t line_step = -SCREEN_ROW_BYTES, row, column;

    for (row = 0; row < WALLPAPER_ROWS; row++) {
        for (column = 0; column < WALLPAPER_COLUMNS; column++) {
            draw_wallpaper_cell(line_step, FARPTR(uint8_t, SEG_BACK_BUFFER, row_offset + column * 4), start);
            start ^= WALLPAPER_LAST_ROW_OFFSET;
            line_step = -line_step;
        }
        row_offset += WALLPAPER_ROW_STEP;
        start ^= WALLPAPER_LAST_ROW_OFFSET;
        line_step = -line_step;
    }
}

/* 6fb6 Draws one 32x32 tile of the wallpaper; the 2 planes of the picture become the colours 0, 2, 8 and 10.
   Returns the offset of the row after the last one drawn */
Offset draw_wallpaper_cell(int16_t line_step, uint8_t far *cell, Offset start_offset)
{
    PlanarWords far *target;
    uint16_t far *source = wallpaper_tile;
    uint16_t low, high;
    int16_t rows_left, column;

    cell += start_offset;
    for (rows_left = WALLPAPER_TILE_ROWS; rows_left; rows_left--) {
        target = (PlanarWords far *)cell;
        for (column = 0; column < 2; column++) {
            low = *source++;
            high = *source++;
            target->plane0[column] = 0;
            target->plane1[column] = low;
            target->plane2[column] = ~low & high;
            target->plane3[column] = high;
        }
        cell += line_step;
    }
    return OFFSET_IN(SEG_BACK_BUFFER, cell);
}
