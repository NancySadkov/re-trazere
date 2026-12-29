/* Drawing of the inventory screen: frame, portraits, item grid, header and statistics of the selected hero.
   Everything goes to the back buffer. */
#include "leg.h"

#define PIECE_BLIT(y, x, dims, image) blit3((y), (x), LOW(dims), HIGH(dims), (image))
#define BUTTON_IMAGE_WORDS 48

/* The four command icons; a cross covers the disk icon where saving is forbidden */
static void draw_command_icons(void)
{
    int16_t button;

    for (button = 3; button >= 0; button--) {
        select_colour_map(inventory_button_colours[button ^ 3]);
        PIECE_BLIT(button >= 2 ? BUTTON_Y_TOP : BUTTON_Y_BOTTOM, (button & 1) ? BUTTON_X_LEFT : BUTTON_X_RIGHT, BUTTON_DIMS,
                   (uint8_t *)(inventory_button_images + (button ^ 3) * BUTTON_IMAGE_WORDS));
    }
    if (screen_mode_flags & MODE_SAVE_FORBIDDEN) {
        select_colour_map(CROSS_COLOUR_MAP);
        PIECE_BLIT(BUTTON_Y_TOP, BUTTON_X_RIGHT, CROSS_DIMS, FARPTR(uint8_t, SEG_OBJECT_GFX, CROSS_IMAGE));
    }
}

/* Upper or lower border: a row of 18 tiles, returns the x behind it */
static uint16_t draw_border_tiles(uint8_t y, uint8_t *image)
{
    uint16_t x = BORDER_TILES_X;
    int16_t tiles;

    for (tiles = BORDER_TILES; tiles != 0; tiles--) {
        PIECE_BLIT(y, x, BORDER_TILE_DIMS, image);
        x += BORDER_TILE_WIDTH;
    }
    return x;
}

static void draw_screen_border(void)
{
    uint16_t x;
    uint8_t y;
    int16_t piece;

    set_colour_map(&window_palette);
    PIECE_BLIT(BORDER_TOP_Y, 0, BORDER_TOP_LEFT_DIMS, border_top_left_image);
    x = draw_border_tiles(BORDER_TOP_Y, border_top_image);
    PIECE_BLIT(BORDER_TOP_Y, x, BORDER_RIGHT_DIMS, border_top_right_image);
    PIECE_BLIT(BORDER_BOTTOM_LEFT_Y, 0, BORDER_BOTTOM_LEFT_DIMS, border_bottom_left_image);
    x = draw_border_tiles(BORDER_BOTTOM_Y, border_bottom_image);
    PIECE_BLIT(BORDER_BOTTOM_Y, x, BORDER_RIGHT_DIMS, border_bottom_right_image);
    y = LOW(BORDER_LEFT_YX);
    for (piece = HIGH(BORDER_LEFT_YX); piece != 0; piece--) {
        PIECE_BLIT(y, 0, BORDER_LEFT_DIMS, border_left_image);
        y += BORDER_LEFT_ROWS;
    }
}

/* 0a34 The whole inventory screen */
void draw_inventory_screen(void)
{
    int16_t colour;
    uint8_t y;

    draw_inventory_wallpaper();
    fill_rect(SCREEN_RIGHT_MARGIN_X, 0, SCREEN_WIDTH - SCREEN_RIGHT_MARGIN_X, SCREEN_ROWS, 0);
    fill_rect(0, 0, 8, SCREEN_ROWS, 0);
    fill_rect(0, 0, SCREEN_WIDTH, 8, 0);
    fill_rect(0, SCREEN_BOTTOM_MARGIN_Y, SCREEN_WIDTH, 8, 0);
    fill_rect(INV_PANEL_X, INV_PANEL_Y, INV_PANEL_WIDTH, INV_PANEL_HEIGHT, 0);
    draw_portrait_frames();
    draw_item_slot_grid(item_slot_corner, SLOT_GRID_X, SLOT_GRID_Y, SLOT_COLUMNS, SLOT_MIRROR_X, SLOT_MIRROR_Y, SLOT_CORNER_DIMS);
    draw_item_slot_grid(button_slot_corner, SLOT_BUTTONS_X, SLOT_GRID_Y, 2, SLOT_MIRROR_X, SLOT_MIRROR_Y, SLOT_CORNER_DIMS);
    draw_command_icons();
    draw_ornate_window(STATS_PANEL_X, STATS_PANEL_Y, STATS_PANEL_WIDTH, STATS_PANEL_HEIGHT);
    y = LOW(STATS_LINES_YX);
    for (colour = STATS_LINE_COLOUR_FIRST; colour >= STATS_LINE_COLOUR_LAST; colour--)
        draw_hline(STATS_LINE_X, y++, STATS_LINE_WIDTH, screen_colour_table[colour]);
    draw_screen_border();
    draw_inventory_header();
    refresh_inventory_contents();
}

