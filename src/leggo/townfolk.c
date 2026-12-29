/* Town pages where the party deals with people: Guild (training, renaming, clothes, cellar), Temple and Tavern,
   and the line editor for names and riddle answers. */
#include "leg.h"
#include "townint.h"

/* ---- Guild */

/* a148 Training: offers the next level, or tells how much experience is missing.
   menu_state low byte = hero, high byte 1 = offer */
static void show_training_page(void)
{
    HeroRecord *hero;
    uint32_t experience, needed, price;
    Offset text_pos;

    menu_state = selected_hero;
    hero = get_hero_by_index(selected_hero);
    clear_menu_text_panel();
    experience = *(uint32_t *)&hero->experience_lo >> 3;
    needed = level_exp_table[hero->level];
    if (experience < needed) {
        needed -= experience;
        training_missing_high = (uint16_t)(needed >> WORD_BITS);
        training_missing_low = (uint16_t)needed;
        text_pos = print_text(txt_training_not_yet);
    } else {
        menu_state_high = 1;
        price = (uint32_t)TRAINING_PRICE_PER_LEVEL * hero->level;
        training_price_high = (uint16_t)(price >> WORD_BITS);
        training_price_low = (uint16_t)price;
        menu_line_commands[4] = CMD_NO;
        menu_line_commands[5] = CMD_YES;
        text_pos = print_text(txt_training_offer);
    }
    text_pos = print_word(selected_hero * 2 + WORD_FIRST_HERO, 0, text_pos).text_pos;
    draw_char(CHAR_PERIOD, text_pos);
}

/* Reads a name of at least one character; its length, or 0 if the player gave up */
static uint16_t input_name(uint16_t max_length, TextField *field)
{
    TextInput input;

    do {
        input = input_text_field(max_length, field);
        if (input.cancelled)
            return 0;
    } while (input.length == 0);
    return input.length;
}

/* Copies a typed text over a word of a list; the position behind it */
static uint8_t *copy_name(uint8_t *dest, TextField *field, uint16_t length)
{
    char *text = field->text;

    while (length--)
        *dest++ = *text++;
    return dest;
}

static void fill_name_end(uint8_t *dest, uint16_t count)
{
    while (count--)
        *dest++ = TXT_END;
}

/* a1bc Rename: common name, rest of the name and home place replace the words of the hero */
static void rename_hero(void)
{
    uint16_t common_length, rest_length, home_length, max_length;
    uint8_t *dest;

    clear_menu_text_panel();
    print_text(txt_rename);
    if ((common_length = input_name(COMMON_NAME_MAX, &field_common_name)) == 0)
        return;
    print_text(txt_rename_rest);
    max_length = NAME_TEXT_BYTES - common_length;
    if (max_length > REST_NAME_MAX)
        max_length = REST_NAME_MAX;
    if ((rest_length = input_name(max_length, &field_rest_of_name)) == 0)
        return;
    print_text(txt_rename_from);
    max_length = NAMES_TOTAL_MAX - (common_length + rest_length);
    if (max_length > HOME_NAME_MAX)
        max_length = HOME_NAME_MAX;
    if ((home_length = input_name(max_length, &field_home_place)) == 0)
        return;

    /* two words with their length bytes share 17 bytes: length, common name, length of the rest, rest, ffh... */
    dest = find_word(selected_hero * 2 + WORD_FIRST_HERO).text;
    dest[-1] = common_length;
    dest = copy_name(dest, &field_common_name, common_length);
    *dest++ = NAME_TEXT_BYTES - common_length;
    dest = copy_name(dest, &field_rest_of_name, rest_length);
    fill_name_end(dest, NAME_TEXT_BYTES - common_length - rest_length);

    dest = find_word(selected_hero + HOME_NAME_WORD).text;
    dest = copy_name(dest, &field_home_place, home_length);
    fill_name_end(dest, HOME_NAME_MAX - home_length);

    /* "<hero>'s" for the corpse item */
    dest = find_counted_string(selected_hero + ITEM_WORD_CORPSE_FIRST, item_word_list).text;
    dest = copy_name(dest, &field_common_name, common_length);
    *dest++ = ASCII_QUOTE;
    *dest++ = ASCII_S;
    fill_name_end(dest, COMMON_NAME_MAX - common_length);

    pointer_button_state &= ~POINTER_CLICK;
    redraw_location_menu();
    draw_party_status_panel();
}

