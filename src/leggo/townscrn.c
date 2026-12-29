/* Town screen: panels with commands, items and portraits, the location menu with its texts,
   and the search for quest items in the party. */
#include "leg.h"

#define BAR_COLOUR         0xc
#define BAR_FRAME_COLOUR   4
#define MENU_PAPER         0xf
#define DEAD_HERO_COLOUR   0xc
#define SLOTS_PER_ROW      11
#define BUTTONS_PER_ROW    2
#define QUEST_FLAG_BITS_15 0x7fff           /* quest_stage without QUEST_FLAG_RUMOUR_HEARD */
#define MENU_PERMIT_SHOWN  0x100            /* menu_state: slot << 4 | hero in the low byte */
#define FAGRANC_GATE_ANIMATION 8
#define POSITION_IN_TEXT   0                /* the text starts with TXT_CURSOR */
#define NO_WIDTH_LIMIT     0                /* the width is only counted, not used */
#define TITLE_ROW          3
#define MENU_NO_CREDIT_ROW 0xc

/* ae40 Shows a loaded location or shop picture (slot 0-4 of loaded_town_pages) with its menu and the status panels */
void enter_scene_slot(uint16_t slot)
{
    clear_back_buffer();
    present_full_screen();
    set_game_palette();
    open_scene(loaded_town_pages[slot], slot * SCENE_SLOT_BYTES);
    draw_ornate_window(MENU_WINDOW_X, MENU_WINDOW_Y, MENU_WINDOW_WIDTH, MENU_WINDOW_HEIGHT);
    draw_location_menu();
    draw_location_bottom_panel();
}

/* Two rows of square slots, right to left, lower row first; the image is the upper left quarter of a slot */
static void draw_slot_rows(uint8_t *corner_image, int16_t columns, uint16_t x)
{
    int16_t slot, column;
    uint8_t y;

    for (slot = 2 * columns - 1; slot >= 0; slot--) {
        y = TOWN_SLOT_ROW2_Y;
        column = slot - columns;
        if (column < 0) {
            y = TOWN_SLOT_ROW2_Y - SLOT_SIZE;
            column = slot;
        }
        blit3_four_way_mirror(SLOT_MIRROR_X, y, SLOT_MIRROR_Y, column * SLOT_SIZE + x,
                              LOW(SLOT_CORNER_DIMS), HIGH(SLOT_CORNER_DIMS), corner_image);
    }
}

/* ae73 Item slots and the four command icons at the bottom of the town screen, then the status panel */
void draw_location_bottom_panel(void)
{
    int16_t icon;
    uint16_t x;
    uint8_t y;

    set_colour_map(&window_palette);
    draw_slot_rows(item_slot_corner, SLOTS_PER_ROW, 1);
    draw_slot_rows(button_slot_corner, BUTTONS_PER_ROW, TOWN_BUTTONS_X);
    select_colour_map(COMMAND_ICON_COLOURS);
    for (icon = 3; icon >= 0; icon--) {
        x = TOWN_COMMANDS_X;
        y = TOWN_COMMANDS_Y;
        if (icon & 2) y += TOWN_COMMAND_SPACING;
        if (icon & 1) x += TOWN_COMMAND_SPACING;
        blit3(y, x, 1, COMMAND_ICON_ROWS, (uint8_t far *)command_icon_ptrs[icon]);
    }
    draw_party_status_panel();
}

/* Icons of the carried items of the selected hero; fills visible_inventory_slots */
static void draw_carried_items(void)
{
    HeroRecord *hero;
    uint8_t *shown = visible_inventory_slots;
    uint16_t slot, x = 8;
    Item item;

    for (slot = 0; slot < INVENTORY_SLOTS; slot++)
        visible_inventory_slots[slot] = SLOT_NONE;
    hero = get_active_hero();
    for (slot = 0; slot < INVENTORY_SLOTS; slot++) {
        item = hero->inventory[slot];
        if (item == 0) continue;
        *shown++ = (uint8_t)slot;
        select_colour_map(item_types[item].colour_map);
        draw_icon_with_outline(ITEM_ICON_SPRITES + (item_types[item].icon & WITHOUT_SIGN_BIT) * ITEM_ICON_SPRITE_BYTES,
                               x, TOWN_ITEM_ICONS_Y, hero->held_index == (uint8_t)slot ? OUTLINE_HELD : 1);
        x += TOWN_ITEM_SPACING;
    }
}

