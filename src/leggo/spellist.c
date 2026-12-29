/* The dialog 'Spells In Use' of the mixing screen: select, swap, delete spells, make more castings,
   show the recipe. The list itself is also used by the cast menu of the dungeon. */
#include "leg.h"

static void redraw_spell_list_rows(void);

/* A click on one of the spell_list_regions 1-4. Result: true if the dialog ends */
static bool8 handle_spell_list_click(uint16_t action, uint8_t hovered_slot_rev);

/* 90c9 The dialog, until a click outside. spell_slot_rev is 9 - selected slot */
void run_spell_list_dialog(void)
{
    HotAreaHit hit;
    uint8_t hovered_slot_rev;
    uint16_t row;

    draw_spell_list_panel();
    draw_spell_list_buttons(BUTTON_NONE);
    for (;;) {
        pointer_button_state &= ~POINTER_CLICK;
        present_flags = PRESENT_ALL;
        present_screen();
        restore_cauldron_background();
        animate_mixing_idle_creature();
        frame_counter++;
        if (tick_countdown == 0)
            tick_countdown = FRAME_TICKS_DUNGEON;

        hit = hit_test_rects(SPELL_LIST_REGIONS_X2 / 2, spell_list_regions);
        hovered_slot_rev = SPELL_SLOT_NONE;
        if (hit.index == SPELL_LIST_REGION_ROWS) {
            row = pointer_y;
            if (row >= SPELL_LIST_ROWS_Y) {
                row = (uint16_t)(row - SPELL_LIST_ROWS_Y) >> 3;
                if (row < SPELL_SLOTS)
                    hovered_slot_rev = (uint8_t)(SPELL_SLOT_LAST - row);
            }
        }
        draw_spell_slot_numbers(spell_slot_rev, hovered_slot_rev);
        draw_spell_list_buttons((hit.index - 1) ^ 3);
        if (!(pointer_button_state & POINTER_CLICK))
            continue;
        if (hit.none)
            break;
        if (hit.index != 0 && handle_spell_list_click(hit.index - 1, hovered_slot_rev))
            return;
    }
    if ((spell_slot_rev & SIGN_BIT)
        || spell_slot_rev <= SPELL_SLOT_LAST && prepared_spells[SPELL_SLOT_LAST - spell_slot_rev] != NO_ADDRESS(Rune))
        find_free_spell_slot();
}

/* 9178 Ends the dialog when no spell is selected (the original drops a return address) */
void spell_list_abort_action(void)
{
    if (spell_slot_rev & SIGN_BIT)
        find_free_spell_slot();
}

/* 9185 Click on a slot selects it; if a spell is already selected the two change places */
void spell_list_click_slot(uint8_t clicked_slot_rev, uint16_t *spells)
{
    uint8_t selected, clicked;
    uint8_t charges;
    Rune *spell;

    if (spell_slot_rev > SPELL_SLOT_LAST || spells[SPELL_SLOT_LAST - spell_slot_rev] == NODE_NONE) {
        spell_slot_rev = clicked_slot_rev;
        return;
    }
    selected = SPELL_SLOT_LAST - spell_slot_rev;
    clicked = SPELL_SLOT_LAST - clicked_slot_rev;
    charges = prepared_spell_charges[selected];
    prepared_spell_charges[selected] = prepared_spell_charges[clicked];
    prepared_spell_charges[clicked] = charges;
    spell = prepared_spells[selected];
    prepared_spells[selected] = prepared_spells[clicked];
    prepared_spells[clicked] = spell;
    spell_slot_rev = SPELL_SLOT_NONE;
    redraw_spell_list_rows();
}

/* 91cb Deletes the selected spell */
void spell_list_delete_spell(void)
{
    Rune *spell;
    uint8_t slot;

    if (spell_slot_rev > SPELL_SLOT_LAST)
        return;
    slot = SPELL_SLOT_LAST - spell_slot_rev;
    prepared_spell_charges[slot] = 0;
    spell = prepared_spells[slot];
    if (spell == NO_ADDRESS(Rune))
        return;
    prepared_spells[slot] = NO_ADDRESS(Rune);
    spell_slot_rev = SPELL_SLOT_NONE;
    free_node16((SpellNode *)spell);
    redraw_spell_list_rows();
}

/* 9275 Shows the window drawn over the dialog until a click, then the dialog again */
static void wait_click_and_redraw_list(void)
{
    present_flags = PRESENT_ALL;
    present_screen();
    pointer_button_state &= ~POINTER_CLICK;
    while (!(pointer_button_state & POINTER_CLICK))
        ;
    pointer_button_state &= ~POINTER_CLICK;
    copy_work_to_compose();
    print_mixing_spell_number();
    draw_reagent_stock_counts();
    draw_spell_list_panel();
    draw_spell_list_buttons(BUTTON_NONE);
}

static void show_spell_list_warning(uint8_t *text)
{
    spell_slot_rev = SPELL_SLOT_NONE;
    draw_ornate_window(MIX_WARNING_X, MIX_WARNING_Y, MIX_WARNING_WIDTH, MIX_WARNING_HEIGHT);
    print_control_string(text, 0);
    wait_click_and_redraw_list();
}

