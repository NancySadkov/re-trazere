/* The frame around the dungeon view: action buttons, quick items, portraits with health columns, and the demon in the */
/* corner. All of it is drawn into the work buffer; the areas that change are saved without their pictures. */
#include "leg.h"

#define COLOUR_MAP(map) ((ColourMap far *)(map))

/* Sets the orders of the active hero (not of the hero the callers were given) and shows them */
static void store_action_mode(ActionBits action_mode)
{
    Segment old_target = draw_target_segment;

    get_active_hero()->order.action_mode = action_mode;
    draw_target_segment = work_buffer_segment;
    draw_quick_items();
    draw_action_bar();
    draw_target_segment = old_target;
}

/* 6303 Ends all effects on a hero but regeneration and antimage, and his orders */
void clear_status_and_cancel_actions(HeroRecord *hero)
{
    hero->flags &= ACTOR_REGENERATION | ACTOR_ANTIMAGE;
    if (hero->order.action_mode != ACT_NONE)
        store_action_mode(ACT_NONE);
}

/* 630f */
void highlight_action(ActionIndex action, HeroRecord *hero)
{
    store_action_mode(hero->order.action_mode | bit_masks_word[action]);
}

/* 632d Switches one of the hand orders push, take, look, open, shut on or off. Ends an attack, the Berserker's rage and any walk */
void toggle_hand_action(ActionIndex action, HeroRecord *hero)
{
    hero->order.action_mode &= hero->hero_class == CLASS_BERSERKER ? ~(ACT_ATTACK | ACT_CLASS) : ~ACT_ATTACK;
    hero->flags &= (uint8_t)~ACTOR_BERSERK;
    hero->target.x = LOW(CELL_NONE);
    hero->target.y = LOW(CELL_NONE);
    hero->path_steps_left = PATH_STEPS_NONE;
    store_action_mode(hero->order.action_mode ^ bit_masks_word[action]);
}

/* 6384 Copies the corner with the demon, 48 x 56 pixels, to the back buffer */
void restore_mascot_corner(void)
{
    uint16_t far *from;
    uint16_t far *to;
    int16_t plane, row;

    for (plane = video_type == VIDEO_CGA ? PLANE1 : PLANE3; plane >= 0; plane -= PLANE_BYTES) {
        from = FARPTR(uint16_t, work_buffer_segment, plane);
        to = FARPTR(uint16_t, SEG_BACK_BUFFER, plane);
        for (row = 0; row < MASCOT_ROWS; row++) {
            to[0] = from[0];
            to[1] = from[1];
            to[2] = from[2];
            from += SCREEN_WIDTH_WORDS;
            to += SCREEN_WIDTH_WORDS;
        }
    }
}

/* 63b2 Next picture of the demon. When it is at rest, a new movement starts with a chance of 1/32 per call */
void animate_corner_mascot(void)
{
    uint8_t far *frames;
    uint8_t far *part_images;
    uint8_t frame, image;
    uint16_t dims;
    int16_t part;

    if (ambient_anim_sequence & SIGN_BIT_WORD) {
        if (random_byte() & MASCOT_IDLE_CHANCE_MASK)
            return;
        ambient_anim_sequence = (frame_counter & MASCOT_IDLE_COUNT_MASK) + MASCOT_FIRST_IDLE;
        ambient_anim_frame = 0;
    }
    frames = FARPTR(uint8_t, SEG_TILES, mascot_sequences[ambient_anim_sequence]);
    frame = frames[ambient_anim_frame++];
    if (frame & SIGN_BIT) {                                 /* end of the list: back to rest, picture 0 */
        ambient_anim_sequence = MASCOT_NO_SEQUENCE;
        frame = 0;
    }
    part_images = &mascot_frames[frame * 4];
    for (part = MASCOT_LAST_PART; part >= 0; part--) {
        image = *part_images++ + mascot_part_base_image[part];
        dims = mascot_part_dims[part];
        blit4_opaque_es(LOW(dims), HIGH(dims), (Pixels4 far *)(mascot_images + mascot_image_offsets[image]),
                        mascot_part_offsets[part], work_buffer_segment);
    }
}

