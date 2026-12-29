/* Internal header of the town modules town, townspec, townshop, townfolk and dunlevel. */
#ifndef TOWNINT_H
#define TOWNINT_H

#define GOLD(hero) (*(uint32_t *)&(hero)->gold_lo)          /* gold_hi:gold_lo as one number */

/* menu_state is used as two bytes in most sub pages: high byte = page kind, low byte = item, song, list page... */
#define menu_state_low  (*(uint8_t *)&menu_state)
#define menu_state_high (*((uint8_t *)&menu_state + 1))
#define MENU_IS_OPEN(state) ((int16_t)(state) >= 0)         /* a sub page is open; MENU_TOP is negative */

/* The texts of the menu panel begin with their own cursor position, so the text position passed in does not matter */
#define print_text(text) print_control_string((uint8_t *)&(text), 0)

/* town.c */
void set_menu_line_commands(TownCommand line0, TownCommand line1, TownCommand line2, TownCommand line3, TownCommand line4, TownCommand line5);
void set_yes_no_commands(void);
void print_no_credit_at_row(uint8_t row);
Offset print_numbered_line(void);
void take_out_item(HeroRecord *hero, uint16_t slot);
bool8 pay_gold(HeroRecord *hero, uint16_t price);

/* townspec.c */
void town_page_king(TownCommand command);
void town_page_ancient(TownCommand command);
void town_page_fagranc(TownCommand command);
void town_page_dark_tower(TownCommand command);
void town_page_moonhenge(TownCommand command);
void town_page_unshrine(TownCommand command);
void town_page_castle(TownCommand command);
void town_page_city(TownCommand command);
void town_page_enemy_banner(TownCommand command);

/* townfolk.c */
void town_page_guild(TownCommand command);
void town_page_temple(TownCommand command);
void town_page_tavern(TownCommand command);
void reclothe_draw_hero(void);

/* townshop.c */
void town_page_blacksmith(TownCommand command);
void town_page_artificer(TownCommand command);
void town_page_apothecary(TownCommand command);

/* dunlevel.c */
void start_dungeon_with_level(uint16_t last_level, uint8_t level, DungeonId dungeon, uint8_t *tilesets);

#endif
