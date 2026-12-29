/* Town screens: input loop, mouse areas, party gold, keyboard translation and the dispatcher of the 16 pages.
   The pages themselves are in townspec.c, townfolk.c and townshop.c. */
#include "leg.h"
#include "townint.h"

/* ---- helpers shared by the pages */

/* Commands of the six clickable text lines of the current page */
void set_menu_line_commands(TownCommand line0, TownCommand line1, TownCommand line2, TownCommand line3, TownCommand line4, TownCommand line5)
{
    menu_line_commands[0] = line0;
    menu_line_commands[1] = line1;
    menu_line_commands[2] = line2;
    menu_line_commands[3] = line3;
    menu_line_commands[4] = line4;
    menu_line_commands[5] = line5;
}

/* Pages that end with the two lines "No" and "Yes" */
void set_yes_no_commands(void)
{
    set_menu_line_commands(CMD_OTHER_KEY, CMD_OTHER_KEY, CMD_OTHER_KEY, CMD_OTHER_KEY, CMD_NO, CMD_YES);
}

/* b354, second entry of print_no_credit with a free row */
void print_no_credit_at_row(uint8_t row)
{
    print_centred_word(W_NO_CREDIT, row, MENU_WARNING_COLOUR);
}

/* Prints the number of the next line of a list; result: text position behind it */
Offset print_numbered_line(void)
{
    numbered_line_row++;
    numbered_line_digit++;
    return print_control_string(txt_numbered_line, 0);
}

/* Removes an item that is given away; it is no longer the selected one either */
void take_out_item(HeroRecord *hero, uint16_t slot)
{
    hero->inventory[slot] = 0;
    if (hero->held_index == (uint8_t)slot)
        hero->held_index = SLOT_NONE;
}

/* Takes the price from a hero; false and no change if he has not enough */
bool8 pay_gold(HeroRecord *hero, uint16_t price)
{
    if (GOLD(hero) < price)
        return false;
    GOLD(hero) -= price;
    return true;
}

/* ---- input loop */

/* 9511 Draws menu page 0 of the location and runs the town loop */
void run_town_screen(void)
{
    enter_scene_slot(0);
    present_full_screen();
    tick_countdown = 0;
    restart_at(AT_TOWN_INPUT);
}

static void run_town_click_handler(uint16_t routine)
{
    switch (routine) {
    case H_TOWN_SELECT_PORTRAIT_FIRST:  town_select_portrait_first(); break;
    case H_TOWN_SELECT_PORTRAIT_SECOND: town_select_portrait_second(); break;
    case H_TOWN_SELECT_PORTRAIT_THIRD:  town_select_portrait_third(); break;
    case H_TOWN_SPLIT_GOLD:             town_split_gold(); break;
    case H_TOWN_OPEN_INVENTORY:         town_open_inventory(); break;
    case H_TOWN_POOL_GOLD:              town_pool_gold(); break;
    case H_TOWN_CLICK_LEAVE:            town_click_leave(); break;
    case H_TOWN_CLICK_INVENTORY_SLOT:   town_click_inventory_slot(); break;
    case H_TOWN_CLICK_CANCEL:           town_click_cancel(); break;
    case H_TOWN_CLICK_PAGE_UP:          town_click_page_up(); break;
    case H_TOWN_CLICK_PAGE_DOWN:        town_click_page_down(); break;
    case H_TOWN_CLICK_MENU_LINE:        town_click_menu_line(); break;
    case H_TOWN_CLICK_MIX:              town_click_mix(); break;
    }
}

/* Waits for a key or click while the picture is animated every 8 ticks, then handles it */
static void wait_and_handle_input(void)
{
    ScanCode key;
    HotAreaHit region;

    for (;;) {
        tick_countdown = FRAME_TICKS_TOWN;
        tick_scene_animation();
        show_hovered_item_price();
        present_full_screen();
        do {
            selected_character_saved = selected_hero;
            while ((key = last_scancode) != KEY_NONE) {
                if (key == KEY_NUMLOCK) {
                    open_disk_menu_from_town();
                    return;
                }
                if (key != KEY_KP_MINUS) {              /* this key pauses: nothing happens until the next key */
                    town_handle_command(key);
                    return;
                }
            }
            if (pointer_button_state & POINTER_CLICK) {
                region = hit_test_rects(TOWN_REGION_LAST, town_regions);
                if (!region.none)
                    run_town_click_handler(town_click_handlers[region.index]);
                return;
            }
        } while (tick_countdown != 0);
    }
}