/* a119 Guild: 1 training, 2 rename, 3 clothes, 4 the cellar (a dungeon with monster level 1) */
void town_page_guild(TownCommand command)
{
    if (MENU_IS_OPEN(menu_state)) {
        handle_guild_subpage(command, menu_state);
        return;
    }
    switch (command) {
    case CMD_1: show_training_page(); break;
    case CMD_2: rename_hero(); break;
    case CMD_3: show_reclothe_page(); break;
    case CMD_4: start_dungeon_with_level(1, 1, DUNGEON_GUILD_CELLAR, tilesets_guild_cellar); break;
    }
}

/* a2b2 Line editor for names and riddles; the town animation goes on. The first letter is a capital, Caps Lock toggles.
   Enter ends it; Escape or a click cancels and draws the page again */
TextInput input_text_field(uint16_t max_length, TextField *field)
{
    TextInput input;
    char *text = field->text;
    bool8 small_letters = false;
    ScanCode key;
    char ch;
    int16_t i;

    text[max_length] = TXT_END;
    for (i = max_length - 1; i >= 0; i--)
        text[i] = BLANK;
    input.length = 0;
    input.cancelled = false;
    pointer_button_state &= ~POINTER_CLICK;
    for (;;) {
        last_scancode = KEY_NONE;
        do {
            if (pointer_button_state & POINTER_CLICK)
                goto cancel;
            if (tick_countdown == 0) {
                tick_countdown = FRAME_TICKS_TOWN;
                tick_scene_animation();
                present_full_screen();
            }
            key = last_scancode;
        } while (key == KEY_NONE);
        if (key & SIGN_BIT)
            continue;
        ch = scancode_to_char[key];
        if (ch < 0)                                     /* key without a character */
            continue;
        if (ch == 0) {                                  /* Caps Lock */
            small_letters = !small_letters;
            continue;
        }
        if (ch == CHAR_RETURN)
            return input;
        if (ch > CHAR_RETURN) {
            if (input.length == max_length)
                continue;
            if (small_letters && ch >= ASCII_A && ch < ASCII_Z_PLUS_1)
                ch += ASCII_LOWER_CASE;
            text[input.length++] = ch;
            if (input.length == 1)
                small_letters = true;
        } else if (ch == 1) {                           /* Backspace */
            if (input.length == 0)
                continue;
            text[--input.length] = BLANK;
        } else                                          /* 2 = Escape */
            goto cancel;
        print_control_string((uint8_t *)field, 0);
        present_full_screen();
    }
cancel:
    pointer_button_state &= ~POINTER_CLICK;
    redraw_location_menu();
    draw_party_status_panel();
    input.cancelled = true;
    return input;
}

/* a36f Clothes page: help text, frame and figure of the hero */
void show_reclothe_page(void)
{
    uint8_t far *frame = FARPTR(uint8_t, SEG_OBJECT_GFX, RECLOTHE_FRAME_IMAGE);

    set_menu_line_commands(CMD_ESCAPE, CMD_ESCAPE, CMD_ESCAPE, CMD_ESCAPE, CMD_ESCAPE, CMD_ESCAPE);
    clear_menu_text_panel();
    menu_state = MENU_GUILD_RECLOTHE;
    print_text(txt_reclothe);
    set_panel_palette((uint8_t far *)&border_colour_maps[4]);
    blit3(RECLOTHE_Y, RECLOTHE_FRAME_LEFT_X, LOW(RECLOTHE_FRAME_DIMS), HIGH(RECLOTHE_FRAME_DIMS), frame);
    blit3_mirror_h(RECLOTHE_Y, RECLOTHE_FRAME_RIGHT_X, LOW(RECLOTHE_FRAME_DIMS), HIGH(RECLOTHE_FRAME_DIMS), frame);
    reclothe_draw_hero();
}

/* a430 Draws the selected hero in his colours into the frame */
void reclothe_draw_hero(void)
{
    fill_rect(RECLOTHE_HERO_X, RECLOTHE_Y, RECLOTHE_HERO_SIZE, RECLOTHE_HERO_SIZE, RECLOTHE_PAPER);
    select_colour_map_from(selected_hero, (ColourMap *)hero_colour_maps);
    blit3(RECLOTHE_Y, RECLOTHE_HERO_X, LOW(SPRITE32_DIMS), HIGH(SPRITE32_DIMS), FARPTR(uint8_t, SEG_HERO_SPRITES, selected_hero * SPRITE_SET_BYTES + RECLOTHE_POSE));
    draw_party_status_panel();
}

