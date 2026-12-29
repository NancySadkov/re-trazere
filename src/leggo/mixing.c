/* The spell mixing screen of the Runemaster: pictures and animations, runes, reagents in the bowl,
   the grammar of spells and the recipe chart. */
#include "leg.h"

#define OBJECT_GFX(offset) FARPTR(uint8_t, SEG_OBJECT_GFX, (offset))    /* pictures of SPELBITS.PAC */

/* 880b Palette of the mixing screen: MCGA 16 DAC colours, VGA two blocks of 8, EGA the palette registers, CGA and Tandy nothing */
void set_mixing_screen_palette(void)
{
    if (video_type > VIDEO_VGA)
        set_dac_registers(0, PALETTE_COLOURS, mixing_palette_vga);
    else if (video_type == VIDEO_VGA) {
        set_dac_registers(0, PALETTE_BLOCK, mixing_palette_vga);
        set_dac_registers(PALETTE_HIGH_DAC, PALETTE_BLOCK, mixing_palette_vga + 3 * PALETTE_BLOCK);
    } else if (video_type >= VIDEO_EGA_FIRST)
        set_ega_registers(0, mixing_palette_ega);
}

/* 886d Copies the background of the small creature from the work buffer to the screen buffer */
void restore_cauldron_background(void)
{
    uint16_t far *from = FARPTR(uint16_t, work_buffer_segment, MIX_CREATURE_OFFSET);
    uint16_t far *to = FARPTR(uint16_t, SEG_BACK_BUFFER, MIX_CREATURE_OFFSET);
    int16_t row, plane;

    for (row = 0; row < MIX_CREATURE_ROWS; row++) {
        for (plane = 0; plane < 4; plane++) {
            to[0] = from[0];
            to[1] = from[1];
            from += PLANE_WORDS;
            to += PLANE_WORDS;
        }
        from -= 4 * PLANE_WORDS - SCREEN_ROW_BYTES / 2;
        to -= 4 * PLANE_WORDS - SCREEN_ROW_BYTES / 2;
    }
}

/* 889e Small creature at the left edge: starts one of 8 scripts now and then, script bytes are 0 blank, 1-3 picture, ff end */
void animate_mixing_idle_creature(void)
{
    uint8_t *script;
    uint8_t picture;

    if (ambient_anim_sequence & SIGN_BIT_WORD) {
        if (random_byte() & MIX_CREATURE_CHANCE_MASK)
            return;
        ambient_anim_sequence = frame_counter & MIX_CREATURE_SCRIPT_MASK;
        ambient_anim_frame = 0;
    }
    script = idle_anim_scripts[ambient_anim_sequence];
    picture = script[ambient_anim_frame];
    if (tick_countdown == 0)
        ambient_anim_frame++;
    if (picture == 0)
        return;
    if (picture & SIGN_BIT) {
        if (tick_countdown == 0)
            ambient_anim_sequence = ANIM_NONE;
        return;
    }
    picture--;
    blit4_opaque(MIX_CREATURE_WORDS, idle_frame_heights[picture], OBJECT_GFX(idle_frame_offsets[picture]), MIX_CREATURE_OFFSET);
}

/* 8909 Bubbling flask; variant and height depend on the pose, the running animation and whether the spell has runes */
void draw_mixing_flask(uint8_t pose)
{
    uint8_t body = pose & POSE_BODY_MASK;
    uint8_t lift = 0;
    uint16_t variant;

    if (body >= POSE_BODY_2) {
        variant = 2;
        if (body == POSE_BODY_2)
            lift = FLASK_LIFTED;
    } else if (current_spell_runes[0] & SIGN_BIT) {
        variant = 0;
        if (body != 0 && (int8_t)(mix_anim_id - MIX_ANIM_STORED) >= 0) {
            lift = FLASK_LIFTED;
            if (mix_anim_id == MIX_ANIM_STORED)
                variant = 1;                        /* the spell has just been stored */
        }
    } else {
        variant = 1;
        if (body != 0 && (int8_t)mix_anim_id > MIX_ANIM_BASE_RUNE)
            lift = FLASK_LIFTED;
    }
    blit4_masked((uint8_t)(lift + flask_positions[variant * 2 + 1]), flask_positions[variant * 2], FLASK_WORDS, flask_heights[variant],
                 OBJECT_GFX(flask_frame_offsets[variant * 4 + (frame_counter & FLASK_FRAME_MASK)]));
}