/* 0bbd Items and statistics of the selected hero. Attack and defence are those of a fight against himself with the
   equipped weapon, without guard and backstab */
void refresh_inventory_contents(void)
{
    HeroRecord *hero;
    uint16_t saved_attack_bonus, saved_defence_bonus;
    uint16_t value;
    uint8_t blanks;
    uint8_t hero_index;
    uint8_t *layout;
    int16_t number;
    int16_t armour;
    NumberField *field;
    Offset text_pos;

    draw_inventory_items();
    fill_rect(STATS_TEXT_X, STATS_TEXT_Y, STATS_TEXT_WIDTH, STATS_TEXT_HEIGHT, STATS_TEXT_COLOUR);
    hero = calc_selected_character_stats();
    saved_attack_bonus = hero->attack_bonus;
    saved_defence_bonus = hero->defence_bonus;
    hero_index = selected_hero & 3;
    guard_flag = FLAG_OFF;
    backstab_flag = FLAG_OFF;
    calc_attack_and_defence(hero, hero, hero_index, hero_index);
    hero->attack_bonus = combat.attack;
    hero->defence_bonus = combat.defence;

    layout = stat_display_layout;
    for (number = STATS_COUNT_LAST; number >= 0; number--) {
        value = *(uint16_t *)((uint8_t *)hero + layout[0]);
        if (number >= STAT_BYTE_FIRST)
            value = LOW(value);
        blanks = 0;
        if (layout[0] != STATS_HP_FIELD && value < TWO_DIGITS) {
            blanks = NUM_BLANK_1;
            if (value < ONE_DIGIT)
                blanks |= NUM_BLANK_2;
        }
        field = (NumberField *)((uint8_t *)&txt_statistics + layout[1]);
        field->number_hi = 0;
        field->blanks = blanks;
        field->number_lo = value;
        layout += 2;
    }
    hero->defence_bonus = saved_defence_bonus;
    hero->attack_bonus = saved_attack_bonus;

    armour = ARMOUR_DISPLAY_BASE - hero->armour;
    txt_statistics.armour_sign = ASCII_PLUS;
    if (armour < 0) {
        armour = -armour;
        txt_statistics.armour_sign = ASCII_MINUS;
    }
    txt_statistics.armour_value = armour;
    txt_statistics.armour_blanks = LOW(armour) < ONE_DIGIT ? NUM_BLANK_1 : 0;
    value = hero->hp;
    text_pos = print_control_string_set_ds((uint8_t *)&txt_statistics, DATA_OFFSET(hero));
    print_number_3_digits(value, text_pos);
}

/* 0c85 Portraits (the selected one in its own colours), name, level, class, steed, experience / 8 and gold */
void draw_inventory_header(void)
{
    HeroRecord *hero;
    uint32_t experience;
    uint8_t y = PORTRAIT_Y;
    uint8_t hero_index;
    TextCursor cursor;
    Offset text_pos;

    for (hero_index = 0; hero_index < HERO_COUNT; hero_index++) {
        if (hero_index == selected_hero)
            select_colour_map_from(hero_index, (ColourMap *)hero_colour_maps);
        else
            select_colour_map_from(0, colour_maps);
        draw_hero_sprite(y, PORTRAIT_X, hero_index * HERO_BANK_BYTES + PORTRAIT_FRAME);
        y += PORTRAIT_SPACING;
    }
    hero = get_active_hero();
    txt_character_name_line.home_word = selected_hero + HOME_NAME_WORD;
    txt_character_name_line.first_name_word = selected_hero * 2 + HERO_NAME_WORD;
    txt_character_name_line.last_name_word = selected_hero * 2 + HERO_NAME_WORD + 1;
    cursor = print_message(MESSAGE_WIDTH_LAST, (uint8_t *)&txt_character_name_line, DATA_OFFSET(hero));
    txt_level_line.level = hero->level;
    text_pos = print_control_string((uint8_t *)&txt_level_line, DATA_OFFSET(hero));
    cursor = print_word(selected_hero + CLASS_NAME_WORD, cursor.width_left, text_pos);
    cursor = pad_with_spaces(3, cursor.text_pos);
    text_pos = print_control_string(txt_steed_line, cursor.text_pos);
    print_word(steed_type + STEED_NAME_WORD, cursor.width_left, text_pos);

    experience = ((uint32_t)hero->experience_hi << WORD_BITS | hero->experience_lo) >> 3;
    txt_experience_gold_line.experience_hi = (uint16_t)(experience >> WORD_BITS);
    txt_experience_gold_line.experience_lo = (uint16_t)experience;
    txt_experience_gold_line.gold_hi = hero->gold_hi;
    txt_experience_gold_line.gold_lo = hero->gold_lo;
    print_control_string((uint8_t *)&txt_experience_gold_line, DATA_OFFSET(hero));
}

