/* The values of a character */
#include "program.h"

/* 0941 As draw_stats_panel, and once more on the other page */
void refresh_stats_panel(void)
{
    ui_flags |= UI_STATS_CHANGED;
    draw_stats_panel();
}

/* 094b Name, armour class, attack and defence factor, the six attributes and hit points of the current class */
void draw_stats_panel(void)
{
    TextPlace place;
    StatNumberText *number = stat_number_text;
    uint8_t *stat = (uint8_t *)&work_stats;
    uint8_t strength, dexterity, value;
    uint16_t factor, bonus, flags, i;

    draw_stats_background();
    text_opaque = 0;
    place = print_text(msg_stat_labels, 0);
    text_color = TEXT_COLOUR_STATS;
    place = print_text((uint8_t *)&character_names[current_class], place.text_pos);
    print_text(place.next - 1, draw_text_char(CHAR_SPACE, place.text_pos));     /* the second part is behind the end of the first */

    compute_final_stats();
    work_stats.armour_bonus = ARMOUR_CLASS_BASE - work_stats.armour_bonus;
    for (i = STATS_SHOWN; i != 0; i--) {
        value = *stat++;
        flags = 0;
        if (value < NEEDS_NO_SPACE) flags = WORD(NUM_LEADING_SPACE, 0);
        if (value & SIGN_BIT) flags |= WORD(NUM_MINUS, 0);          /* original bug: the number behind the minus sign would be 256 - n; no
                                                                   choice leads to an armour class below 0 */
        number->value_high = flags;
        number->value = value;
        number++;
    }

    strength = work_stats.strength;
    dexterity = work_stats.dexterity;
    if (current_class == SLOT_BERSERKER) {
        strength += BERSERKER_STRENGTH_BONUS;
        dexterity += BERSERKER_DEXTERITY_BONUS;
    }
    factor = ATTACK_BASE_RUNEMASTER;
    if (current_class != SLOT_RUNEMASTER) factor *= 2;
    factor += stat_bonus(strength) * 6;
    factor += (stat_bonus(dexterity) * 5 + 1) / 2;
    number->value = factor;
    number++;
    factor = DEFENCE_BASE_RUNEMASTER;
    if (current_class != SLOT_RUNEMASTER) factor *= 2;
    bonus = stat_bonus(dexterity);
    number->value = factor + bonus * 9;
    number++;
    number->value = work_stats.hits;                            /* hit points: of all, and left, which is the same at the start */
    number++;
    number->value_high = work_stats.hits < HITS_NEED_NO_SPACE ? WORD(NUM_LEADING_SPACE, 0) : 0;
    number->value = work_stats.hits;
    text_color = TEXT_COLOUR_STATS;
    print_text((uint8_t *)stat_number_text, 0);
    text_opaque = TEXT_OPAQUE;
}

/* 0a5d Values of the current class, changed by the average of its elements */
void compute_final_stats(void)
{
    HeroChoice choice = class_flags[current_class];
    uint8_t *stat = (uint8_t *)&work_stats;
    int8_t *change = (int8_t *)element_stat_modifiers;
    int16_t sum, count;
    uint16_t i;

    work_stats = class_base_stats[current_class];
    for (i = STAT_COUNT; i != 0; i--) {
        sum = 0;
        count = 0;
        if (choice & CHOICE_EARTH) {
            sum += change[0];
            count++;
        }
        if (choice & CHOICE_FIRE) {
            sum += change[STAT_COUNT];
            count++;
        }
        if (choice & CHOICE_AIR) {
            sum += change[2 * STAT_COUNT];
            count++;
        }
        if (choice & CHOICE_WATER) {
            sum += change[3 * STAT_COUNT];
            count++;
        }
        if (count != 0) *stat += sum / count;                   /* rounded towards 0 */
        stat++;
        change++;
    }
}

/* 0aca 0 up to 12, 1 for 13 and 14, then one more per point */
uint8_t stat_bonus(uint8_t stat)
{
    if (stat < STAT_BONUS_BASE) return 0;
    if (stat == STAT_BONUS_BASE) return 1;
    return stat - STAT_BONUS_BASE;
}

/* 0ad8 */
void draw_stats_background(void)
{
    blit_planar_rect(stats_panel_image, STATS_PANEL_POS, STATS_PANEL_SIZE);
}