/* 643a Builds the whole dungeon screen without the room */
void draw_dungeon_hud(void)
{
    int16_t i;

    clear_back_buffer();
    draw_corner_walls();
    set_colour_map(COLOUR_MAP(hud_tile_colours_normal));
    for (i = HUD_LAST_FRAME_TILE; i >= 0; i--)
        draw_hud_object(i);
    blit4_opaque(LOW(MASCOT_DIMS), HIGH(MASCOT_DIMS), mascot_images, 0);
    copy_compose_to_work();

    draw_target_segment = work_buffer_segment;
    save_quick_tile_areas();
    draw_quick_items();
    for (i = 2; i >= 0; i--) {                          /* pack, map, flight */
        select_colour_map(fixed_icon_colours[i]);
        draw_item_icon((uint8_t)fixed_icon_pos[i].y, fixed_icon_pos[i].x, i);
    }
    draw_party_panel();
    draw_action_bar();
    draw_target_segment = SEG_BACK_BUFFER;
    draw_status_strip();
}

/* 64a4 Saves the areas of the three quick items, 32 x 20 pixels, before the items are drawn */
void save_quick_tile_areas(void)
{
    uint16_t *save = (uint16_t *)quick_tile_save;
    PlanarWords far *screen;
    int16_t tile, row;

    for (tile = 2; tile >= 0; tile--) {
        screen = FARPTR(PlanarWords, work_buffer_segment, quick_tile_offsets[tile]);
        for (row = 0; row < QUICK_TILE_ROWS; row++) {
            *save++ = screen->plane3[0];
            *save++ = screen->plane3[1];
            *save++ = screen->plane2[0];
            *save++ = screen->plane2[1];
            *save++ = screen->plane1[0];
            *save++ = screen->plane1[1];
            *save++ = screen->plane0[0];
            *save++ = screen->plane0[1];
            screen = (PlanarWords far *)&screen->plane0[SCREEN_WIDTH_WORDS];
        }
    }
}

/* 64e7 The other way */
void restore_quick_tile_areas(void)
{
    uint16_t *save = (uint16_t *)quick_tile_save;
    PlanarWords far *screen;
    int16_t tile, row;

    for (tile = 2; tile >= 0; tile--) {
        screen = FARPTR(PlanarWords, work_buffer_segment, quick_tile_offsets[tile]);
        for (row = 0; row < QUICK_TILE_ROWS; row++) {
            screen->plane3[0] = *save++;
            screen->plane3[1] = *save++;
            screen->plane2[0] = *save++;
            screen->plane2[1] = *save++;
            screen->plane1[0] = *save++;
            screen->plane1[1] = *save++;
            screen->plane0[0] = *save++;
            screen->plane0[1] = *save++;
            screen = (PlanarWords far *)&screen->plane0[SCREEN_WIDTH_WORDS];
        }
    }
}

/* 652f The buttons for off-hand item, weapon, selected item and call party, lit while the order is active (bits 6-9) */
void draw_quick_item_tiles(void)
{
    ActionBits action_mode;
    int16_t tile;

    restore_quick_tile_areas();
    action_mode = get_active_hero()->order.action_mode;
    for (tile = QUICK_TILE_LAST; tile >= 0; tile--) {
        set_colour_map(COLOUR_MAP(action_mode & (ACT_CLASS_FIRST_TILE << tile) ? hud_tile_colours_lit : hud_tile_colours_normal));
        draw_hud_object(HUD_QUICK_TILE + tile);
    }
    select_colour_map(RALLY_ICON_COLOURS);
    draw_item_icon(RALLY_ICON_Y, RALLY_ICON_X, ICON_RALLY);
}