/* Is there enough of all reagents counted by count_spell_reagents? The stock is stored in reversed order */
static bool8 reagents_in_stock(void)
{
    int16_t i;

    for (i = 0; i < REAGENTS; i++)
        if (reagent_stock[REAGENT_LAST - i] < reagent_need_counts[i])
            return false;
    return true;
}

/* One more casting of the selected spell. Result: true if the dialog ends: nothing selected, or too few reagents */
static bool8 mix_one_more_casting(void)
{
    uint8_t slot = SPELL_SLOT_LAST - spell_slot_rev;
    int16_t i;

    if (spell_slot_rev > SPELL_SLOT_LAST) {
        spell_list_abort_action();
        return true;
    }
    if (prepared_spell_charges[slot] >= CASTINGS_MAX) {
        show_spell_list_warning(txt_limit_of_99);
        return false;
    }
    if (prepared_spells[slot] == NO_ADDRESS(Rune)) {
        spell_list_abort_action();
        return true;
    }
    count_spell_reagents(prepared_spells[slot]);
    if (!reagents_in_stock()) {
        show_spell_list_warning(txt_ingredients_low);
        return true;                                /* the original drops the return address here, too */
    }
    for (i = 0; i < REAGENTS; i++)
        reagent_stock[REAGENT_LAST - i] -= reagent_need_counts[i];
    prepared_spell_charges[slot]++;
    draw_reagent_stock_counts();
    redraw_spell_list_rows();
    return false;
}

/* 91f5 Mixes the selected spell once more; run_spell_list_dialog needs the result of mix_one_more_casting */
void spell_list_mix_another(void)
{
    mix_one_more_casting();
}

/* 92a4 Shows the runes of the selected spell and the reagents of one casting */
void spell_list_show_recipe(Offset *spells)
{
    uint8_t slot = SPELL_SLOT_LAST - spell_slot_rev;
    Rune *runes;
    uint8_t rune_count;
    uint8_t height;
    Offset text_pos, name_pos;
    int16_t i;

    if (spell_slot_rev > SPELL_SLOT_LAST)
        return;
    spell_slot_rev = SPELL_SLOT_NONE;
    txt_listing_spell_digit = slot == SPELL_SLOT_LAST ? CHAR_1 - 1 : CHAR_1 + slot;     /* 0 stands for 10 */
    if (spells[slot] & SIGN_BIT_WORD)
        return;
    runes = DATA_PTR(Rune, spells[slot]);
    rune_count = (uint8_t)(SPELL_RUNES_LAST - count_spell_reagents(runes));
    txt_listing_runes_column = (uint8_t)(RECIPE_COLUMNS - rune_count) >> 1;
    draw_ornate_window(RECIPE_RUNES_X, RECIPE_RUNES_Y, RECIPE_RUNES_WIDTH, (uint8_t)(rune_count * 8 + RECIPE_RUNES_HEIGHT));
    text_pos = print_control_string(txt_listing_of_spell, 0);
    print_raw_n(rune_count - 1, runes, text_pos);
    text_colour = INK_TITLE;
    text_pos = RECIPE_RUNES_TEXT;
    for (i = 0; i < SPELL_RUNES_MAX && !(runes[i] & SIGN_BIT); i++) {
        print_word(runes[i], 0, text_pos);
        text_pos += TEXT_ROW_BYTES;
    }

    height = RECIPE_REAGENTS_HEIGHT;
    for (i = 0; i < REAGENTS; i++)
        if (reagent_need_counts[i] != 0)
            height += RECIPE_LINE_PIXELS;
    draw_ornate_window(RECIPE_REAGENTS_X, RECIPE_REAGENTS_Y, RECIPE_REAGENTS_WIDTH, height);
    text_pos = print_control_string(txt_ingredients, 0);
    for (i = 0; i < REAGENTS; i++) {
        if (reagent_need_counts[i] == 0)
            continue;
        name_pos = print_number_3_digits(reagent_need_counts[i], text_pos);
        text_colour = INK_TEXT;
        name_pos = draw_char(CHAR_X, name_pos);
        text_colour = INK_TITLE;
        print_word((uint8_t)(i + WORD_FIRST_REAGENT), 0, name_pos);
        text_pos += TEXT_ROW_BYTES;
    }
    wait_click_and_redraw_list();
}

static bool8 handle_spell_list_click(uint16_t action, uint8_t hovered_slot_rev)
{
    switch (spell_list_handlers[action]) {
    case H_SPELL_LIST_CLICK_SLOT:
        spell_list_click_slot(hovered_slot_rev, (uint16_t *)prepared_spells);
        break;
    case H_SPELL_LIST_SHOW_RECIPE:
        spell_list_show_recipe((uint16_t *)prepared_spells);
        break;
    case H_SPELL_LIST_MIX_ANOTHER:
        return mix_one_more_casting();
    case H_SPELL_LIST_DELETE_SPELL:
        spell_list_delete_spell();
        break;
    }
    return false;
}