/* 0d39 Attributes of the selected hero, see compute_effective_stats */
HeroRecord *calc_selected_character_stats(void)
{
    HeroRecord *hero = get_active_hero();

    compute_effective_stats((HeroStatView *)hero);
    return hero;
}

/* 0d3c Current attributes = base values + bonuses of the equipped items + the song of the Troubadour */
void compute_effective_stats(HeroStatView *hero)
{
    int16_t i;
    ItemType *type;
    uint8_t field;
    uint8_t amount;

    hero->attack_bonus = 0;
    hero->defence_bonus = 0;
    for (i = STAT_BYTES_LAST; i >= 0; i -= 2)
        hero->stat_bytes[i] = hero->stat_bytes[i + 1];
    for (i = EQUIP_SLOT_LAST; i >= 0; i--)
        if (!(hero->equipment[i] & SIGN_BIT)) {
            type = &item_types[hero->inventory[hero->equipment[i]]];
            if ((type->flags & ITEMF_TYPE_BITS) == ITEMF_TYPE_STAT)
                hero->stat_bytes[(type->param & STAT_INDEX_MASK) * 2] += type->param >> 3;
        }
    if (active_song == SONG_NONE)
        return;
    field = song_stat_offsets[active_song & SONG_MASK];
    if (field & SIGN_BIT)
        return;
    amount = active_song >> 3;
    if (hero->hero_class == CLASS_TROUBADOUR)
        amount *= 2;
    if (field == SONG_DEFENCE_FIELD)
        hero->defence_bonus += (uint16_t)(amount * SONG_DEFENCE_FACTOR) >> 1;
    else
        hero->stat_bytes[field] += amount;
}

/* 0dc7 Two rows of slots, 24x24 pixels each, made of a mirrored corner */
void draw_item_slot_grid(uint8_t *corner_image, uint16_t x, uint8_t y, uint16_t columns, uint16_t mirror_dx, uint8_t mirror_dy, uint16_t dims)
{
    int16_t row;
    uint16_t column;

    for (row = 2; row != 0; row--) {
        for (column = 0; column < columns; column++)
            blit3_four_way_mirror(mirror_dx, y, mirror_dy, x + column * SLOT_SIZE, LOW(dims), HIGH(dims), corner_image);
        y += SLOT_SIZE;
    }
}

/* Outline of a carried item: held, equipped or both */
static uint16_t item_outline_colour(HeroRecord *hero, uint8_t slot)
{
    int16_t i;
    uint16_t colour = hero->held_index == slot ? OUTLINE_HELD : OUTLINE_UNCHANGED;

    for (i = EQUIP_SLOT_LAST; i >= 0; i--)
        if (hero->equipment[i] == slot)
            return colour == OUTLINE_HELD ? OUTLINE_HELD_EQUIPPED : OUTLINE_EQUIPPED;
    return colour;
}

/* 0de2 The 16 carried items; below them the name of the held item, or "<name> can't use that" if txt_held_item_line
   starts with the end code */
void draw_inventory_items(void)
{
    HeroRecord *hero = get_active_hero();
    ItemType *type;
    int16_t slot;
    uint8_t y;
    uint16_t x;
    Offset text_pos;
    uint8_t request;
    uint8_t position;
    TextCursor cursor;

    for (slot = INVENTORY_LAST; slot >= 0; slot--) {
        y = slot >= SLOT_COLUMNS ? ITEM_ICON_ROW2_Y : ITEM_ICON_ROW1_Y;
        x = slot % SLOT_COLUMNS * SLOT_SIZE + ITEM_ICON_X;
        fill_rect(x, y, ITEM_ICON_SIZE, ITEM_ICON_SIZE, ITEM_ICON_COLOUR);
        if (hero->inventory[slot] != ITEM_NONE) {
            type = &item_types[hero->inventory[slot]];
            select_colour_map(type->colour_map);
            draw_icon_with_outline(ITEM_ICON_IMAGE + (type->icon & WITHOUT_SIGN_BIT) * ITEM_ICON_SPRITE_BYTES, x, y + 1,
                                   item_outline_colour(hero, slot));
        }
    }

    request = txt_held_item_line[0];
    txt_held_item_line[0] = TXT_CURSOR;
    if (request == MSG_CLOSE) {
        txt_held_item_line[7] = MSG_CLOSE;
        cursor = print_message(MESSAGE_WIDTH_LAST, txt_held_item_line, DATA_OFFSET(hero));
        text_pos = print_control_string(txt_held_item_line, cursor.text_pos);
        cursor = print_word((selected_hero + CANNOT_USE_NAME_BASE) * 2, cursor.width_left, text_pos);
        print_control_string_set_ds(txt_cannot_use, cursor.text_pos);
        return;
    }
    txt_held_item_line[7] = (hero->held_index & SIGN_BIT) ? MSG_CLOSE : TXT_ITEM_WORD;
    type = &item_types[hero->inventory[hero->held_index]];      /* reads behind the inventory if no item is held; not shown then */
    txt_held_item_line[8] = type->name_word1;
    txt_held_item_line[9] = TXT_ITEM_WORD;
    position = type->name_word2 != ITEM_WORD_NONE ? HELD_LINE_END_2_WORDS : HELD_LINE_END_2_WORDS - 1;
    txt_held_item_line[position] = type->name_word2;
    print_message(MESSAGE_WIDTH_LAST, txt_held_item_line, DATA_OFFSET(hero));
}

