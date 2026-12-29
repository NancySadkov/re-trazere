/* Town pages of the shops: Blacksmith and Artificer (stock, prices, buying, selling) and Apothecary. */
#include "leg.h"
#include "townint.h"

/* ---- Blacksmith and Artificer */

/* a5e5 Offer for the item in menu_state (low nibble slot; the high nibble becomes the hero) */
static void show_sell_offer(void)
{
    menu_state_low |= selected_hero << 4;
    menu_state_high = 1;
    set_menu_line_commands(CMD_OTHER_KEY, CMD_OTHER_KEY, CMD_OTHER_KEY, CMD_NO, CMD_YES, CMD_ESCAPE);
    sell_offer_price = calc_item_sell_price().price;
    clear_menu_text_panel();
    print_text(txt_sell_offer);
}

/* Is the item arms or armour without magic, the trade of the Blacksmith? The Artificer has the rest */
static bool8 is_plain_equipment(Item item)
{
    ItemCategory category = get_item_category(item);

    return category < CATEGORY_USABLE && category != CATEGORY_AMULET
        && (item_types[item].flags & ITEM_TYPE_MASK) < ITEM_TYPE_SPELL;
}

/* Selling the selected item; the item must be one of the shop's trade */
static void show_sell_page(bool8 plain_equipment)
{
    HeroRecord *hero = get_active_hero();
    uint8_t slot = hero->held_index;
    Item item;

    if (slot & SIGN_BIT) {
        print_text(txt_what_selling);
        return;
    }
    menu_state_low = slot;
    item = hero->inventory[slot];
    if (item_prices[item] & SIGN_BIT_WORD || is_plain_equipment(item) != plain_equipment)
        print_text(txt_no_trade);
    else
        show_sell_offer();
}

/* a524 Blacksmith: 1 buy, 2 sell */
void town_page_blacksmith(TownCommand command)
{
    build_blacksmith_stock();
    if (MENU_IS_OPEN(menu_state))
        handle_item_shop_subpage(command, menu_state);
    else if (command == CMD_1)
        show_item_buy_list();
    else if (command == CMD_2)
        show_sell_page(true);
}

/* a58d Artificer: 1 buy, 2 sell */
void town_page_artificer(TownCommand command)
{
    build_artificer_stock();
    if (MENU_IS_OPEN(menu_state))
        handle_item_shop_subpage(command, menu_state);
    else if (command == CMD_1)
        show_item_buy_list();
    else if (command == CMD_2)
        show_sell_page(false);
}

/* a61a What the shop pays for the item in menu_state (hero * 16 + slot): 1/2 to 7/8 of the base price by day and item,
   half as much again if the shop does not have it */
SellOffer calc_item_sell_price(void)
{
    SellOffer offer;
    Item item;
    uint16_t base;
    int16_t i;

    offer.slot = menu_state & INVENTORY_LAST;
    offer.hero = get_hero_by_index(menu_state_low >> 4);
    item = offer.hero->inventory[offer.slot];
    base = item_prices[item];
    offer.price = (uint16_t)(((uint16_t)((seed_rng_by_place_day() + day_of_month + item & 3) * base) >> 2) + base + 1) >> 1;
    for (i = draw_list_count; i >= 0; i--)
        if (HIGH(shop_stock[i]) == item)
            return offer;
    offer.price += offer.price >> 1;
    return offer;
}

/* a669 Shop price of an item: 36/32 down to 29/32 of the base price by day and item */
uint16_t calc_item_buy_price(uint16_t item)
{
    uint8_t discount = seed_rng_by_place_day() + day_of_month + item & 7;
    uint16_t base = item_prices[item];
    uint32_t eighth = (uint32_t)base << WORD_BITS - 3;             /* with 16 fraction bits */

    return base + (uint16_t)(eighth - discount * (eighth >> 2) >> WORD_BITS);
}

