/* Town pages of the special places: The King, the Ancient with his rune shop, Fagranc, Dark Tower, MoonHenge and
   UnShrine with their riddles, keeps, towns and villages, and the Enemy Banner before a field battle. */
#include "leg.h"
#include "townint.h"

/* ---- The King */

/* 9b04 The King takes the permit and hands over the Ornate Key. menu_state = 100h + slot * 16 + hero of the permit */
static void king_give_key(void)
{
    uint16_t slot = menu_state >> 4 & INVENTORY_LAST;
    HeroRecord *hero = &heroes[menu_state & 3];

    hero->inventory[slot] = ITEM_ORNATE_KEY;
    hero->held_index = slot;
    quest_stage = QUEST_FLAG_AUDIENCE | QUEST_SEE_KING;     /* draws the text of the audience */
    GOLD(get_active_hero()) += KING_REWARD;
    enter_scene_slot(1);
    quest_stage = QUEST_FAGRANC_LEVEL_2;
    menu_state = MENU_TOP;
}

/* 9b71 The guards come, then the fight in the castle */
static void king_call_guards(void)
{
    SceneHeader far *scene;

    clear_menu_text_panel();
    print_text(txt_king_guards);
    scene = FARPTR(SceneHeader, work_buffer_segment, 0);
    blit4_opaque(LOW(SCENE_PICTURE_DIMS), HIGH(SCENE_PICTURE_DIMS),
                 FARPTR(uint8_t, work_buffer_segment, SWAP(scene->pictures) + KING_GUARDS_FRAME), SCENE_PICTURE_OFFSET);
    present_full_screen();
    wait_key_or_click();
    start_dungeon(2, 9, DUNGEON_KINGS_CASTLE, tilesets_king);
}

/* 9af2 Only line 1 does something: permit -> key; last stage -> audience, then guards */
void town_page_king(TownCommand command)
{
    if (!MENU_IS_OPEN(menu_state) || command != CMD_1)
        return;
    if (menu_state_high == 1)
        king_give_key();
    else if (menu_state == 2)
        king_call_guards();
    else {
        quest_stage = QUEST_FLAG_AUDIENCE | QUEST_KILL_KING;
        enter_scene_slot(1);
        quest_stage = QUEST_KILL_KING;
        menu_state = 2;
    }
}

/* ---- The Ancient */

/* 9f2d Reads the rune sign on the selected item */
static void ancient_examine_item(void)
{
    HeroRecord *hero = get_active_hero();
    ItemType *type;

    if (hero->held_index & SIGN_BIT) {
        print_text(txt_present_item);
        return;
    }
    clear_menu_text_panel();
    menu_state = MENU_MESSAGE;
    type = &item_types[hero->inventory[hero->held_index]];
    if ((type->flags & ITEM_TYPE_MASK) != ITEM_TYPE_SPELL) {
        print_text(txt_no_runes_on_item);
        return;
    }
    print_text(txt_runes_on_item);
    print_centred_item_word((type->param & ITEM_PARAM_NUMBER) + RUNE_ITEM_WORD, 7, INK_TEXT);
}

/* 9f1b 1 examines an item, 2 opens the rune shop */
void town_page_ancient(TownCommand command)
{
    if (MENU_IS_OPEN(menu_state))
        handle_rune_purchase(command, menu_state);
    else if (command == CMD_1)
        ancient_examine_item();
    else if (command == CMD_2) {
        if (runes_known == ALL_KNOWN)
            print_text(txt_all_runes_known);
        else
            show_rune_purchase_page(1);
    }
}

/* 9f8a Lists up to 5 unknown runes. Pages count from 1. menu_state: high byte page, low byte first rune, bit 7 = last page */
void show_rune_purchase_page(uint16_t page)
{
    RunePageStart start;
    Offset text_pos;
    uint16_t rune, lines_left;

    menu_state_high = LOW(page);
    set_menu_line_commands(CMD_1, CMD_2, CMD_3, CMD_4, CMD_5, CMD_ESCAPE);
    start = find_rune_purchase_page(page);
    menu_state_low = start.more_pages ? start.first_rune : start.first_rune | MENU_PAGE_HAS_NO_NEXT;
    clear_menu_text_panel();
    print_text(txt_choose_rune);
    numbered_line_row = MENU_FIRST_ROW;
    numbered_line_digit = ASCII_ZERO;
    lines_left = MENU_LINES;
    for (rune = start.first_rune & RUNE_LAST; rune <= RUNE_LAST; rune++)
        if (!(runes_known & bit_masks_word[rune])) {
            text_pos = print_numbered_line();
            print_word(rune, 0, text_pos);
            if (--lines_left == 0)
                break;
        }
}