/* 656b Saves the columns beside the portraits, 16 x 27 pixels, before the health heads are drawn */
void save_health_columns(void)
{
    uint16_t *save = (uint16_t *)health_column_save;
    Offset offset = HEALTH_COLUMN_OFFSET;
    PlanarWords far *screen;
    int16_t column, row;

    for (column = HERO_COUNT - 1; ; column--) {
        screen = FARPTR(PlanarWords, work_buffer_segment, offset);
        for (row = 0; row < HEALTH_COLUMN_ROWS; row++) {
            *save++ = screen->plane3[0];
            *save++ = screen->plane2[0];
            *save++ = screen->plane1[0];
            *save++ = screen->plane0[0];
            screen = (PlanarWords far *)&screen->plane0[SCREEN_WIDTH_WORDS];
        }
        if (column == 0)
            break;
        offset += health_column_steps[column - 1];
    }
}

/* 65a3 The other way */
void restore_health_columns(void)
{
    uint16_t *save = (uint16_t *)health_column_save;
    Offset offset = HEALTH_COLUMN_OFFSET;
    PlanarWords far *screen;
    int16_t column, row;

    for (column = HERO_COUNT - 1; ; column--) {
        screen = FARPTR(PlanarWords, work_buffer_segment, offset);
        for (row = 0; row < HEALTH_COLUMN_ROWS; row++) {
            screen->plane3[0] = *save++;
            screen->plane2[0] = *save++;
            screen->plane1[0] = *save++;
            screen->plane0[0] = *save++;
            screen = (PlanarWords far *)&screen->plane0[SCREEN_WIDTH_WORDS];
        }
        if (column == 0)
            break;
        offset += health_column_steps[column - 1];
    }
}

/* 65dd Portraits, health and action buttons, after a death or a revival */
void redraw_party_panel(void)
{
    draw_target_segment = work_buffer_segment;
    restore_and_draw_party_panel();
    draw_action_bar();
    draw_target_segment = SEG_BACK_BUFFER;
}

/* 6605 */
void restore_and_draw_party_panel(void)
{
    restore_health_columns();
    draw_party_panel();
}

/* 6608 */
void draw_party_panel(void)
{
    int16_t i;

    draw_portraits();
    save_health_columns();
    for (i = 0; i < HERO_COUNT; i++)
        update_health_column(&heroes[i]);
}

/* 0 dead, 9 unhurt, else 2-9 by eighths of the full hit points */
static uint8_t calc_health_level(HeroRecord *hero)
{
    if ((hero->cell.y & NOT_THERE) || (int16_t)hero->hp < 0)
        return 0;
    if (hero->hp >= hero->hp_max)
        return HEALTH_LEVEL_FULL;
    return (uint16_t)(hero->hp * 8) / hero->hp_max + 2;
}

/* 6625 Redraws the health column if the level has changed: two levels are one head, an even level ends with a half one.
   A lower level restores the saved background and draws the new top head only */
void update_health_column(HeroRecord *hero)
{
    uint8_t level = calc_health_level(hero);
    uint8_t old_level = hero->health_level;
    uint8_t portrait = class_to_portrait[hero->hero_class];
    uint8_t x = LOW(health_column_pos[portrait]);
    uint8_t y = HIGH(health_column_pos[portrait]);
    uint8_t old_top, new_top, rows;
    uint16_t *save;
    PlanarWords far *screen;

    hero->health_level = level;
    if (old_level < level) {
        draw_health_heads_upward(level, x, y, hero, work_buffer_segment);
        return;
    }
    if (old_level == level)
        return;

    new_top = health_level_y[level / 2];
    old_top = health_level_y[old_level / 2];
    if (new_top != old_top) {
        save = (uint16_t *)(health_column_save + portrait * HEALTH_COLUMN_BYTES + old_top * 8);
        screen = FARPTR(PlanarWords, work_buffer_segment, pixel_to_offset(x, (uint8_t)(y + old_top)).offset);
        for (rows = new_top - old_top + 1; rows != 0; rows--) {     /* one more than the head covers */
            screen->plane3[0] = *save++;
            screen->plane2[0] = *save++;
            screen->plane1[0] = *save++;
            screen->plane0[0] = *save++;
            screen = (PlanarWords far *)&screen->plane0[SCREEN_WIDTH_WORDS];
        }
    }
    if (level >= 2)
        draw_health_head((uint8_t)(y + new_top), x, 0, hero, work_buffer_segment);
}