/* 0eec Icon of 16x15 pixels, image = its offset in the tile segment; its shape is first drawn in the outline colour at the 8 neighbour positions */
void draw_icon_with_outline(Offset image, uint16_t x, uint8_t y, uint16_t outline_colour)
{
    int16_t pass;
    int8_t far *offset;

    expand_end_or_outline_hook = OPCODE_NOP;
    if (outline_colour != OUTLINE_UNCHANGED)
        for (pass = OUTLINE_POINTS; pass != 0; pass--) {
            outline_colour_bits = outline_colour;
            offset = &outline_offsets[(pass - 1) * 2];
            PIECE_BLIT(y + offset[1], WORD(HIGH(x), LOW(x) + offset[0]), ITEM_ICON_DIMS, FARPTR(uint8_t, SEG_TILES, image));
        }
    expand_end_or_outline_hook = OPCODE_RET;
    outline_colour_bits = OUTLINE_UNCHANGED;
    PIECE_BLIT(y, x, ITEM_ICON_DIMS, FARPTR(uint8_t, SEG_TILES, image));
}

/* 0f3a Frames of the four portraits with the ornaments that join them */
void draw_portrait_frames(void)
{
    uint8_t y = PORTRAIT_FRAME_Y;
    int16_t i;

    select_colour_map(PORTRAIT_FRAME_COLOURS);
    for (i = HERO_COUNT; i != 0; i--) {
        blit3_four_way_mirror(PORTRAIT_FRAME_MIRROR_X, y, PORTRAIT_FRAME_MIRROR_Y, PORTRAIT_FRAME_X, LOW(PORTRAIT_FRAME_DIMS),
                              HIGH(PORTRAIT_FRAME_DIMS), portrait_frame_corner);
        clear_portrait_oval(PORTRAIT_FRAME_X, y, PORTRAIT_FRAME_MIRROR_Y);      /* the colour is what was left in the register */
        y += PORTRAIT_SPACING;
    }
    PIECE_BLIT(PORTRAIT_END_TOP_Y, PORTRAIT_END_X, PORTRAIT_END_DIMS, portrait_frame_end);
    blit3_flip_v(PORTRAIT_END_BOTTOM_Y, PORTRAIT_END_X, LOW(PORTRAIT_END_DIMS), HIGH(PORTRAIT_END_DIMS), portrait_frame_end);
    y = PORTRAIT_JOINT_Y;
    for (i = HERO_COUNT - 1; i != 0; i--) {
        PIECE_BLIT(y, PORTRAIT_JOINT_X, PORTRAIT_JOINT_DIMS, portrait_frame_joint);
        y += PORTRAIT_SPACING;
    }
}

/* 0fb2 Fills an oval; draw_hline uses the low 4 bits of the colour */
void clear_portrait_oval(uint16_t x, uint8_t y, uint8_t colour)
{
    uint16_t width = OVAL_FIRST_WIDTH;
    uint8_t inset;
    int16_t i;

    x += OVAL_X;
    y += OVAL_Y;
    for (i = 0; i < OVAL_INSETS; i++) {
        inset = portrait_oval_insets[i];
        x -= inset;
        width += inset * 2;
        draw_hline(x, y++, width, colour);
    }
    for (i = OVAL_INSETS - 1; i != 0; i--) {
        inset = portrait_oval_insets[i];
        x += inset;
        width -= inset * 2;
        draw_hline(x, y++, width, colour);
    }
}