/* 9ff9 First unknown rune of a page (5 per page), and whether more unknown runes follow behind the page */
RunePageStart find_rune_purchase_page(uint16_t page)
{
    RunePageStart start;
    uint16_t rune = 0, lines_left;

    start.more_pages = false;
    for (;;) {
        start.first_rune = rune;
        if (--page == 0)
            break;
        for (lines_left = MENU_LINES; lines_left; ) {   /* skips one page */
            if (!(runes_known & bit_masks_word[rune]))
                lines_left--;
            if (++rune > RUNE_LAST)
                return start;
        }
    }
    lines_left = MENU_LINES;
    for (; rune <= RUNE_LAST; rune++)
        if (!(runes_known & bit_masks_word[rune]) && lines_left-- == 0) {
            start.more_pages = true;
            break;
        }
    return start;
}

/* a080 Description and price of a rune; menu_state = rune */
static void show_rune_offer(uint16_t rune)
{
    menu_state = rune;
    set_yes_no_commands();
    clear_menu_text_panel();
    rune_offer_glyph = LOW(rune);
    print_text(txt_rune_offer);
    print_centred_word(LOW(rune), 5, MENU_TEXT_COLOUR);
    print_control_string(rune_description_texts[rune], 0);
    rune_offer_price = rune_prices[rune];
    print_text(txt_rune_price);
}

/* a0d2 Yes or No to the offer of rune menu_state; after a message every command goes back */
static void confirm_rune_purchase(uint16_t command)
{
    if (menu_state < MENU_MESSAGE && command != CMD_NO) {
        if (command != CMD_YES)
            return;
        if (!pay_gold(get_active_hero(), rune_prices[menu_state])) {
            print_no_credit_at_row(4);
            return;
        }
        runes_known |= bit_masks_word[menu_state];
        draw_party_status_panel();
    }
    redraw_location_menu();
}

/* a033 Rune shop: page up and down, 1-5 offers a rune, then Yes or No */
void handle_rune_purchase(uint16_t command, uint16_t state)
{
    uint16_t page = HIGH(state), rune;

    if (command == CMD_ESCAPE) {
        redraw_location_menu();
        return;
    }
    if (page == 0) {
        confirm_rune_purchase(command);
        return;
    }
    if (page > 1 && command == CMD_PAGE_UP) {
        show_rune_purchase_page(page - 1);
        return;
    }
    if (!(state & MENU_PAGE_HAS_NO_NEXT) && command == CMD_PAGE_DOWN) {
        show_rune_purchase_page(page + 1);
        return;
    }
    if (command >= CMD_6)
        return;
    for (rune = state & RUNE_LAST; rune <= RUNE_LAST; rune++)
        if (!(runes_known & bit_masks_word[rune]) && --command == 0) {
            show_rune_offer(rune);
            return;
        }
}

/* ---- Riddles */

/* 9bf3 Prints a question, reads up to 14 characters and checks them. An answer that starts with ffh is not checked here */
RiddleResult ask_riddle(char *question, char *answer)
{
    RiddleResult result;
    int16_t i;

    result.typed = text_input_buffer;
    result.cancelled = false;
    result.correct = false;
    clear_menu_text_panel();
    print_text(txt_escape_to_quit);
    print_control_string((uint8_t *)question, 0);
    for (i = ANSWER_LAST; i >= 0; i--)
        text_input_buffer[i] = BLANK;
    print_text(txt_answer_field);
    if (input_text_field(ANSWER_MAX, &field_answer).cancelled)
        result.cancelled = true;
    else if (*answer & SIGN_BIT || match_answer_word(text_input_buffer, answer))
        result.correct = true;
    else {
        menu_state = 0;
        print_text(txt_incorrect);
    }
    return result;
}

/* 9c41 Is the lower case word at the first place in the typed text where its first letter occurs? */
bool8 match_answer_word(char *typed, char *word_text)
{
    uint16_t i = 0;

    while ((typed[i] | ASCII_LOWER_CASE) != *word_text && ++i < ANSWER_LAST)
        ;
    while (*word_text)
        if ((typed[i++] | ASCII_LOWER_CASE) != *word_text++)
            return false;
    return true;
}

/* 9ba8 UnShrine: three riddles open the dungeon */
void town_page_unshrine(TownCommand command)
{
    if (MENU_IS_OPEN(menu_state)) {
        redraw_location_menu();
        return;
    }
    if (command != CMD_1)
        return;
    if (ask_riddle(&txt_riddle_1, (char *)answer_unshrine_first).correct
     && ask_riddle(&txt_riddle_2, (char *)answer_unshrine_second).correct
     && ask_riddle(&txt_riddle_3, (char *)answer_unshrine_third).correct)
        start_dungeon(1, 8, DUNGEON_UNSHRINE, tilesets_unshrine);
}