/* 8976 Lays the foreground of the work buffer over the figure, colour 0 is transparent */
void overlay_mixing_foreground(void)
{
    PlanarWords far *from = FARPTR(PlanarWords, work_buffer_segment, MIX_FOREGROUND_OFFSET);
    PlanarWords far *to = FARPTR(PlanarWords, SEG_BACK_BUFFER, MIX_FOREGROUND_OFFSET);
    uint16_t mask;
    int16_t row, i;

    for (row = 0; row < MIX_FOREGROUND_ROWS; row++) {
        for (i = 0; i < MIX_FOREGROUND_WORDS; i++) {
            mask = ~(from->plane0[i] | from->plane1[i] | from->plane2[i] | from->plane3[i]);
            to->plane0[i] = to->plane0[i] & mask | from->plane0[i];
            to->plane1[i] = to->plane1[i] & mask | from->plane1[i];
            to->plane2[i] = to->plane2[i] & mask | from->plane2[i];
            to->plane3[i] = to->plane3[i] & mask | from->plane3[i];
        }
        from = (PlanarWords far *)((uint8_t far *)from + SCREEN_ROW_BYTES);
        to = (PlanarWords far *)((uint8_t far *)to + SCREEN_ROW_BYTES);
    }
}

/* 89dc Next picture of the Runemaster. A pose byte has the body group in bits 4-5 and the arm group in bits 0-3 */
void animate_runemaster_mixing(void)
{
    uint8_t pose = 0;

    if (!(mix_anim_id & SIGN_BIT)) {
        pose = mix_anim_scripts[mix_anim_id][mix_anim_frame];
        mix_anim_frame++;
        if (pose & SIGN_BIT) {
            mix_anim_id = pose;                     /* ff: end of the script */
            pose = 0;
        }
    }
    draw_mixing_sprite_group(pose >> 4 & 3, mixing_body_groups, mixing_body_parts);
    draw_mixing_flask(pose);
    draw_mixing_sprite_group(pose & POSE_ARM_MASK, mixing_arm_groups, mixing_arm_parts);
    overlay_mixing_foreground();
}

/* 8a31 Draws a group of up to 4 parts of the figure */
void draw_mixing_sprite_group(uint16_t group, uint8_t *groups, MixingPart *parts)
{
    MixingPart *part;
    uint16_t size;
    int16_t i;

    groups += group * POSE_GROUP_PARTS;
    for (i = 0; i < POSE_GROUP_PARTS; i++, groups++) {
        if (*groups & SIGN_BIT)
            return;
        part = &parts[*groups];
        size = mixing_sprite_sizes[part->sprite];
        blit4_masked(part->y, part->x, LOW(size), HIGH(size), OBJECT_GFX(mixing_sprite_offsets[part->sprite]));
    }
}

/* Picture of a reagent */
static void draw_reagent(uint8_t y, int16_t x, uint8_t reagent)
{
    blit4_masked(y, x, LOW(MIX_REAGENT_ICON_DIMS), HIGH(MIX_REAGENT_ICON_DIMS),
                 OBJECT_GFX(MIX_REAGENT_ICONS + reagent * MIX_REAGENT_ICON_BYTES));
}

/* 8a72 Stock numbers and the reagents in the bowl, the last one in front */
void draw_selected_reagents(void)
{
    int16_t x = MIX_BOWL_X;
    uint8_t y = MIX_BOWL_Y;
    int16_t i;

    draw_reagent_stock_counts();
    if (mix_reagent_count & SIGN_BIT)
        return;
    for (i = mix_reagent_count; i >= 0; i--) {
        draw_reagent(y, x, mix_reagent_ids[i]);
        x -= MIX_BOWL_STEP_X;
        y -= MIX_BOWL_STEP_Y;
    }
}