/* af14 Name, gold, held item, carried items and portraits; the selected hero stands on the left */
void draw_party_status_panel(void)
{
    HeroRecord *hero;
    TextCursor cursor;
    Offset text_pos;
    uint16_t x;
    HeroIndex index;

    fill_rect(8, TOWN_ITEMS_Y, TOWN_ITEMS_WIDTH, TOWN_BAR_HEIGHT, BAR_COLOUR);
    draw_rect_outline(7, TOWN_ITEMS_FRAME_Y, TOWN_ITEMS_FRAME_WIDTH, TOWN_BAR_FRAME_HEIGHT, BAR_FRAME_COLOUR);
    fill_rect(TOWN_NAME_X, TOWN_NAME_Y, TOWN_NAME_WIDTH, TOWN_BAR_HEIGHT, BAR_COLOUR);
    draw_rect_outline(TOWN_NAME_FRAME_X, TOWN_NAME_FRAME_Y, TOWN_NAME_FRAME_WIDTH, TOWN_BAR_FRAME_HEIGHT, BAR_FRAME_COLOUR);

    hero_name_word1 = (uint8_t)(selected_hero * 2 + WORD_FIRST_HERO);
    hero_name_word2 = (uint8_t)(hero_name_word1 + 1);
    cursor = print_message(HERO_NAME_WIDTH_LAST, fmt_character_name, POSITION_IN_TEXT);
    text_pos = print_control_string(str_gold_label, cursor.text_pos);
    hero = get_active_hero();
    print_long_number(hero->gold_lo, hero->gold_hi, text_pos, NO_WIDTH_LIMIT);
    draw_equipped_item_name();
    draw_carried_items();

    draw_party_portrait(selected_hero, 8);
    x = TOWN_PORTRAITS_X;
    for (index = 0; index < 4; index++)
        if (index != selected_hero)
            x = draw_party_portrait(index, x);
}

/* b00d Portrait of a hero, an empty box if he is dead; returns the x of the next one */
uint16_t draw_party_portrait(uint8_t hero_index, uint16_t x)
{
    HeroRecord *hero = get_hero_by_index(hero_index);
    bool8 dead = (hero->cell.y & NOT_THERE) != 0;
    uint16_t image = hero_index;

    fill_rect(x, TOWN_PORTRAIT_Y, TOWN_BAR_HEIGHT, TOWN_BAR_HEIGHT, dead ? DEAD_HERO_COLOUR : 0);
    if (!dead) {
        if (hero->misc_flags & MISC_ALTERNATE_PICTURE) image += 4;
        blit4_masked(TOWN_PORTRAIT_Y, x, LOW(TOWN_PORTRAIT_DIMS), HIGH(TOWN_PORTRAIT_DIMS),
                     portrait_gfx + image * TOWN_PORTRAIT_BYTES);
    }
    return x + TOWN_PORTRAIT_SPACING;
}

/* b05b Name of the item the selected hero holds, or an empty line.
   Without an item the slot number ffh ends the text; the original still looks up the byte behind the record. */
void draw_equipped_item_name(void)
{
    HeroRecord *hero = get_active_hero();
    uint8_t slot = hero->held_index, second_word;
    Item item;

    equipped_item_text_code = slot & SIGN_BIT ? slot : TXT_ITEM_WORD;
    item = hero->inventory[slot];
    equipped_item_word1 = item_types[item].name_word1;
    equipped_item_word2_code = TXT_ITEM_WORD;
    second_word = item_types[item].name_word2;
    if (second_word == ITEM_WORD_NONE)
        equipped_item_word2_code = TXT_END;
    else
        equipped_item_word2 = second_word;
    print_message(EQUIPPED_NAME_WIDTH_LAST, fmt_equipped_item, EQUIPPED_NAME_TEXT);
}

/* b097 Clears the text panel and shows the first page of the scene again */
void redraw_location_menu(void)
{
    clear_menu_text_panel();
    draw_location_menu();
}

/* "n. " on the next line of a numbered list; returns the text position behind it */
static Offset print_next_number(void)
{
    numbered_line_row++;
    numbered_line_digit++;
    return print_control_string(txt_numbered_line, POSITION_IN_TEXT);
}

/* The King: depends on the quest and on the Permit */
static void show_king_text(void)
{
    uint8_t flags = LOW(quest_stage), stage = flags & QUEST_STAGE_MASK;
    PartyItemPlace permit;
    uint8_t *text = txt_king_unbidden;

    if (quest_stage == QUEST_START)
        text = txt_king_no_permit;
    else if (stage == QUEST_SEE_KING) {
        if (flags != QUEST_SEE_KING)
            text = txt_king_gives_key;
        else {
            permit = find_party_item(ITEM_PERMIT);
            text = txt_king_no_permit;
            if (!permit.missing) {                  /* remember where the Permit is */
                menu_state = MENU_PERMIT_SHOWN | permit.slot << 4 | permit.hero_index;
                text = txt_king_has_permit;
            }
        }
    }
    else if (stage == QUEST_KILL_KING) {
        *((uint8_t *)&menu_state + 1) = stage;
        text = flags & QUEST_FLAG_AUDIENCE ? txt_king_fool : txt_king_insane_visit;
    }
    print_control_string(text, POSITION_IN_TEXT);
}