/* 951f Town screen: waits for the countdown, animates, then handles keys and clicks. Never returns */
void town_input_loop(void)
{
    for (;;) {
        while (tick_countdown != 0)
            ;
        pointer_button_state &= ~POINTER_CLICK;
        last_scancode = KEY_NONE;
        wait_and_handle_input();
    }
}

/* 9590 In the buy lists of Blacksmith and Artificer: price of the line under the pointer, or blanks */
void show_hovered_item_price(void)
{
    uint16_t line, column;

    if (current_scene != SCENE_BLACKSMITH && current_scene != SCENE_ARTIFICER)
        return;
    if (menu_state_high != MENU_BUY_LIST)
        return;
    column = pointer_x - SHOP_LIST_X;                   /* unsigned: left of the list is a large number */
    if (column < SHOP_LIST_WIDTH) {
        line = pointer_y - SHOP_LIST_Y;
        if (line < SHOP_LIST_HEIGHT) {
            line = (line >> 3) + menu_state_low * SHOP_LINES_PER_PAGE;
            if (draw_list_count >= line) {
                txt_item_price_value = calc_item_buy_price(HIGH(shop_stock[line]));
                print_control_string(txt_item_price, 0);
                return;
            }
        }
    }
    print_control_string(txt_item_price_blank, 0);
}

/* ---- mouse areas */

/* 95f9 Exit button: building -> town page; Enemy Banner -> battle; town or special location -> overland map */
void town_click_leave(void)
{
    if (current_scene == SCENE_ENEMY_BANNER)
        resolve_field_battle();
    else if (current_scene > SCENE_ENEMY_BANNER || current_scene < SCENE_GUILD)
        leave_town_to_overland();
    else
        enter_scene_slot(0);
}

/* 9611 Back to the overland map */
void leave_town_to_overland(void)
{
    restart_at(AT_OVERLAND);
}

/* Selects the n-th of the three heroes that are not active, if he is alive */
static void select_other_hero(uint8_t n)
{
    if (selected_hero >= n)
        n--;
    if (get_hero_by_index(n)->cell.y & NOT_THERE)            /* dead */
        return;
    selected_hero = n;
    if (current_scene == SCENE_GUILD && menu_state_high == GUILD_RECLOTHE_PAGE)
        reclothe_draw_hero();
    else
        draw_party_status_panel();
}

/* 9614 Portrait click: first non-active hero */
void town_select_portrait_first(void)
{
    select_other_hero(1);
}

/* 9618 Portrait click: second non-active hero */
void town_select_portrait_second(void)
{
    select_other_hero(2);
}

/* 961c Portrait click: third non-active hero */
void town_select_portrait_third(void)
{
    select_other_hero(3);
}

/* 964f Divides the gold evenly; the remainder goes to the selected hero and the first others */
void town_split_gold(void)
{
    PartyGold total = collect_party_gold();
    uint32_t gold = (uint32_t)total.gold_hi << WORD_BITS | total.gold_lo, share = gold >> 2;
    uint8_t remainder = LOW(total.gold_lo) & GOLD_REMAINDER_MASK;
    int8_t left = remainder - 1;                        /* one piece is for the selected hero */
    HeroRecord *hero = heroes;
    int16_t i;

    for (i = 0; i < HEROES; i++, hero++) {
        GOLD(hero) = share;
        if (hero != total.hero && --left >= 0)
            GOLD(hero)++;
    }
    if (remainder)
        GOLD(total.hero)++;
    draw_party_status_panel();
}

/* 9697 Gives all party gold to the selected hero */
void town_pool_gold(void)
{
    collect_party_gold();
    draw_party_status_panel();
}

/* 969d Sums and clears the gold of all heroes and gives the total to the selected one */
PartyGold collect_party_gold(void)
{
    PartyGold total;
    uint32_t gold = 0;
    HeroRecord *hero = heroes;
    int16_t i;

    total.hero = get_active_hero();
    for (i = 0; i < HEROES; i++, hero++) {
        gold += GOLD(hero);
        GOLD(hero) = 0;
    }
    GOLD(total.hero) = gold;
    total.gold_lo = (uint16_t)gold;
    total.gold_hi = (uint16_t)(gold >> WORD_BITS);
    return total;
}

/* 96c5 Character and inventory screen */
void town_open_inventory(void)
{
    run_inventory_screen();
}