/* a3d5 Clothes page: page up and down choose one of 8 colour maps */
static void change_clothes(TownCommand command, uint8_t colour_set)
{
    uint8_t picture_set = selected_hero;
    int16_t i;

    if (command == CMD_ENTER) {
        redraw_location_menu();
        return;
    }
    if (command == CMD_PAGE_UP)
        colour_set--;
    else if (command == CMD_PAGE_DOWN)
        colour_set++;
    else
        return;
    colour_set &= 7;
    menu_state_low = colour_set;
    if (get_active_hero()->misc_flags & MISC_ALTERNATE_PICTURE)
        picture_set += 4;
    for (i = 0; (uint16_t)i < sizeof(ColourMap); i++)
        hero_colour_maps[selected_hero * sizeof(ColourMap) + i] = hero_clothes_maps[picture_set * 8 + colour_set].colours[i];
    reclothe_draw_hero();
}

/* a479 Yes to the training of a hero: the active hero pays; two random attributes and the hit points rise */
static void train_hero(uint8_t hero_index)
{
    HeroTrainingView *hero = (HeroTrainingView *)get_hero_by_index(hero_index);
    uint16_t picks[2];
    Offset text_pos;
    uint16_t i, hp;

    if (!pay_gold(get_active_hero(), TRAINING_PRICE_PER_LEVEL * hero->level)) {
        print_no_credit_at_row(NO_CREDIT_ROW);
        return;
    }
    hero->level++;
    for (i = 0; i < 2; i++) {
        picks[i] = train_attribute_pick[random_byte() & 7];
        hero->attributes[picks[i]].base++;
    }
    hp = hero->hp_max + (uint8_t)((random_byte() & TRAINING_HP_MASK) + TRAINING_HP_BASE + hero->attributes[5].base);  /* constitution */
    if (hp > HP_LIMIT)
        hp = HP_LIMIT;
    hero->hp_max = hp;
    hero->hp = hp;
    compute_effective_stats((HeroStatView *)hero);

    clear_menu_text_panel();
    text_pos = print_text(txt_level_gained);
    draw_char(CHAR_PERIOD, print_word(menu_state_low * 2 + WORD_FIRST_HERO, 0, text_pos).text_pos);
    text_pos -= TEXT_TWO_ROWS;
    print_word(train_attribute_words[picks[1]], 0, text_pos);
    text_pos -= TEXT_ROW_BYTES;
    draw_char(CHAR_COMMA, print_word(train_attribute_words[picks[0]], 0, text_pos).text_pos);
    menu_state = 0;
    draw_party_status_panel();
}

/* a3b9 Sub pages of the Guild: high byte 1 training offer, 2 clothes, otherwise a message */
void handle_guild_subpage(TownCommand command, uint16_t state)
{
    uint8_t page = HIGH(state);

    if (command == CMD_ESCAPE)
        redraw_location_menu();
    else if (page == 1) {
        if (command == CMD_YES)
            train_hero(LOW(state));
        else if (command == CMD_NO)
            redraw_location_menu();
    } else if (page == GUILD_RECLOTHE_PAGE)
        change_clothes(command, LOW(state));
    else
        redraw_location_menu();
}

/* ---- Temple */

/* aa71 A Serpent Potion for the active hero, if he has a free place */
static void buy_healing_potion(HeroRecord *hero)
{
    int16_t slot;

    for (slot = INVENTORY_LAST; slot >= 0; slot--)
        if (hero->inventory[slot] == 0) {
            if (pay_gold(hero, HEALING_POTION_PRICE)) {
                hero->inventory[slot] = ITEM_SERPENT_POTION_A7;
                hero->held_index = slot;
                draw_party_status_panel();
            }
            return;
        }
}

/* aabe Revives every hero whose corpse the party carries, free of charge */
static void revive_heroes(void)
{
    PartyItemPlace corpse;
    HeroRecord *hero = heroes;
    bool8 revived = false;
    int16_t i;

    for (i = 0; i < HEROES; i++, hero++) {
        corpse = find_party_item(CORPSE_FIRST + i);
        if (corpse.missing)
            continue;
        revived = true;
        take_out_item(corpse.hero, corpse.slot);
        hero->hp = hero->hp_max;
        hero->cell.y &= WITHOUT_SIGN_BIT;                           /* no longer dead */
    }
    if (revived)
        draw_party_status_panel();
}