/* 8ab4 Prints the stock of the 8 reagents; it is stored in reversed order */
void draw_reagent_stock_counts(void)
{
    Offset text_pos = MIX_STOCK_TEXT;
    int16_t i;

    text_colour = INK_TEXT;
    text_background_colour = 0;
    for (i = REAGENT_LAST; i >= 0; i--) {
        print_number_3_digits(reagent_stock[i], text_pos);
        text_pos += MIX_STOCK_TEXT_STEP;
    }
}

/* 8ae1 Row of the 8 reagents. Result 0, the finished counter: draw_mixing_screen uses it as text width */
int16_t draw_reagent_icons(void)
{
    uint8_t reagent;

    for (reagent = 0; reagent < REAGENTS; reagent++)
        draw_reagent(MIX_REAGENT_ROW_Y, MIX_REAGENT_ROW_X + reagent * MIX_REAGENT_SPACING, reagent);
    return 0;
}

/* 8b03 All rune buttons and the piece below them */
void draw_rune_panel(void)
{
    int16_t rune;

    for (rune = RUNE_LAST; rune >= 0; rune--)
        draw_rune_button((Rune)rune);
    set_colour_map(&mixing_panel_colour_map);
    blit3(MIX_STATUS_Y, MIX_PANEL_PIECE_X, LOW(MIX_RUNE_GLYPH_DIMS), HIGH(MIX_RUNE_GLYPH_DIMS), OBJECT_GFX(MIX_PANEL_PIECE));
}

/* 8b28 One rune button, marked if selected; the sign is shown only if the party knows the rune */
void draw_rune_button(Rune rune)
{
    int16_t x;
    uint8_t y;

    rune &= RUNE_LAST;
    if (rune < MIX_SHAPE_RUNES) {
        x = MIX_PANEL_X_HIGH << 8 | rune << 4;
        y = MIX_SHAPE_RUNES_Y;
    } else {
        x = MIX_PANEL_X_HIGH << 8 | (rune << 2 & MIX_RUNES_COLUMN_BITS);
        y = (uint8_t)(MIX_RUNES_Y + ((rune & 3) << 4));
    }
    set_colour_map(mix_selected_rune == rune ? &colour_maps[0] : &window_palette);
    blit3(y, x, LOW(MIX_RUNE_BUTTON_DIMS), HIGH(MIX_RUNE_BUTTON_DIMS), OBJECT_GFX(MIX_RUNE_BUTTON));
    set_colour_map(&window_palette);
    if (runes_known & bit_masks_word[rune])
        blit3((uint8_t)(y + 1), x, LOW(MIX_RUNE_GLYPH_DIMS), HIGH(MIX_RUNE_GLYPH_DIMS),
              OBJECT_GFX(MIX_RUNE_GLYPHS + rune * MIX_RUNE_GLYPH_BYTES));
}

/* 8baf Loads the pictures (in a dungeon they replace the furniture) and draws the whole screen */
void draw_mixing_screen(void)
{
    int16_t width_left;

    if (screen_mode_flags & MODE_DUNGEON)
        load_packed_file(path_spelbits_pac, OBJECT_GFX(0));
    unpack_pac(OBJECT_GFX(MIX_BACKGROUND), FARPTR(uint8_t, SEG_BACK_BUFFER, 0));
    draw_rune_panel();
    width_left = draw_reagent_icons();
    txt_mixing_hero_name_word = (uint8_t)((selected_hero & 3) * 2 + WORD_FIRST_HERO);
    print_message(width_left, txt_mixing_hero_name, 0);
    copy_compose_to_work();
    draw_selected_rune_large();
    draw_mixing_status_line();
    draw_selected_reagents();
    print_mixing_spell_number();
    mix_anim_id = MIX_ANIM_IDLE;
    animate_runemaster_mixing();
    set_mixing_screen_palette();
    present_full_screen();
}