/* 66d4 Draws one head, 16 x 9 pixels. head_index 0 is the top one, a half head at even levels. The others show the luck:
   grey, green when low, red when used up */
void draw_health_head(int16_t y, int16_t x, int16_t head_index, HeroRecord *hero, Segment dst_segment)
{
    Offset offset = pixel_to_offset(x, y).offset;
    uint8_t far *image = health_heads;

    if (head_index == 0 && !(hero->health_level & 1))
        image += HEAD_HALF_OFFSET;
    else if (hero->luck == 0)
        image += 2 * HEAD_IMAGE_BYTES;
    else if (hero->luck < LUCK_LOW)
        image += HEAD_IMAGE_BYTES;
    blit4_masked_aligned(LOW(HEAD_DIMS), HIGH(HEAD_DIMS), (Pixels4 far *)image, offset, dst_segment);
}

/* 670e Draws all heads of a column from the bottom up */
void draw_health_heads_upward(uint16_t level, uint8_t column_x, uint8_t column_y, HeroRecord *hero, Segment dst_segment)
{
    int16_t y = (uint8_t)(column_y + HEAD_BOTTOM);
    int16_t head_index;

    for (head_index = level / 2 - 1; head_index >= 0; head_index--) {
        draw_health_head(y, column_x, head_index, hero, dst_segment);
        y -= HEAD_SPACING;
    }
}

/* 672c Portraits with their stone tiles; the active hero's tile is lit, dead heroes are black. The health columns must
   be drawn again afterwards */
void draw_portraits(void)
{
    HeroRecord *hero;
    int16_t i;

    for (i = 0; i < HERO_COUNT; i++) {
        set_colour_map(COLOUR_MAP(i == selected_hero ? hud_tile_colours_lit : hud_tile_colours_normal));
        draw_hud_object(HUD_PORTRAIT_TILE + i);
    }
    for (i = 0; i < HERO_COUNT; i++) {
        hero = get_hero_by_index(i);
        hero->health_level = 0;
        if (hero->cell.y & NOT_THERE)
            select_colour_map_from(0, colour_maps);
        else
            select_colour_map_from(i, (ColourMap *)hero_colour_maps);
        draw_sprite32(portrait_y[i], portrait_x[i], i * SPRITE_SET_BYTES + PORTRAIT_FRAME, SEG_HERO_SPRITES);
    }
}

/* 679e The selected item, the weapon and the off-hand item of the active hero */
void draw_quick_items(void)
{
    HeroRecord *hero;
    ItemType *type;
    int16_t i;
    uint16_t field;
    uint8_t place, item;

    draw_quick_item_tiles();
    hero = get_active_hero();
    field = EQUIPMENT_FIELD + hero->selected_slot;
    quick_item_fields[0] = field < (uint16_t)1 << 8 ? field : QUICK_FIELD_NONE;
    for (i = 2; i >= 0; i--) {
        field = quick_item_fields[i];
        if (field & SIGN_BIT_WORD)
            continue;
        place = ((uint8_t *)hero)[field];               /* an entry of hero->equipment */
        if (place & SIGN_BIT)
            continue;
        item = hero->inventory[place];
        if (item == ITEM_NONE)
            continue;
        type = &item_types[item];
        if (type->quick_colour_map & SIGN_BIT)
            continue;
        select_colour_map(type->quick_colour_map);
        draw_item_icon((uint8_t)quick_item_pos[i].y, quick_item_pos[i].x, type->quick_icon);
    }
}