/* 9390 Adds up the reagents of a spell in reagent_need_counts. Result: 15 - number of runes */
int16_t count_spell_reagents(Rune *runes)
{
    int16_t runes_left;
    uint8_t reagents;
    int16_t i;

    for (i = 0; i < REAGENTS; i++)
        reagent_need_counts[i] = 0;
    for (runes_left = SPELL_RUNES_LAST; runes_left >= 0; runes_left--, runes++) {
        if (*runes & SIGN_BIT)
            break;
        reagents = rune_reagent_masks[*runes];
        for (i = 0; i < REAGENTS; i++)
            if (reagents & bit_masks_byte[i])
                reagent_need_counts[i]++;
    }
    return runes_left;
}

/* 93c0 The window 'Spells In Use'. The random state is set for the carving, so the frame always looks the same */
void draw_spell_list_panel(void)
{
    uint8_t saved_state = rng_state;

    rng_state = RNG_ZERO_SUBSTITUTE;
    draw_ornate_window(SPELL_LIST_X, SPELL_LIST_Y, SPELL_LIST_WIDTH, SPELL_LIST_HEIGHT);
    rng_state = saved_state;
    print_control_string_set_ds(txt_spells_in_use, 0);
    draw_spell_slot_numbers_plain();
    redraw_spell_list_rows();
}

/* 93e8 The 10 rows: rune signs and number of castings; spells without castings and empty slots in black */
static void redraw_spell_list_rows(void)
{
    Offset row_pos = SPELL_LIST_TEXT;
    TextCursor cursor;
    uint8_t *runes;
    uint8_t charges;
    int16_t slot;

    text_background_colour = SPELL_LIST_COLOUR_PAPER;
    for (slot = 0; slot < SPELL_SLOTS; slot++) {
        charges = prepared_spell_charges[slot];
        text_colour = charges != 0 ? INK_TEXT : 0;
        runes = prepared_spells[slot];
        if (runes == NO_ADDRESS(Rune))
            runes = (uint8_t *)&prepared_spells[slot]; /* the two bytes ff of the pointer end the text */
        cursor = print_raw_n(SPELL_RUNES_LAST, runes, row_pos);
        pad_with_spaces(2, cursor.text_pos);
        if (charges != 0) {
            text_colour = INK_NUMBER;
            print_number_3_digits(charges, cursor.text_pos);
        }
        row_pos += TEXT_ROW_BYTES;
    }
}

/* 9454 The numbers 1-10 without marks */
void draw_spell_slot_numbers_plain(void)
{
    draw_spell_slot_numbers(SPELL_SLOT_NONE, SPELL_SLOT_NONE);
}

/* 9457 The numbers 1-10, the selected slot and the one under the pointer in other colours */
void draw_spell_slot_numbers(int8_t selected_slot_rev, int8_t hovered_slot_rev)
{
    draw_spell_slot_number_range(selected_slot_rev, hovered_slot_rev, SPELL_LIST_NUMBERS, -1);
}

/* 945d The numbers from 1 on, until the reversed slot last_slot_rev (not drawn), at any place */
void draw_spell_slot_number_range(int8_t selected_slot_rev, int8_t hovered_slot_rev, Offset text_position, int16_t last_slot_rev)
{
    int16_t slot_rev = SPELL_SLOT_LAST;
    uint8_t digit;
    Offset text_pos;

    do {
        digit = number_to_digits(SPELL_SLOTS - slot_rev).units;
        text_colour = INK_TITLE;
        if (slot_rev == selected_slot_rev)
            text_colour = INK_TEXT;
        if (slot_rev == hovered_slot_rev)
            text_colour = INK_HIGHLIGHT;
        text_pos = draw_char(digit, text_position);
        text_colour = INK_TITLE;
        draw_char(CHAR_PERIOD, text_pos);
        text_position += TEXT_ROW_BYTES;
    } while (--slot_rev != last_slot_rev);
}

/* 94a0 The three buttons, counted from the bottom (2, 1, 0); the one under the pointer gets an outline */
void draw_spell_list_buttons(int16_t hovered_button)
{
    IconButton *button = spell_list_button_icons;
    uint8_t y = SPELL_LIST_BUTTONS_Y;
    Offset image;
    int16_t i;

    for (i = SPELL_LIST_BUTTONS_LAST; i >= 0; i--, button++) {
        select_colour_map(button->colour_map);
        image = ITEM_ICON_SPRITES + button->icon * ITEM_ICON_SPRITE_BYTES;
        if (i == hovered_button)
            draw_icon_with_outline(image, SPELL_LIST_BUTTONS_X, y, INK_TEXT);
        else {
            fill_rect(SPELL_LIST_BUTTONS_X, (uint8_t)(y - 1), SPELL_LIST_BUTTON_BACK, SPELL_LIST_BUTTON_BACK, SPELL_LIST_COLOUR_PAPER);
            blit3(y, SPELL_LIST_BUTTONS_X, LOW(ITEM_ICON_SPRITE_DIMS), HIGH(ITEM_ICON_SPRITE_DIMS), FARPTR(uint8_t, SEG_TILES, image));
        }
        y += SPELL_LIST_BUTTONS_STEP;
    }
}