/* 8c1b Large picture of the selected rune */
void draw_selected_rune_large(void)
{
    if (mix_selected_rune >= MIX_NO_SELECTION)
        return;
    set_colour_map(&large_rune_colour_map);
    blit3(MIX_LARGE_RUNE_Y, MIX_LARGE_RUNE_X, LOW(MIX_LARGE_RUNE_DIMS), HIGH(MIX_LARGE_RUNE_DIMS),
          OBJECT_GFX(MIX_LARGE_RUNES + mix_selected_rune * (uint16_t)(3 * LOW(MIX_LARGE_RUNE_DIMS) * 2 * HIGH(MIX_LARGE_RUNE_DIMS))));
}

/* 8c4c Bottom line: the runes of the spell as pictures; while a rune is selected or reagents are in the bowl
   the runes as small characters, name of the rune, names of the reagents */
void draw_mixing_status_line(void)
{
    Offset text_pos;
    uint16_t i;
    int16_t x;

    if (mix_selected_rune >= MIX_NO_SELECTION && (mix_reagent_count & SIGN_BIT)) {
        set_colour_map(&window_palette);
        x = 0;
        for (i = 0; i < mix_spell_length; i++) {
            blit3(MIX_STATUS_Y, x, LOW(MIX_RUNE_GLYPH_DIMS), HIGH(MIX_RUNE_GLYPH_DIMS),
                  OBJECT_GFX(MIX_RUNE_GLYPHS + current_spell_runes[i] * MIX_RUNE_GLYPH_BYTES));
            x += MIX_STATUS_SPACING;
        }
        return;
    }

    text_pos = print_control_string(txt_mixing_spell_runes, MIX_STATUS_TEXT);
    text_colour = INK_TEXT;
    if (mix_selected_rune < MIX_NO_SELECTION) {
        text_pos = draw_char(mix_selected_rune, text_pos);
        text_colour = INK_RUNE_NAME;
        print_word(mix_selected_rune, 0, text_pos);
    }
    if (mix_reagent_count & SIGN_BIT)
        return;
    text_pos = MIX_REAGENT_TEXT;
    text_colour = INK_HIGHLIGHT;
    for (i = 0; ; i++) {
        text_pos = print_word((uint8_t)(mix_reagent_ids[i] + WORD_FIRST_REAGENT), 0, text_pos).text_pos;
        if (i >= mix_reagent_count)
            break;
        text_pos = draw_char(CHAR_COMMA, text_pos);
    }
}

/* 8cf9 'Spell n', the slot that the spell will get. The number changes only when no animation runs */
void print_mixing_spell_number(void)
{
    if (spell_slot_rev > SPELL_SLOTS)
        return;
    if (mix_anim_id & SIGN_BIT)
        txt_mixing_spell_digits[0] = number_to_digits(SPELL_SLOTS - spell_slot_rev).units;
    text_background_opaque = 0;
    print_control_string(txt_mixing_spell_number, MIX_SPELL_NUMBER_TEXT);
    text_background_opaque = TEXT_OPAQUE;
}

/* A click in one of the mixing_regions. Result: true if the screen is left */
static bool8 handle_mixing_click(uint16_t region)
{
    switch (mixing_click_handlers[region]) {
    case H_MIX_CLICK_SHAPE_RUNE:
        mix_click_shape_rune();
        break;
    case H_MIX_CLICK_EFFECT_RUNE:
        mix_click_effect_rune();
        break;
    case H_MIX_CLICK_EXIT:
        mix_click_exit();
        return true;
    case H_MIX_CLICK_STORE_SPELL:
        mix_click_store_spell();
        break;
    case H_MIX_CLICK_RESET_SPELL:
        mix_click_reset_spell();
        break;
    case H_RUN_SPELL_LIST_DIALOG:
        run_spell_list_dialog();
        break;
    case H_MIX_CLICK_ADD_REAGENT:
        mix_click_add_reagent();
        break;
    case H_MIX_CLICK_REMOVE_REAGENT_FIRST:
        mix_click_remove_reagent_first();
        break;
    case H_MIX_CLICK_REMOVE_REAGENT_MIDDLE:
        mix_click_remove_reagent_middle();
        break;
    case H_MIX_CLICK_REMOVE_REAGENT_LAST:
        mix_click_remove_reagent_last();
        break;
    case H_MIX_CLICK_MIX_RUNE:
        mix_click_mix_rune();
        break;
    case H_SHOW_RUNE_RECIPE_CHART:
        show_rune_recipe_chart();
        break;
    }
    return false;
}