/* 96c8 Spell mixing, for the Runemaster only; afterwards the page is loaded again */
void town_open_spell_mixing(void)
{
    if (selected_hero != HERO_RUNEMASTER)
        return;
    run_spell_mixing_screen();
    restart_at(AT_TOWN_REENTER);
}

/* 96d2 Draws the current scene again after another screen and restarts the town loop */
void town_reenter_after_modal(void)
{
    int16_t slot;

    pointer_button_state &= ~POINTER_CLICK;
    last_scancode = KEY_NONE;
    for (slot = SCENE_SLOTS_AFTER_SITE; slot > 0; slot--)
        if (loaded_town_pages[slot] == LOW(current_scene))
            break;                                      /* not found: slot 0, the site itself */
    enter_scene_slot(slot);
    restart_at(AT_TOWN_INPUT);
}

/* 96fc Selects or deselects the item under the pointer */
void town_click_inventory_slot(void)
{
    uint8_t slot = visible_inventory_slots[(uint16_t)(pointer_x - 8) >> 4];
    HeroRecord *hero = get_active_hero();

    if (hero->held_index == slot)
        slot = SLOT_NONE;
    hero->held_index = slot;
    draw_party_status_panel();
}

/* ---- commands */

/* 9720 Translates a key to a town command; other keys come back unchanged with the flag set */
TownKeyResult translate_town_key(ScanCode key)
{
    TownKeyResult result;
    int16_t i;

    result.command = key;
    result.unknown = true;
    for (i = SPELL_RUNES_LAST; i >= 0; i--)
        if (town_scancodes[i] == key) {
            result.command = town_key_commands[i];
            result.unknown = false;
            break;
        }
    return result;
}

/* 9732 Mixing button */
void town_click_mix(void)
{
    town_dispatch_command(CMD_MIX);
}

/* 9736 Click on the picture */
void town_click_cancel(void)
{
    town_dispatch_command(CMD_ESCAPE);
}

/* 973a Upper scroll arrow */
void town_click_page_up(void)
{
    town_dispatch_command(CMD_PAGE_UP);
}

/* 973e Lower scroll arrow */
void town_click_page_down(void)
{
    town_dispatch_command(CMD_PAGE_DOWN);
}

/* 9742 Click on one of the six text lines (text rows 7 to 12) */
void town_click_menu_line(void)
{
    town_dispatch_command(menu_line_commands[(pointer_y >> 3) - 7]);
}

/* 9754 Runs a command of the mouse; negative = none */
void town_dispatch_command(TownCommand command)
{
    town_run_command(command, (command & SIGN_BIT) != 0);
}

/* 9758 Runs the command of a key */
void town_handle_command(ScanCode key)
{
    TownKeyResult result = translate_town_key(key);

    town_run_command(result.command, result.unknown);
}

/* 975b Runs a town command on the page of the current scene */
void town_run_command(TownCommand command, bool8 no_command)
{
    if (no_command)
        return;
    if (command == CMD_MIX) {
        town_open_spell_mixing();
        return;
    }
    switch (town_menu_handlers[current_scene]) {
    case H_TOWN_PAGE_KING:         town_page_king(command); break;
    case H_TOWN_PAGE_ANCIENT:      town_page_ancient(command); break;
    case H_TOWN_PAGE_FAGRANC:      town_page_fagranc(command); break;
    case H_TOWN_PAGE_DARK_TOWER:   town_page_dark_tower(command); break;
    case H_TOWN_PAGE_MOONHENGE:    town_page_moonhenge(command); break;
    case H_TOWN_PAGE_UNSHRINE:     town_page_unshrine(command); break;
    case H_TOWN_PAGE_CASTLE:       town_page_castle(command); break;
    case H_TOWN_PAGE_CITY:         town_page_city(command); break;            /* towns and villages */
    case H_TOWN_PAGE_GUILD:        town_page_guild(command); break;
    case H_TOWN_PAGE_BLACKSMITH:   town_page_blacksmith(command); break;
    case H_TOWN_PAGE_APOTHECARY:   town_page_apothecary(command); break;
    case H_TOWN_PAGE_TEMPLE:       town_page_temple(command); break;
    case H_TOWN_PAGE_TAVERN:       town_page_tavern(command); break;
    case H_TOWN_PAGE_ARTIFICER:    town_page_artificer(command); break;
    case H_TOWN_PAGE_ENEMY_BANNER: town_page_enemy_banner(command); break;
    }
}