/* a78a One page of the buy list: 5 item names cut to 13 characters. State = MENU_SHOP_LIST + page */
static void show_item_list_page(uint16_t state)
{
    ItemType *type;
    CountedString name;
    TextCursor cursor;
    uint16_t index;
    int16_t line;
    uint8_t item;

    menu_state = state;
    clear_menu_text_panel();
    if (current_scene == SCENE_KEEP)                    /* original bug: never true, so the Blacksmith shows "Buy Items" too */
        print_text(txt_buy_arms);
    else
        print_text(txt_buy_items);
    numbered_line_row = MENU_FIRST_ROW;
    numbered_line_digit = ASCII_ZERO;
    index = menu_state_low * MENU_LINES;
    for (line = 0; line < MENU_LINES; line++, index++) {
        item = HIGH(shop_stock[index]);
        if (item == ITEM_NO_ITEM)
            return;
        type = &item_types[item];
        cursor.text_pos = print_numbered_line();
        cursor.width_left = ITEM_WORDS_WIDTH;
        name = find_counted_string(type->name_word1, item_word_list);
        if (LOW(name.length) < ITEM_WORDS_FIT) {
            cursor = print_chars_counted(name.text, name.length, cursor.width_left, cursor.text_pos);
            if (cursor.width_left) {
                cursor.text_pos = draw_char(BLANK, cursor.text_pos);
                cursor.width_left--;
            }
            if (cursor.width_left == 0 || type->name_word2 & SIGN_BIT)
                continue;
            name = find_counted_string(type->name_word2, item_word_list);
            if (LOW(cursor.width_left) >= LOW(name.length)) {
                cursor = print_chars_counted(name.text, name.length, cursor.width_left, cursor.text_pos);
                if ((int16_t)--cursor.width_left >= 0)
                    pad_with_spaces(cursor.width_left, cursor.text_pos);
                continue;
            }
        }
        cursor.width_left -= 2;                         /* does not fit: cut off with a period */
        if ((int16_t)cursor.width_left >= 0)
            cursor = print_raw_n(cursor.width_left, name.text, cursor.text_pos);
        draw_char(CHAR_PERIOD, cursor.text_pos);
    }
}

/* a775 First page of the buy list */
void show_item_buy_list(void)
{
    set_menu_line_commands(CMD_1, CMD_2, CMD_3, CMD_4, CMD_5, CMD_ESCAPE);
    show_item_list_page(MENU_SHOP_LIST);
}

/* a6e3 Buys item number index of the stock for the active hero, who needs the gold and a free place */
static void buy_stock_item(uint16_t index)
{
    HeroRecord *hero;
    Item item;
    uint16_t price;
    int16_t slot;

    if (draw_list_count < index)
        return;
    item = HIGH(shop_stock[index]);
    hero = get_active_hero();
    price = calc_item_buy_price(item);
    if (GOLD(hero) < price)
        return;
    for (slot = INVENTORY_LAST; slot >= 0; slot--)
        if (hero->inventory[slot] == 0) {
            GOLD(hero) -= price;
            hero->inventory[slot] = item;
            hero->held_index = slot;
            draw_party_status_panel();
            return;
        }
}

/* a73b Yes to the offer: the item is sold and leaves its equipment slot */
static void sell_item(void)
{
    SellOffer offer = calc_item_sell_price();
    HeroRecord *hero = offer.hero;
    int16_t i;

    GOLD(hero) += offer.price;
    hero->inventory[offer.slot] = 0;
    hero->held_index = SLOT_NONE;
    for (i = EQUIP_SLOT_LAST; i >= 0; i--)
        if (hero->equipment[i] == LOW(offer.slot)) {
            hero->equipment[i] = SLOT_NONE;
            if (hero->selected_slot == i)
                hero->selected_slot = SLOT_NONE;
            break;
        }
    redraw_location_menu();
    draw_party_status_panel();
}

/* a6aa Sub pages of Blacksmith and Artificer: high byte 1 offer for an item, 2 buy list with the page in the low byte */
void handle_item_shop_subpage(TownCommand command, uint16_t state)
{
    uint8_t page = LOW(state);

    if (command == CMD_ESCAPE) {
        redraw_location_menu();
        return;
    }
    if (HIGH(state) == 1) {
        if (command == CMD_NO)
            redraw_location_menu();
        else if (command == CMD_YES)
            sell_item();
        return;
    }
    if (page != 0 && page <= SIGN_BIT && command == CMD_PAGE_UP)
        show_item_list_page(state - 1);
    else if (draw_list_count >= (uint8_t)(page + 1) * SHOP_LINES_PER_PAGE && command == CMD_PAGE_DOWN)
        show_item_list_page(state + 1);
    else if (command < CMD_6)
        buy_stock_item(page * SHOP_LINES_PER_PAGE + (uint8_t)(command - 1));
}

/* Seed of the stock: changes every fourth day */
static void seed_shop_stock(void)
{
    uint8_t quarter = day_of_month >> 2;
    uint8_t seed = seed_rng_by_place_day() + game_month + quarter;

    if (seed == 0)
        seed -= quarter;
    room_rng_state = seed;
}

/* Is the item in the stock already? */
static bool8 is_in_stock(Item item)
{
    int16_t i;

    for (i = draw_list_count; i >= 0; i--)
        if (HIGH(shop_stock[i]) == item)
            return true;
    return false;
}

/* a96e Ends the stock, gives every item its sort key price / 16 and sorts */
static void finish_stock(void)
{
    uint16_t i, price;
    Item item;

    shop_stock[draw_list_count + 1] = LIST_END;
    for (i = 0; i <= draw_list_count; i++) {
        item = HIGH(shop_stock[i]);
        price = calc_item_buy_price(item);
        if (HIGH(price) < PRICE_HIGH_LIMIT)                         /* above that the low byte of the price is the key: wrong order */
            price >>= 4;
        shop_stock[i] = WORD(item, price);
    }
    sort_draw_list();
}