/* The Ancient: takes his staff for 2000 gold, or asks for it */
static void show_ancient_text(void)
{
    PartyItemPlace staff = find_party_item(ITEM_ANCIENT_STAFF);
    HeroRecord *hero;
    uint8_t *text;

    if (!staff.missing) {
        staff.hero->inventory[staff.slot] = 0;
        if (staff.hero->held_index == (uint8_t)staff.slot) staff.hero->held_index = NOT_HELD;
        hero = get_active_hero();
        hero->gold_lo += ANCIENT_REWARD;
        if (hero->gold_lo < ANCIENT_REWARD) hero->gold_hi++;
        text = txt_ancient_thanks;
        menu_state = MENU_MESSAGE;
    }
    else if ((quest_stage & QUEST_FLAG_BITS_15) == QUEST_SEE_ANCIENT) {
        text = txt_ancient_wants_staff;
        quest_stage = QUEST_DARK_TOWER;
        menu_state = MENU_MESSAGE;
    }
    else
        text = txt_ancient_ask;
    print_control_string(text, POSITION_IN_TEXT);
}

/* Fagranc: the gate stands open once the Ornate Key was used */
static void show_fagranc_text(void)
{
    if ((quest_stage & QUEST_STAGE_MASK) >= QUEST_FAGRANC_LEVEL_2 && find_party_item(ITEM_ORNATE_KEY).missing)
        start_scene_anim(FAGRANC_GATE_ANIMATION);
    print_control_string(txt_fagranc_gate, POSITION_IN_TEXT);
}

/* Keep: number of men, and one more command if the party carries a power crystal */
static void show_keep_text(void)
{
    Offset text_pos;

    keep_menu_garrison = site_garrison[current_site];
    text_pos = print_control_string(txt_keep_menu, POSITION_IN_TEXT);
    if (!find_any_power_crystal().missing)
        print_control_string(txt_keep_give_crystal, text_pos);
}

/* Scenes 0-6 have their own first page */
static void show_scene_text(handler routine)
{
    switch (routine) {
    case H_SCENE_TEXT_KING:         show_king_text(); break;
    case H_SCENE_TEXT_ANCIENT:      show_ancient_text(); break;
    case H_SCENE_TEXT_FAGRANC_GATE: show_fagranc_text(); break;
    case H_SCENE_TEXT_DARK_TOWER:   print_control_string(txt_dark_tower_voice, POSITION_IN_TEXT); break;
    case H_SCENE_TEXT_MOONHENGE:    print_control_string(txt_moonhenge_stones, POSITION_IN_TEXT); break;
    case H_SCENE_TEXT_UNSHRINE:     print_control_string(txt_unshrine_riddles, POSITION_IN_TEXT); break;
    case H_SCENE_TEXT_KEEP:         show_keep_text(); break;
    }
}

/* Town or village: list of the shops; Balenhalm adds the sewer or shows the Ratmen first */
static void show_shop_list(void)
{
    SceneByte *shop = site_shops[current_site].shop;
    int16_t count;
    Offset text_pos;
    uint16_t stage;

    print_control_string(txt_you_may_visit, POSITION_IN_TEXT);
    for (count = SCENE_SLOTS_AFTER_SITE; count > 0; count--, shop++) {
        if (*shop & SIGN_BIT) return;
        text_pos = print_next_number();
        print_word((Word)(*shop + SHOP_NAME_WORD), NO_WIDTH_LIMIT, text_pos);
    }
    /* original: the sewer is only looked for if all four shops exist */
    if (site_type[current_site] != SITE_TYPE_BALENHALM) return;
    stage = quest_stage & QUEST_FLAG_BITS_15;
    if (stage == QUEST_SEWER) {
        quest_stage |= QUEST_FLAG_SEWER_OFFERED;
        menu_state = 0;
        clear_menu_text_panel();
        print_control_string(txt_ratmen_in_sewers, POSITION_IN_TEXT);
    }
    else if ((stage & QUEST_STAGE_MASK) >= QUEST_SEWER) {
        text_pos = print_next_number();
        print_control_string(txt_enter_sewer, text_pos);
    }
}

/* Shop: its text; the apothecary lists the reagents in stock */
static void show_shop_text(void)
{
    uint8_t stock;
    int16_t reagent;
    Offset text_pos;

    if (current_scene == SCENE_GUILD && quest_stage == QUEST_START)
        quest_stage = QUEST_SEE_KING;
    print_control_string(scene_menu_texts[current_scene - SCENE_GUILD], POSITION_IN_TEXT);
    if (current_scene != SCENE_APOTHECARY) return;
    stock = site_reagent_stock[current_site];
    for (reagent = 0; reagent < 8; reagent++, stock >>= 1)
        if (stock & 1) {
            text_pos = print_next_number();
            print_word((Word)(W_WING_OF_BAT + reagent), NO_WIDTH_LIMIT, text_pos);
        }
}