/* 9c9b The druid's portent: where the UnShrine will appear next */
static void tell_unshrine_portents(void)
{
    uint8_t days, day;
    uint8_t *text;
    Offset text_pos;

    menu_state = 0;
    clear_menu_text_panel();
    text_pos = print_text(txt_unshrine_portents);
    days = 6 - weekday;                                 /* until the next Shaeday; a whole week on that day */
    if (days == 0)
        days = 7;
    day = day_of_month + days;
    if (day >= days_in_month[game_month])
        day -= days_in_month[game_month];
    text = unshrine_direction_texts + unshrine_direction_texts[roll_unshrine_for_day(day)];
    print_control_string(text, text_pos);
}

/* 9c64 MoonHenge: "zendites" opens the dungeon, "druid" gets the portent */
void town_page_moonhenge(TownCommand command)
{
    RiddleResult riddle;

    if (MENU_IS_OPEN(menu_state)) {
        redraw_location_menu();
        return;
    }
    if (command != CMD_1)
        return;
    riddle = ask_riddle(&txt_moonhenge_question, (char *)answer_moonhenge);
    if (riddle.cancelled)
        return;
    if (match_answer_word(riddle.typed, (char *)answer_moonhenge + 1))
        start_dungeon(1, 5, DUNGEON_MOONHENGE, tilesets_moonhenge);
    else if (match_answer_word(riddle.typed, (char *)answer_moonhenge + ANSWER_MOONHENGE_2))
        tell_unshrine_portents();
    else
        redraw_location_menu();
}

/* 9ce7 Dark Tower: one riddle opens the dungeon */
void town_page_dark_tower(TownCommand command)
{
    if (MENU_IS_OPEN(menu_state)) {
        redraw_location_menu();
        return;
    }
    if (command == CMD_1 && ask_riddle(&txt_dark_tower_question, (char *)answer_dark_tower).correct)
        start_dungeon(4, 2, DUNGEON_DARK_TOWER, tilesets_dark_tower);
}

/* 9d16 Gate of Fagranc: locked before stage 2; the Ornate Key opens it and is used up */
void town_page_fagranc(TownCommand command)
{
    PartyItemPlace key;

    if (MENU_IS_OPEN(menu_state)) {
        redraw_location_menu();
        return;
    }
    if (command != CMD_1)
        return;
    if ((quest_stage & QUEST_STAGE_MASK) < QUEST_FAGRANC_LEVEL_2) {
        print_text(txt_gates_locked);
        return;
    }
    key = find_party_item(ITEM_ORNATE_KEY);
    if (key.missing) {                                  /* already open */
        start_dungeon(7, 1, DUNGEON_FAGRANC, tilesets_fagranc);
        return;
    }
    take_out_item(key.hero, key.slot);
    menu_state = 0;
    draw_party_status_panel();
    start_scene_anim(8);
    print_text(txt_gate_opened);
}

/* ---- Keeps */

/* 9d9a A power crystal destroys all armies and frees the occupied sites. The Chaos Crystal ends any quest stage */
static void castle_give_crystal(void)
{
    PowerCrystalPlace crystal = find_any_power_crystal();
    char *text;
    uint8_t type;
    int16_t i;

    if (crystal.missing)
        return;
    take_out_item(crystal.hero, crystal.slot);
    text = crystal.item == ITEM_CHAOS_CRYSTAL ? &txt_last_crystal : &txt_crystal_given;
    if (crystal.item == ITEM_CHAOS_CRYSTAL || LOW(quest_stage) == QUEST_DELIVER_CRYSTAL)
        quest_stage = (quest_stage & QUEST_STAGE_MASK) + 1;
    for (i = 0; i < ARMY_COUNT; i++)
        if (army_mobs[i].strength >= 0)
            army_mobs[i].strength = -1;
    for (i = 0; i < SITES_WITH_GARRISON; i++)
        if (site_garrison[i] < 0) {
            type = site_type[i] & SITE_TYPE_MASK;
            site_garrison[i] = type == SITE_TYPE_KEEP ? KEEP_GARRISON_RECLAIMED : garrison_cap[type];
        }
    show_castle_page(MENU_MESSAGE, text);
    draw_party_status_panel();
}