/* ab10 Prayer: 1, 4 or 16 tries to raise the luck, each succeeds with (16 - luck) / 16 */
static void pray_for_luck(HeroRecord *hero, uint16_t choice)
{
    uint16_t tries, luck, limit;
    char *text;

    if (!pay_gold(hero, prayer_costs[choice])) {
        print_no_credit_at_row(8);
        return;
    }
    luck = hero->luck_max;
    limit = luck << 4;
    for (tries = prayer_tries[choice]; tries; tries--)
        if (random_byte() >= limit)
            luck++;
    text = &txt_prayer_no_luck;
    if (hero->luck_max != LOW(luck)) {
        text = &txt_prayer_luck;
        prayer_new_luck = luck;
        if (luck >= LUCK_LIMIT) {
            luck = LUCK_LIMIT;
            text = &txt_prayer_maximum;
        }
        hero->luck = luck;
        hero->luck_max = luck;
    }
    menu_state = MENU_MESSAGE;
    clear_menu_text_panel();
    print_word_ds(selected_hero * 2 + WORD_FIRST_HERO, 0, print_control_string((uint8_t *)text, 0));
    draw_party_status_panel();
}

/* aa54 Temple: 1 revive, 2 prayers (then 2-4 choose the price), 3 potion */
void town_page_temple(TownCommand command)
{
    HeroRecord *hero = get_active_hero();

    if (MENU_IS_OPEN(menu_state)) {
        if (menu_state == MENU_MESSAGE || command >= CMD_ESCAPE || command < CMD_2)
            redraw_location_menu();
        else if (command <= CMD_4)
            pray_for_luck(hero, command - CMD_2);
        return;
    }
    if (command >= CMD_4)
        return;
    if (command == CMD_1)
        revive_heroes();
    else if (command == CMD_2) {
        menu_state = 0;
        set_menu_line_commands(CMD_OTHER_KEY, CMD_OTHER_KEY, CMD_1, CMD_2, CMD_3, CMD_4);
        clear_menu_text_panel();
        print_text(txt_prayer_menu);
    } else
        buy_healing_potion(hero);
}

/* ---- Tavern */

/* ac61 Two songs of the list draw_list_count, shop_stock; low byte of the state = page */
static void show_song_page(uint16_t state)
{
    uint16_t *titles;
    Offset text_pos;

    menu_state = state;
    clear_menu_text_panel();
    text_pos = print_text(txt_song_list);
    titles = shop_stock + menu_state_low * 2;
    print_word(titles[0], 0, text_pos);
    print_word(titles[0] + 1, 0, text_pos + TEXT_ROW_BYTES);
    if (titles[1] & SIGN_BIT_WORD)                             /* end of the list */
        return;
    text_pos = print_text(txt_song_line_2);
    print_word(titles[1], 0, text_pos);
    print_word(titles[1] + 1, 0, text_pos + TEXT_ROW_BYTES);
}

/* abc1 The minstrel is in another town, depending on the day; where he is he teaches the unknown songs */
static void find_minstrel(void)
{
    uint16_t rolls, site, i;

    clear_menu_text_panel();
    room_rng_state = (day_of_month >> 1) + game_month + session_random_seed;
    rolls = room_rng_state + 1;
    do
        site = seeded_random_byte();
    while (--rolls);
    site &= SITE_ROLL_MASK;
    if (site >= SITES_ORDINARY)
        site -= SITES_ORDINARY;
    if ((site_type[site] & SITE_TYPE_MASK) == SITE_TYPE_KEEP)
        site = 0;
    menu_state = MENU_TAVERN_DONE;
    if (site != current_site) {
        print_word(site + SITE_NAME_WORD, 0, print_text(txt_minstrel_elsewhere));
        return;
    }
    if (songs_known == ALL_SONGS) {
        print_text(txt_all_songs_known);
        return;
    }
    set_menu_line_commands(CMD_1, CMD_1, CMD_IGNORE, CMD_2, CMD_2, CMD_ESCAPE);
    draw_list_count = COUNT_NONE;                           /* number of songs minus 1 */
    for (i = 0; i < 8; i++)
        if (!(songs_known & bit_masks_byte[i]))
            shop_stock[++draw_list_count] = i * 2 + SONG_TITLE_WORD;
    shop_stock[draw_list_count + 1] = LIST_END;
    show_song_page(MENU_TAVERN_SONGS);
}

/* ad0d Offer of one song; menu_state = song */
static void show_song_offer(uint16_t title)
{
    Offset text_pos;
    uint16_t song;

    menu_state = title;
    clear_menu_text_panel();
    print_centred_word(LOW(title), 4, MENU_TEXT_COLOUR);
    print_centred_word(LOW(title + 1), 5, MENU_TEXT_COLOUR);
    text_pos = print_text(txt_song_offer);
    song = (uint16_t)(title - SONG_TITLE_WORD) >> 1;
    menu_state = song;
    set_yes_no_commands();
    text_pos = print_word(song + SONG_STAT_WORD, 0, text_pos).text_pos;
    draw_char(CHAR_PERIOD, text_pos);
}