/* b09a First page of the current scene: commands of the text lines, title, text and lists */
void draw_location_menu(void)
{
    int16_t line;
    uint16_t name;

    menu_state = MENU_TOP;
    for (line = 0; line < 6; line++)
        menu_line_commands[line] = menu_line_command_sets[current_scene * 6 + line];
    numbered_line_row = MENU_FIRST_ROW;
    numbered_line_digit = ASCII_ZERO;
    name = current_scene + SHOP_NAME_SCENE_OFFSET;      /* shops have their own names behind the sites */
    if (name < SITES_TOTAL) name = current_site;
    print_centred_word((Word)(name + SITE_NAME_WORD), TITLE_ROW, MENU_TITLE_COLOUR);
    text_colour = MENU_TEXT_COLOUR;
    if (current_scene < SCENE_TOWN)
        show_scene_text(town_intro_handlers[current_scene]);
    else if (current_scene < SCENE_GUILD)
        show_shop_list();
    else
        show_shop_text();
}

/* b2c5 Looks for the Serpent, Moon, Dragon and Chaos Crystal, in this order */
PowerCrystalPlace find_any_power_crystal(void)
{
    PowerCrystalPlace crystal;
    PartyItemPlace place;
    int16_t number;

    for (number = 0; number < 4; number++) {
        crystal.item = ITEM_SERPENT_CRYSTAL + number;
        place = find_party_item((Item)crystal.item);
        if (!place.missing) break;
    }
    crystal.slot = place.slot;
    crystal.hero = place.hero;
    crystal.missing = place.missing;
    return crystal;
}

/* b2da Searches the inventories of all heroes, the last slot first */
PartyItemPlace find_party_item(Item item)
{
    PartyItemPlace place;
    int16_t hero, slot;

    place.hero = heroes;
    for (hero = 0; hero < 4; hero++, place.hero++)
        for (slot = INVENTORY_LAST; slot >= 0; slot--)
            if (place.hero->inventory[slot] == item) {
                place.hero_index = hero;
                place.slot = slot;
                place.missing = false;
                return place;
            }
    place.hero_index = NO_CHOICE ^ HERO_INDEX_LAST;                      /* a negative number */
    place.slot = NO_CHOICE;
    place.missing = true;
    return place;
}

/* b2fa Makes a copy of the 6 colours the current colour map */
void set_panel_palette(uint8_t far *colours)
{
    int16_t i;

    for (i = 5; i >= 0; i--)
        scene_colour_map[i] = colours[i];
    set_colour_map((ColourMap *)scene_colour_map);
}

/* b312 Clears the text area of the menu panel */
void clear_menu_text_panel(void)
{
    fill_rect(MENU_TEXT_X, MENU_TEXT_Y, MENU_TEXT_WIDTH, MENU_TEXT_HEIGHT, MENU_PAPER);
}

/* b329 Starts the repeatable random numbers for stock and prices of this shop on this day; returns the last one.
   The day is added to the low byte only. */
uint16_t seed_rng_by_place_day(void)
{
    uint16_t steps = site_type[current_site] + current_scene << 1;
    uint16_t number;

    steps = WORD(HIGH(steps), steps + day_of_month) >> 1;
    room_rng_state = LOW(steps);
    do number = seeded_random_byte(); while (steps-- != 0);
    return number;
}

/* b352 "No Credit!" in the menu panel */
void print_no_credit(void)
{
    print_centred_word(W_NO_CREDIT, MENU_NO_CREDIT_ROW, MENU_WARNING_COLOUR);
}

/* First column of a word of this length in the middle of the menu panel */
static uint8_t centred_column(uint16_t length)
{
    return (uint8_t)((uint8_t)(MENU_PANEL_COLUMNS - length) >> 1) + MENU_PANEL_COLUMN;
}

/* b358 Word of the main list in the middle of the menu panel */
void print_centred_word(Word word_index, uint8_t row, uint8_t colour)
{
    centred_word_row = row;
    centred_word_colour = colour;
    centred_word_index = word_index;
    centred_word_column = centred_column(find_word(word_index).length);
    print_message(0, txt_centered_word_a, POSITION_IN_TEXT);
}

/* b37e Word of the item names in the middle of the menu panel */
void print_centred_item_word(uint8_t word_index, uint8_t row, uint8_t colour)
{
    centred_item_word_row = row;
    centred_item_word_colour = colour;
    centred_item_word_index = word_index;
    centred_item_word_column = centred_column(find_counted_string(word_index, item_word_list).length);
    print_message(0, fmt_centred_item_word, POSITION_IN_TEXT);
}