/* 8d2a The mixing screen, until the player clicks Exit */
void run_spell_mixing_screen(void)
{
    HotAreaHit hit;

    screen_mode_flags |= MODE_SPELL_MIXING;
    clear_back_buffer();
    present_full_screen();
    mix_click_reset_spell();
    draw_mixing_screen();
    ambient_anim_sequence = 0;
    ambient_anim_frame = 0;
    mix_anim_id = MIX_ANIM_IDLE;
    pointer_button_state &= ~POINTER_CLICK;
    for (;;) {
        check_quit_key();
        copy_work_to_compose();
        animate_mixing_idle_creature();
        animate_runemaster_mixing();
        print_mixing_spell_number();
        draw_rune_button(mix_selected_rune);
        draw_selected_rune_large();
        draw_mixing_status_line();
        draw_selected_reagents();
        frame_counter++;
        tick_countdown = FRAME_TICKS_DUNGEON;
        present_flags = PRESENT_ALL;
        present_screen();
        do {
            if (pointer_button_state & POINTER_CLICK) {
                hit = hit_test_rects(MIX_REGIONS_TIMES_2 / 2 - 1, mixing_regions);
                if (!hit.none && handle_mixing_click(hit.index))
                    return;
                pointer_button_state &= ~POINTER_CLICK;
            }
        } while (tick_countdown != 0);
    }
}

/* 8e19 Selects a rune if the party knows it and the spell has room for it */
static void try_select_rune(uint16_t rune)
{
    if ((runes_known & bit_masks_word[rune]) && mix_spell_length < SPELL_RUNES_MAX)
        mix_selected_rune = (Rune)rune;
}

/* 8dc1 Click on Forward, Surround, Missile or Continuous. While mixing, missile_back_direction holds the grammar state */
void mix_click_shape_rune(void)
{
    uint8_t grammar = missile_back_direction;
    uint16_t rune;

    if ((grammar & GRAMMAR_MISSILE_COUNT) >= GRAMMAR_MISSILE_LIMIT)
        return;
    rune = LOW(pointer_x) >> 4;
    if (rune == RUNE_CONTINUOUS) {
        if (grammar & (GRAMMAR_CONTINUOUS_USED | GRAMMAR_MISSILE_FROM_SURROUND))
            return;
    } else if (rune != RUNE_MISSILE && (grammar & GRAMMAR_STEP_USED))
        return;
    try_select_rune(rune);
}

/* 8dfb Click on one of the effect runes 4-15 */
void mix_click_effect_rune(void)
{
    uint16_t row = (uint16_t)(pointer_y - MIX_RUNES_Y) >> 4;

    try_select_rune(row + ((pointer_x & MIX_RUNES_COLUMN_BITS) >> 2));
}

/* 8e35 Exit; run_spell_mixing_screen returns after it */
void mix_click_exit(void)
{
    screen_mode_flags &= ~MODE_SPELL_MIXING;
}