/* accd Song list: page up and down, 1 and 2 choose a song */
static void handle_song_list(TownCommand command, uint16_t state)
{
    uint8_t page = LOW(state);
    uint16_t title;

    if (page != 0 && page <= SIGN_BIT && command == CMD_PAGE_UP) {
        show_song_page(state - 1);
        return;
    }
    if (draw_list_count >= (uint8_t)(page + 1) * 2 && command == CMD_PAGE_DOWN) {
        show_song_page(state + 1);
        return;
    }
    if (command != CMD_1 && command != CMD_2)
        return;
    title = shop_stock[page * 2 + command - 1];
    if (!(title & SIGN_BIT_WORD))
        show_song_offer(title);
}

/* ad56 Yes or No to a song */
static void confirm_song(TownCommand command)
{
    if (command != CMD_NO) {
        if (command != CMD_YES)
            return;
        if (!pay_gold(get_active_hero(), SONG_PRICE)) {
            print_no_credit_at_row(NO_CREDIT_ROW);
            return;
        }
        songs_known |= bit_masks_byte[menu_state];
        draw_party_status_panel();
    }
    redraw_location_menu();
}

/* ad9d The barkeep takes his 10 gold and tells the rumour of the quest stage, if a random walk over the sites ends
   here; otherwise he names the town where it is told. After the rumour he only tells jokes.
   Original bug: at stage 6 with QUEST_FLAG_SEWER_OFFERED the stage 4006h is used as index of the rumour texts */
static void ask_barkeep(void)
{
    uint16_t stage, rolls, site;

    if (!pay_gold(get_active_hero(), BARKEEP_PRICE)) {
        print_no_credit();
        return;
    }
    draw_party_status_panel();
    clear_menu_text_panel();
    menu_state = MENU_TAVERN_DONE;
    print_text(txt_barkeep);
    stage = quest_stage;
    if (stage & QUEST_FLAG_RUMOUR_HEARD) {
        print_text(txt_barkeep_rips_off);
        print_control_string(barkeep_joke_texts[random_byte() & 7], 0);
        return;
    }
    if (stage != QUEST_START && stage != QUEST_KILL_KING) {
        rolls = stage & KEEP_HIGH_BYTE | LOW(stage + session_random_seed);
        room_rng_state = LOW(rolls);
        do
            site = seeded_random_byte();
        while ((int16_t)--rolls >= 0);
        do {
            site = (site + 1) & SITE_ROLL_MASK;
            if (site >= SITES_ORDINARY)
                site -= SITES_ORDINARY;
        } while (site != current_site && (site_type[site] & SITE_TYPE_MASK) == SITE_TYPE_KEEP);
        if (site != current_site) {
            print_word(site + SITE_NAME_WORD, 0, print_text(txt_barkeep_colleague));
            return;
        }
        quest_stage |= QUEST_FLAG_RUMOUR_HEARD;
    }
    print_control_string(barkeep_rumour_texts[stage], 0);
}

/* ab8c Tavern: 1 a drink for the barkeep, 2 the minstrel. High byte of the state: 0 song offer, 1 drink, 2 song list, 3 message */
void town_page_tavern(TownCommand command)
{
    uint16_t state = menu_state;

    if (!MENU_IS_OPEN(state)) {
        if (command == CMD_1) {
            clear_menu_text_panel();
            menu_state = MENU_TAVERN_DRINK;
            set_menu_line_commands(CMD_OTHER_KEY, CMD_OTHER_KEY, CMD_OTHER_KEY, CMD_NO, CMD_YES, CMD_ESCAPE);
            print_text(txt_barkeep_offer);
        } else if (command == CMD_2)
            find_minstrel();
        return;
    }
    if (command == CMD_ESCAPE) {
        redraw_location_menu();
        return;
    }
    switch (HIGH(state)) {
    case 0:
        confirm_song(command);
        break;
    case HIGH(MENU_TAVERN_DRINK):
        if (command == CMD_NO)
            redraw_location_menu();
        else if (command == CMD_YES)
            ask_barkeep();
        break;
    case HIGH(MENU_TAVERN_SONGS):
        handle_song_list(command, state);
        break;
    default:
        redraw_location_menu();
    }
}