/* 9d72 Keep: 1 donate gold for men, 2 buy horses, 3 give a power crystal */
void town_page_castle(TownCommand command)
{
    if (menu_state == MENU_MESSAGE) {
        redraw_location_menu();
        return;
    }
    if (MENU_IS_OPEN(menu_state)) {
        handle_castle_subpage(command, menu_state);
        return;
    }
    switch (command) {
    case CMD_1:
        set_menu_line_commands(CMD_ESCAPE, CMD_1, CMD_2, CMD_3, CMD_4, CMD_ESCAPE);
        show_castle_page(0, &txt_donate_menu);
        break;
    case CMD_2:
        set_menu_line_commands(CMD_ESCAPE, CMD_1, CMD_2, CMD_3, CMD_4, CMD_ESCAPE);
        show_castle_page(1, &txt_horse_menu);
        break;
    case CMD_3:
        castle_give_crystal();
        break;
    }
}

/* 9e32 Sets the page state and prints its text on the cleared panel */
void show_castle_page(uint16_t state, char *text)
{
    menu_state = state;
    clear_menu_text_panel();
    print_control_string((uint8_t *)text, 0);
}

/* 9ecd Lines 2-4: 100, 1000 or 10000 gold for 5, 50 or 500 men */
static void donate_for_garrison(TownCommand command)
{
    uint16_t choice, men;
    HeroRecord *hero;

    if (command < CMD_2) {
        redraw_location_menu();
        return;
    }
    if (command > CMD_4)
        return;
    choice = command - CMD_2;
    hero = get_active_hero();
    if (GOLD(hero) < donation_costs[choice]) {
        print_no_credit();
        return;
    }
    men = site_garrison[current_site] + donation_men[choice];
    if (men < GARRISON_LIMIT) {
        site_garrison[current_site] = men;
        GOLD(hero) -= donation_costs[choice];
        draw_party_status_panel();
    }
    redraw_location_menu();
}

/* 9e58 Lines 2-4: Nags, Chargers, Destriers; asks for a confirmation. menu_state high byte = steed */
static void offer_horses(TownCommand command)
{
    SteedType steed;

    if (command < CMD_2) {
        redraw_location_menu();
        return;
    }
    if (command > CMD_4)
        return;
    steed = command - 1;
    menu_state_high = steed;
    set_yes_no_commands();
    horse_offer_price = horse_prices[steed];
    clear_menu_text_panel();
    print_centred_word(steed + OFFERED_HORSE_WORD, 4, MENU_TEXT_COLOUR);
    print_text(txt_horse_offer);
}

/* 9e94 Yes or No to the horses */
static void confirm_horses(TownCommand command)
{
    SteedType steed = menu_state_high;

    if (command != CMD_NO) {
        if (command != CMD_YES)
            return;
        if (!pay_gold(get_active_hero(), horse_prices[steed])) {
            print_no_credit_at_row(NO_CREDIT_ROW);
            return;
        }
        steed_type = steed;
        draw_party_status_panel();
    }
    redraw_location_menu();
}

/* 9e3b Sub pages of a keep: state 0 donation, 1 horses, high byte 1-3 confirmation of a steed */
void handle_castle_subpage(TownCommand command, uint16_t state)
{
    if (command == CMD_ESCAPE)
        redraw_location_menu();
    else if (state == 0)
        donate_for_garrison(command);
    else if (menu_state_high == 0)
        offer_horses(command);
    else
        confirm_horses(command);
}

/* ---- Towns and villages, Enemy Banner */

/* 979b Lines 1-4 enter a shop, 5 the sewer from stage 6 or 7 on.
   Original bug: key 5 is not limited to Balenhalm, it opens the sewer in every town and village */
void town_page_city(TownCommand command)
{
    uint8_t stage;

    if (MENU_IS_OPEN(menu_state)) {
        redraw_location_menu();
        return;
    }
    if (command < CMD_5) {
        if (!(site_shops[current_site].shop[command - 1] & SIGN_BIT))
            enter_scene_slot(command);
        return;
    }
    if (command > CMD_5)
        return;
    stage = quest_stage & QUEST_STAGE_MASK;
    if ((quest_stage & ~QUEST_FLAG_RUMOUR_HEARD) == (QUEST_FLAG_SEWER_OFFERED | QUEST_SEWER) || stage >= QUEST_DELIVER_CRYSTAL)
        start_dungeon(0, 4, DUNGEON_SEWER, tilesets_sewer);
}

/* 9a03 Enemy Banner: 1 hide (4 of 6 succeed), 2 fight */
void town_page_enemy_banner(TownCommand command)
{
    char *text;

    if (command == CMD_1) {
        text = &txt_hide_failed;
        if (random_below_six() >= 2) {
            text = &txt_hide_success;
            monster_reserve |= RESERVE_ARMY_AVOIDED;
        }
        clear_menu_text_panel();
        print_control_string((uint8_t *)text, 0);
        wait_key_with_town_animation();
        resolve_field_battle();
    } else if (command == CMD_2)
        resolve_field_battle();
}