/* 8e43 Stores the spell in the current slot. Without a free slot the list of spells opens */
void mix_click_store_spell(void)
{
    Rune *node;
    uint8_t slot;
    int16_t i;

    while (spell_slot_rev > SPELL_SLOT_LAST)
        if (find_free_spell_slot() < 0) {
            run_spell_list_dialog();
            return;
        }
    slot = SPELL_SLOT_LAST - spell_slot_rev;
    if (mix_spell_length != 0) {
        prepared_spell_charges[slot] = 1;
        if (prepared_spells[slot] != NO_ADDRESS(Rune))
            free_node16((SpellNode *)prepared_spells[slot]);
        node = (Rune *)alloc_node16();
        prepared_spells[slot] = node;
        for (i = 0; i < SPELL_RUNES_MAX; i++)
            node[i] = current_spell_runes[i];
        mix_click_reset_spell();
    }
    mix_anim_id = MIX_ANIM_STORED;
    mix_anim_frame = 0;
}

/* 8e8d Starts a new spell. Reagents in the bowl are lost */
void mix_click_reset_spell(void)
{
    int16_t i;

    for (i = 0; i < SPELL_RUNES_MAX; i++)
        current_spell_runes[i] = RUNE_END;
    mix_reagent_count = LOW(COUNT_NONE);
    mix_selected_rune = RUNE_END;
    find_free_spell_slot();
    missile_back_direction = 0;
    mix_spell_length = 0;
    mix_anim_id = MIX_ANIM_RESET;
    mix_anim_frame = 0;
}

/* 8ebe Selects the first free spell slot. Result: 9 - slot, negative if there is none */
int8_t find_free_spell_slot(void)
{
    int16_t slot;

    for (slot = 0; slot < SPELL_SLOTS; slot++)
        if (prepared_spells[slot] == NO_ADDRESS(Rune))
            break;
    spell_slot_rev = (uint8_t)(SPELL_SLOT_LAST - slot);
    return spell_slot_rev;
}

/* 8ed2 Puts the clicked reagent into the bowl, up to 3, if there is one in stock */
void mix_click_add_reagent(void)
{
    uint8_t index = mix_reagent_count + 1;
    uint16_t x;
    uint16_t reagent;

    if (index >= BOWL_MAX)
        return;
    x = pointer_x - MIX_REAGENT_ROW_X;
    if ((x & MIX_REAGENT_SPACING_MASK) >= MIX_REAGENT_WIDTH)
        return;
    reagent = x >> 5;
    mix_reagent_ids[index] = (Reagent)reagent;
    mix_reagent_count = index;
    reagent = LOW(reagent ^ REAGENT_LAST);
    if ((int16_t)--reagent_stock[reagent] < 0) {
        reagent_stock[reagent] = 0;
        mix_reagent_count--;
    }
}

/* 8f22 Takes a reagent out of the bowl, counted from the last one */
static void take_back_reagent(uint16_t from_last)
{
    uint16_t last = mix_reagent_count;
    uint16_t index;
    Reagent reagent;

    if ((last & SIGN_BIT) || last < from_last)
        return;
    index = last - from_last;
    reagent = mix_reagent_ids[index];
    do {
        mix_reagent_ids[index] = mix_reagent_ids[index + 1];    /* also reads the byte behind the three */
    } while (++index < last);
    mix_reagent_count--;
    reagent_stock[reagent ^ REAGENT_LAST]++;
}

/* 8f16 Takes back the reagent two before the last */
void mix_click_remove_reagent_first(void)
{
    take_back_reagent(2);
}

/* 8f1b Takes back the reagent before the last */
void mix_click_remove_reagent_middle(void)
{
    take_back_reagent(1);
}

/* 8f20 Takes back the last reagent */
void mix_click_remove_reagent_last(void)
{
    take_back_reagent(0);
}

/* Do the reagents ids[0]..ids[last] make the rune, each used once? */
static bool8 reagents_fit_rune(Rune rune, int16_t last)
{
    uint8_t used = 0;
    uint8_t mask;

    for (; last >= 0; last--) {
        mask = bit_masks_byte[mix_reagent_ids[last]];
        if (used & mask)
            return false;
        used |= mask;
    }
    return used == rune_reagent_masks[rune];
}