/* a844 Stock of the Blacksmith: Dagger, Short Sword and up to 51 random plain arms and armour, dearer in later stages */
void build_blacksmith_stock(void)
{
    uint16_t stage, price_cap;
    int16_t tries;
    Item item;

    seed_shop_stock();
    draw_list_count = 1;
    shop_stock[0] = WORD(ITEM_DAGGER, ITEM_DAGGER);
    shop_stock[1] = WORD(ITEM_SHORT_SWORD, ITEM_SHORT_SWORD);
    stage = quest_stage & QUEST_STAGE_MASK;
    if (stage > QUEST_STAGE_BYTE_LAST)
        stage = QUEST_STAGE_BYTE_LAST;
    price_cap = shop_price_caps[stage];
    for (tries = STOCK_TRIES; tries; tries--) {
        item = seeded_random_byte() >> 1;
        if (item == 0 || item_prices[item] > price_cap || !is_plain_equipment(item) || is_in_stock(item))
            continue;
        shop_stock[++draw_list_count] = WORD(item, item);
    }
    finish_stock();
}

/* a8d5 Stock of the Artificer: Horn, Mixing Bowl and random amulets, wands, scrolls, potions, instruments and magical arms.
   Original bug: the flags in the high byte of quest_stage are not removed. With QUEST_FLAG_SEWER_OFFERED the price limit
   is read from far outside of the table, modulo 64 KB */
void build_artificer_stock(void)
{
    uint16_t stage, price_cap, item;
    int16_t tries;

    seed_shop_stock();
    draw_list_count = 1;
    shop_stock[0] = WORD(ITEM_HORN, ITEM_HORN);
    shop_stock[1] = WORD(ITEM_MIXING_BOWL, ITEM_MIXING_BOWL);
    stage = quest_stage;
    if (LOW(stage) >= QUEST_STAGE_BYTE_LAST)
        stage = QUEST_STAGE_BYTE_LAST;
    price_cap = *DATA_PTR(uint16_t, DATA_OFFSET(shop_price_caps) + stage * 2);
    for (tries = STOCK_TRIES; tries; tries--) {
        item = seeded_random_byte() + 1 >> 1;
        item += (item >> 1) + 1;                        /* 1 to 193 */
        if (item >= ITEM_MIXING_BOWL_NO || item_prices[item] > price_cap || is_plain_equipment(item) || is_in_stock(item))
            continue;
        shop_stock[++draw_list_count] = WORD(item, item);
    }
    finish_stock();
}

/* ---- Apothecary */

/* a9a0 Offer for the n-th reagent the site has; menu_state = reagent */
static void show_reagent_offer(uint16_t line)
{
    uint8_t stock = site_reagent_stock[current_site];
    uint16_t reagent;

    for (reagent = 0; reagent < REAGENT_COUNT; reagent++)
        if (stock & bit_masks_byte[reagent] && --line == 0) {
            menu_state = reagent;
            set_menu_line_commands(CMD_IGNORE, CMD_IGNORE, CMD_1, CMD_2, CMD_3, CMD_4);
            clear_menu_text_panel();
            print_centred_word(reagent + WORD_FIRST_REAGENT, 4, MENU_TEXT_COLOUR);
            reagent_offer_price = LOW(calc_reagent_price());
            print_text(txt_reagent_offer);
            return;
        }
}

/* aa12 Buys 1, 10 or 100 of the reagent menu_state; the party can hold 999 */
static void buy_reagents(uint16_t choice)
{
    uint8_t quantity = reagent_quantities[choice];
    uint16_t *stock = &reagent_stock[menu_state ^ REAGENT_LAST];    /* stored in reversed order */
    uint16_t new_stock = *stock + quantity;

    if (new_stock >= REAGENT_LIMIT_PLUS_1)
        return;
    if (!pay_gold(get_active_hero(), LOW(calc_reagent_price()) * quantity))
        return;
    *stock = new_stock;
    draw_party_status_panel();
}

/* a993 Apothecary: 1-5 choose a reagent, then 2-4 the quantity */
void town_page_apothecary(TownCommand command)
{
    if (!MENU_IS_OPEN(menu_state)) {
        if (command < CMD_6)
            show_reagent_offer(command);
    } else if (command == CMD_ESCAPE || command == CMD_1)
        redraw_location_menu();
    else if (command < CMD_5)
        buy_reagents(command - 1);
}

/* a9ea Price of one unit of the reagent menu_state: 3 + 2 * number + 0..3 by place and day (number 0 always 3) */
uint16_t calc_reagent_price(void)
{
    uint16_t random_part = menu_state ? seed_rng_by_place_day() & 3 : 0;

    return random_part + 3 + menu_state * 2;
}