/* 8f4f Mixes the selected rune from the reagents in the bowl and adds it to the spell. Wrong reagents spoil the whole spell */
void mix_click_mix_rune(void)
{
    Rune rune = mix_selected_rune;
    uint8_t last_reagent;
    uint8_t grammar;
    int16_t i;

    if (rune >= MIX_NO_SELECTION)
        return;
    mix_selected_rune = MIX_NO_SELECTION;
    last_reagent = mix_reagent_count;
    if (last_reagent & SIGN_BIT)
        return;
    mix_anim_id = rune < RUNE_FIRST_EFFECT ? MIX_ANIM_BASE_RUNE : MIX_ANIM_EFFECT_RUNE;
    mix_anim_frame = 0;
    mix_reagent_count = LOW(COUNT_NONE);
    if (!reagents_fit_rune(rune, last_reagent)) {
        mix_click_reset_spell();
        mix_anim_id = MIX_ANIM_FAILED;
        return;
    }

    current_spell_runes[mix_spell_length] = rune;
    mix_spell_length++;
    if (rune >= RUNE_FIRST_EFFECT)
        return;
    grammar = missile_back_direction | GRAMMAR_CONTINUOUS_USED;
    if (rune != RUNE_CONTINUOUS) {
        grammar ^= GRAMMAR_STEP_BITS;
        if (rune == RUNE_MISSILE) {
            for (i = mix_spell_length; i >= 0; i--)
                if (current_spell_runes[i] == RUNE_SURROUND) {
                    grammar |= GRAMMAR_MISSILE_FROM_SURROUND;
                    break;
                }
            grammar = (grammar & GRAMMAR_MISSILE_KEEP) + 1;
        }
    }
    missile_back_direction = grammar;
}

/* 8fda Shows the recipe chart until a click */
void show_rune_recipe_chart(void)
{
    uint8_t y = 0;
    int16_t row;

    draw_rune_recipe_chart();
    for (row = CHART_ROWS_LAST; row >= 0; row--) {
        draw_hline(0, y, CHART_WIDTH, CHART_LINE_COLOUR);
        y += CHART_ROW_PIXELS;
    }
    draw_vline(0, 0, CHART_HEIGHT, CHART_LINE_COLOUR);
    draw_vline(CHART_COLUMN_2, 0, CHART_HEIGHT, CHART_LINE_COLOUR);
    draw_vline(CHART_RIGHT, 0, CHART_HEIGHT, CHART_LINE_COLOUR);
    present_full_screen();
    pointer_button_state &= ~POINTER_CLICK;
    while (!(pointer_button_state & POINTER_CLICK))
        ;
}

/* 901a Two columns of 8 rows: sign, name and reagents of each known rune */
void draw_rune_recipe_chart(void)
{
    int16_t rune, reagent;
    int16_t x, y;

    clear_back_buffer();
    set_colour_map(&window_palette);
    for (rune = RUNE_LAST; rune >= 0; rune--) {
        if (!(runes_known & bit_masks_word[rune]))
            continue;
        txt_chart_rune_word = (Rune)rune;
        x = rune & 8 ? CHART_COLUMN_2 : 0;
        y = (rune & 7) * CHART_ROW_PIXELS;
        blit3((uint8_t)(y + 5), x, LOW(MIX_RUNE_GLYPH_CHART_DIMS), HIGH(MIX_RUNE_GLYPH_CHART_DIMS),
              OBJECT_GFX(MIX_RUNE_GLYPHS + rune * MIX_RUNE_GLYPH_BYTES));
        x += CHART_FIRST_REAGENT_X;
        for (reagent = REAGENT_LAST; reagent >= 0; reagent--)
            if (rune_reagent_masks[rune] & bit_masks_byte[reagent]) {
                draw_reagent((uint8_t)y, x, (uint8_t)reagent);
                x += CHART_REAGENT_SPACING;
            }
        txt_chart_rune_column = (uint8_t)((int16_t)(x + 8) >> 3);
        txt_chart_rune_row = (uint8_t)((int16_t)(y + 9) >> 3);
        print_message(-1, txt_chart_rune_name, 0);  /* negative width: no blanks behind the name */
    }
}
