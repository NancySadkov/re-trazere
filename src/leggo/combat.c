/* LEGGO: combat. Melee attack and defence, damage, experience and death, the damage numbers over the
   portraits and the message lines. The numbers of one blow pass through the record "combat". */
#include "leg.h"
#include "cell.h"

bool8 status_icons_shown(void);
Segment apply_damage_segment(Segment segment);

#define COLOUR_MONSTER_HURT 0xb             /* text colours of the messages */
#define COLOUR_HERO_HURT 6
#define VERB_MASK 7

/* 429c One melee blow. Nothing happens if the target stands on an exit tile. Indexes: 0-3 hero, 4-0bh monster */
void melee_attack(uint8_t target_index, uint8_t attacker_index, HeroRecord *target, HeroRecord *attacker)
{
    if (TILE_AT(target->cell) < TILE_FIRST_FLOOR)
        return;
    start_anim_if_idle(random_byte() & 7, attacker);
    start_anim_if_idle((random_byte() & 3) + DEFENCE_ACTION_FIRST, target);
    calc_guard_flag(attacker, target);
    calc_backstab_flag(attacker_index, target, attacker);
    roll_attack_damage(attacker, target, attacker_index, target_index);
    play_sound_effect(SFX_MELEE_HIT);
    apply_damage();
}

/* 42db Starts a combat movement unless the figure is busy with another one */
void start_anim_if_idle(uint8_t action_minus_1, HeroRecord *figure)
{
    if ((int8_t)figure->action <= 0)        /* ACTION_WALKING or ACTION_IDLE */
        figure->action = action_minus_1 + 1;
}

/* 42e9 backstab_flag = 0 when an Assassin strikes from behind (both look in the same direction) */
void calc_backstab_flag(uint8_t attacker_index, HeroRecord *target, HeroRecord *attacker)
{
    backstab_flag = FLAG_OFF;
    if (attacker_index < ACTOR_FIRST_MONSTER && attacker->hero_class == CLASS_ASSASSIN)
        backstab_flag = attacker->facing - target->facing;
}

/* 4303 guard_flag = 0 (defence doubled) with a chance of 3/4, but not while the target strikes or if the attacker's delay is 8 or more */
void calc_guard_flag(HeroRecord *attacker, HeroRecord *target)
{
    guard_flag = FLAG_OFF;
    if ((int8_t)target->action > 0 && (target->action & ACTION_NUMBER_MASK) < DEFENCE_ACTION_FIRST)
        return;
    if (attacker->delay < GUARD_DELAY_MAX && (random_byte() & 3) != 0)
        guard_flag = 0;
}

/* 432b combat.damage of a blow, 0 = miss. Both sides add a roll of 0-99 to their score; the difference gives a quality from 0 (best)
   to 64, or a miss. Monsters with colour maps 20h-27h are hurt by Mystic weapons only */
void roll_attack_damage(HeroRecord *attacker, HeroRecord *defender, uint8_t attacker_index, uint8_t defender_index)
{
    int16_t margin, quality;
    uint16_t damage, armour, half;
    uint8_t slot, weapon;

    combat.damage = 0;
    if (defender_index >= ACTOR_FIRST_MONSTER && attacker_index < ACTOR_FIRST_MONSTER
        && defender->order.monster->colour_map >> 3 == COLOUR_GROUP_MYSTIC_ONLY) {
        slot = attacker->equipment[SLOT_WEAPON];
        if (slot & SIGN_BIT)
            return;
        weapon = attacker->inventory[slot];
        if (weapon < MYSTIC_FIRST || weapon >= MYSTIC_END)
            return;
    }
    calc_attack_and_defence(attacker, defender, attacker_index, defender_index);
    margin = random_percent() + combat.attack;
    margin -= random_percent() + combat.defence;
    if (margin >= 0) {
        quality = ROLL_LIMIT - margin;
        if (quality < 0)
            quality = 1;
    } else {
        if ((uint16_t)-margin >= ROLL_LIMIT)
            return;
        quality = ROLL_LIMIT;
    }
    damage = random_below(combat.damage_die) + 1;
    damage += combat.level_term;
    damage += combat.flat_damage;
    damage += stat_bonus(combat.strength);
    if (backstab_flag == 0)
        damage *= 3;
    armour = combat.armour >> 1;
    if ((quality & MARGIN_LOW_MASK) == 0 || (quality & MARGIN_LOW_MASK) >= 8)
        armour++;
    if (damage <= armour)
        return;
    damage -= armour;
    half = (uint16_t)(damage + 1) >> 1;
    if (quality < HIT_GOOD)
        damage += half;
    if (quality < HIT_VERY_GOOD)
        damage += half;
    if (quality < HIT_BEST)
        damage += half;
    combat.damage = damage;
}

/* 43fb Fills the combat record. defence = 5 * level term + 9 * dexterity bonus + parry, doubled on guard; heroes add their bonus.
   Also used by the character screen, with the hero on both sides. Result: offset of the record in the stack segment */
CombatScratch far *calc_attack_and_defence(HeroRecord *attacker, HeroRecord *defender, uint8_t attacker_index, uint8_t defender_index)
{
    CombatStats stats;
    int16_t defence;

    combat.attacker_index = attacker_index;
    combat.target_index = defender_index;
    calc_attack_score(attacker, attacker_index, &combat);
    stats = get_combat_stats(defender, defender_index);
    combat.parry = stats.parry;
    combat.armour = stats.armour;
    defence = 5 * stats.level_term + 9 * stat_bonus(stats.dexterity) + stats.parry;
    if (guard_flag == 0)
        defence *= 2;
    if (defence < 0)
        defence = 0;
    if (defender_index < ACTOR_FIRST_MONSTER)
        defence += defender->defence_bonus;
    combat.defence = defence;
    return &combat;
}

/* 444e attack = 10 * level term + to-hit + 5/2 * dexterity bonus + 6 * strength bonus, doubled for a stab in the back; heroes add their
   bonus. record is the offset of "combat" in the stack segment */
#pragma argsused
void calc_attack_score(HeroRecord *attacker, uint8_t attacker_index, CombatScratch far *record)
{
    CombatStats stats;
    int16_t attack;

    stats = get_combat_stats(attacker, attacker_index);
    combat.attacker_parry = stats.parry;
    combat.flat_damage = stats.flat_damage;
    combat.damage_die = stats.damage_die;
    combat.level_term = stats.level_term;
    combat.strength = stats.strength;
    attack = ATTACK_PER_LEVEL * stats.level_term + stats.to_hit;
    attack += (ATTACK_PER_DEXTERITY_BONUS_X2 * stat_bonus(stats.dexterity) + 1) >> 1;
    attack += ATTACK_PER_STRENGTH_BONUS * stat_bonus(stats.strength);
    if (backstab_flag == 0)
        attack *= 2;
    if (attack < 0)
        attack = 0;
    if (combat.attacker_index < ACTOR_FIRST_MONSTER)
        attack += attacker->attack_bonus;
    combat.attack = attack;
}

/* 44af Fighting values of a figure. Monsters: all from the level. Heroes: weapon and attributes; Berserkers get stronger with the level,
   and rage adds strength */
CombatStats get_combat_stats(HeroRecord *figure, uint8_t figure_index)
{
    CombatStats stats;
    WeaponLookup weapon;
    uint8_t level;

    if (figure_index >= ACTOR_FIRST_MONSTER) {
        level = figure->order.monster->level;
        stats.level_term = level;
        stats.strength = (level >> 1) + MONSTER_STAT_BASE;
        stats.dexterity = stats.strength;
        stats.armour = (uint8_t)(level * 3) >> 1;
        stats.damage_die = LOW(MONSTER_WEAPON);
        stats.flat_damage = HIGH(MONSTER_WEAPON);
        stats.to_hit = 0;
        stats.parry = 0;
        return stats;
    }
    weapon = get_weapon_stats(0, figure);
    stats.damage_die = weapon.die;
    stats.flat_damage = weapon.flat;
    stats.to_hit = weapon.to_hit;
    stats.parry = weapon.parry;
    level = get_level_term(figure);
    if (backstab_flag == 0)
        level *= 2;
    stats.level_term = level;
    stats.strength = figure->strength;
    stats.dexterity = figure->dexterity;
    stats.armour = figure->armour;
    if (figure->hero_class == CLASS_BERSERKER) {
        stats.strength = (uint8_t)((stats.strength + 2) * 2 + level) >> 1;
        stats.dexterity = (uint8_t)(stats.dexterity * 2 + level) >> 1;
    }
    if (figure->flags & ACTOR_BERSERK)
        stats.strength = ((uint8_t)(stats.strength * 2 + level) >> 1) + 4;
    return stats;
}

/* 4516 Bonus of an attribute: 0 below 13, 1 for 13, above it the part over 13 */
uint8_t stat_bonus(uint8_t stat)
{
    if (stat < STAT_BONUS_BASE)
        return 0;
    return stat == STAT_BONUS_BASE ? 1 : stat - STAT_BONUS_BASE;
}

/* 4524 Level of a hero, doubled for all but the Runemaster */
uint8_t get_level_term(HeroRecord *hero)
{
    return hero->hero_class == CLASS_RUNEMASTER ? hero->level : hero->level * 2;
}

/* 4530 Values of the weapon in hand, all 0 without one. Sets bit 7 of backstab_flag if one cannot stab in the back with it */
#pragma argsused
WeaponLookup get_weapon_stats(uint16_t zero, HeroRecord *hero)
{
    WeaponLookup result;
    WeaponStats *weapon;
    uint8_t slot = hero->equipment[SLOT_WEAPON], item;

    result.die = result.flat = result.to_hit = result.parry = 0;
    if (slot & SIGN_BIT)
        return result;
    item = hero->inventory[slot];
    if (item >= WEAPON_ITEM_END)
        return result;
    weapon = &weapon_stats[(uint8_t)(item - WEAPON_ITEM_FIRST)];
    result.die = weapon->damage_die;
    result.flat = weapon->flat_damage & WEAPON_DAMAGE_MASK;
    result.to_hit = weapon->to_hit;
    result.parry = weapon->parry;
    backstab_flag |= ~weapon->flat_damage & WEAPON_NO_BACKSTAB;
    return result;
}

static void add_experience(HeroRecord *hero, uint16_t points)
{
    uint32_t sum = (uint32_t)hero->experience_lo + points;

    hero->experience_lo = (uint16_t)sum;
    hero->experience_hi += (uint16_t)(sum >> WORD_BITS);
}

/* Experience for damage dealt by a hero. If another hero paralysed the monster, he gets half and the attacker the same half.
   In rage only 3/4, Troubadour and Assassin 5/4 */
static void credit_damage(uint8_t hero_index, uint8_t paralysing_hero, uint16_t points)
{
    HeroRecord *hero;

    if (!(paralysing_hero & SIGN_BIT)) {
        hero = get_hero_by_index(paralysing_hero);
        points >>= 1;
        add_experience(hero, points);
    }
    hero = get_hero_by_index(hero_index);
    if (hero->flags & ACTOR_BERSERK)
        points -= points >> 2;
    else if (hero->hero_class >= CLASS_TROUBADOUR)
        points += (uint16_t)(points + 2) >> 2;
    add_experience(hero, points);
}

/* Every living hero gets experience for a kill: 16 * monster level, and more the farther he is behind the best one */
static void credit_kill(uint8_t monster_level_now)
{
    uint16_t best = 0, behind;
    int16_t i;

    for (i = 0; i < HERO_COUNT; i++)
        if (heroes[i].experience_hi > best)
            best = heroes[i].experience_hi;
    for (i = 0; i < HERO_COUNT; i++) {
        if (heroes[i].cell.y & NOT_THERE)
            continue;
        behind = LOW((uint16_t)(best - heroes[i].experience_hi) >> 2);
        add_experience(&heroes[i], WORD(behind, behind) + monster_level_now * LEVEL_EXPERIENCE);
    }
}

/* Takes a dead monster out of the room; it drops its item, or gold with a chance of 1/4 */
static void remove_dead_monster(uint8_t figure_index)
{
    Monster *monster = figure_pointers[figure_index];
    MonsterStats *stats = monster->stats;
    Cell cell;
    Item item;

    figure_pointers[figure_index] = NO_ADDRESS(Monster);
    cell = monster->cell;
    item = stats->carried_item;
    free_node16((SpellNode *)monster);
    free_node16((SpellNode *)stats);
    if (item == ITEM_NO_ITEM && (random_byte() & 3) == 0)
        item = ITEM_GOLD;
    drop_item_and_redraw_tile(cell, item);
}

/* "<attacker> bashes for 12". Original bug: for damage of nobody (attacker 0ffh) the pointer is read far behind the table */
static void print_hit_message(void)
{
    uint8_t attacker = combat.attacker_index;
    Actor *figure;

    if (attacker >= ACTOR_FIRST_MONSTER) {
        figure = (Actor *)figure_pointers[attacker];
        msg_hits_for.name_word = WORD_MONSTER;
    } else {
        figure = (Actor *)&heroes[attacker];
        msg_hits_for.name_word = attacker * 2 + HERO_NAME_WORD;
    }
    msg_hits_for.verb_word = WORD_BLASTS;
    if ((int8_t)figure->action > 0)
        msg_hits_for.verb_word = (figure->action & VERB_MASK) + WORD_FIRST_BLOW;
    msg_hits_for.damage = combat.damage;
    print_message_line((uint8_t *)&msg_hits_for);
}

/* Damage to a monster: experience goes to the hero who struck, or to the one who enthralled the striking monster */
static void damage_monster(void)
{
    Monster *monster = figure_pointers[combat.target_index], *striker;
    MonsterStats *stats;
    uint8_t hero_index = combat.attacker_index;
    uint16_t dealt = combat.damage;

    if (IS_FREE_SLOT(monster))
        return;
    stats = monster->stats;
    if (stats->hp < dealt)
        dealt = stats->hp;
    stats->hp -= combat.damage;
    if (hero_index >= ACTOR_INDEX_END)
        hero_index = ACTOR_NOBODY;
    else if (hero_index >= ACTOR_FIRST_MONSTER) {
        striker = figure_pointers[hero_index];
        hero_index = striker->flags & MONSTER_ENTHRALLED ? striker->stats->controller : ACTOR_NOBODY;
    }
    if (!(hero_index & SIGN_BIT))
        credit_damage(hero_index, stats->paralysing_hero, dealt);
    if (stats->hp & SIGN_BIT_WORD) {
        if (!(hero_index & SIGN_BIT))
            credit_kill(stats->level);
        remove_dead_monster(combat.target_index);
    }
    print_hit_message();
}

/* A blow of more than a third of the hero's hp needs luck: it is halved (at most half of his hp) and costs a point of luck for good, or a
   monster misses. Luck above 7 is never missed by the roll. Result: 1 = no damage at all */
static bool8 save_by_luck(HeroRecord *hero, uint8_t name_word)
{
    uint16_t damage = combat.damage >> 1;
    uint8_t luck = hero->luck_max, limit, roll;

    msg_out_of_luck.name_word = name_word;
    if ((uint16_t)(hero->hp << 1) < (uint16_t)(combat.damage * 3))
        damage = hero->hp >> 1;
    if (luck != 0)
        combat.damage = damage;
    limit = luck < 4 ? 4 : luck;
    if (IS_MONSTER(combat.attacker_index)) {
        roll = random_byte();
        if (limit < (roll & 7))
            return true;
        if (roll & SIGN_BIT)
            return false;
    }
    luck--;
    if (luck & SIGN_BIT)
        return false;
    hero->luck = luck;
    hero->luck_max = luck;
    if (luck != 0) {
        msg_luck_save.name_word = name_word;
        msg_luck_save.dodge_word = (random_byte() & 3) + WORD_FIRST_DODGE;
        print_message_line((uint8_t *)&msg_luck_save);
    } else
        print_message_line((uint8_t *)&msg_out_of_luck);
    return false;
}

/* Result: the segment left in ES, see effect_segment in runes.c */
static Segment damage_hero(void)
{
    uint8_t index = combat.target_index;
    HeroRecord *hero = &heroes[index];

    play_sound_effect(SFX_HERO_HURT);
    text_colour = COLOUR_HERO_HURT;
    if ((hero->misc_flags & MISC_INVULNERABLE) && IS_MONSTER(combat.attacker_index))
        return SEG_DATA;
    if (hero->hp < (uint16_t)(combat.damage * 3) && save_by_luck(hero, index * 2 + HERO_NAME_WORD))
        return SEG_DATA;
    damage_popups[index].damage = combat.damage;
    damage_popups[index].timer = POPUP_FRAMES;
    hero->hp -= combat.damage;
    update_health_column(hero);
    if (hero->hp & SIGN_BIT_WORD) {
        kill_hero(index, hero);
        draw_status_strip();
        recompute_party_stats();
        if (status_icons_shown())
            return SEG_BACK_BUFFER;
    }
    return work_buffer_segment;
}

/* Does draw_status_strip draw a picture? If so it leaves the back buffer in ES */
bool8 status_icons_shown(void)
{
    return active_song != SONG_NONE || (get_active_hero()->flags & (ACTOR_REGENERATION | ACTOR_ANTIMAGE));
}

/* 4562 Applies combat.damage to combat.target_index: hp, experience, death and the message.
   Result: the segment that the original leaves in ES, `segment` if it does not change it (see effect_segment in runes.c) */
Segment apply_damage_segment(Segment segment)
{
    uint8_t old_row = message_ring_write;
    Monster *monster;

    if (combat.damage == 0)
        return segment;
    text_background_colour = 0;
    text_colour = COLOUR_MONSTER_HURT;
    if (!IS_MONSTER(combat.target_index))
        return damage_hero();
    monster = figure_pointers[combat.target_index];
    damage_monster();
    /* the message line or the floor under a dead monster was drawn into the work buffer */
    if (message_ring_write != old_row || figure_pointers[combat.target_index] != monster)
        return work_buffer_segment;
    return SEG_DATA;
}

void apply_damage(void)
{
    apply_damage_segment(SEG_DATA);
}

/* 47b9 Death of a hero: he leaves a corpse, another living hero becomes the active one; without one the game is over in 20 frames */
void kill_hero(uint8_t hero_index, HeroRecord *hero)
{
    Cell cell;
    int16_t i;

    dead_heroes_mask |= bit_masks_byte[hero_index];
    cell = hero->cell;
    hero->cell.x |= NOT_THERE;
    hero->cell.y |= NOT_THERE;
    hero->flags &= ACTOR_REGENERATION;
    hero->order.action_mode = 0;
    hero->hp = 0;
    hero->delay = DELAY_FROZEN;
    if (hero->hero_class == CLASS_TROUBADOUR)
        active_song = SONG_NONE;
    for (i = 0; hero_index == selected_hero && i < HERO_COUNT; i++)
        if (!(heroes[i].cell.y & NOT_THERE)) {
            set_active_hero_redraw(i);
            drop_item_and_redraw_tile(cell, hero_index + CORPSE_FIRST);
            return;
        }
    if (hero_index == selected_hero)
        game_over_countdown = GAME_OVER_FRAMES;
    redraw_party_panel();
    drop_item_and_redraw_tile(cell, hero_index + CORPSE_FIRST);
}

/* 481c Someone died on a cell: stain on the floor, the cell is free again, the item (ff none) falls down. No gold on exit tiles */
void drop_item_and_redraw_tile(Cell cell, Item item)
{
    uint8_t index = CELL_INDEX(cell), cell_xy = PACKED_XY(cell), tile = room_tiles[index];

    if (tile >= TILE_STAINABLE && tile < TILE_STAINABLE_END)
        room_tiles[index] |= 1;
    occupancy_map[index] = tile_to_occupancy(tile);
    if (item != ITEM_NO_ITEM && (tile >= TILE_FIRST_FLOOR || item != ITEM_GOLD))
        floor_add_item(cell_xy, item, 1);
    draw_floor_cell(cell.y, cell.x);
    add_tile_effect(cell_xy, EFFECT_DEATH_PUFF);
    draw_floor_items();
}

/* 487d The numbers of the last damage over the portraits */
void draw_damage_popups(void)
{
    int16_t i;
    int16_t timer, x;
    uint16_t damage;
    DecimalDigits digits;

    for (i = HERO_INDEX_LAST; i >= 0; i--) {
        damage = damage_popups[i].damage;
        if (damage == 0)
            continue;
        timer = damage_popups[i].timer--;
        if (damage_popups[i].timer < 0)
            damage_popups[i].damage = 0;
        popup_text_buffer[0] = popup_text_buffer[1] = damage_popup_colours[timer];      /* used as colour map first */
        set_colour_map((ColourMap far *)popup_text_buffer);
        if (damage >= POPUP_LIMIT)
            damage = POPUP_MAX;
        x = damage_popup_positions[i].x;
        if (damage < DECIMAL_BASE * DECIMAL_BASE)
            x += 4;
        if (damage < DECIMAL_BASE)
            x += 4;
        digits = number_to_digits(damage);
        popup_text_buffer[0] = digits.hundreds;
        popup_text_buffer[1] = digits.tens;
        popup_text_buffer[2] = digits.units;
        popup_text_buffer[3] = MSG_END;
        while (popup_text_buffer[0] == '0') {           /* no leading zeros */
            popup_text_buffer[0] = popup_text_buffer[1];
            popup_text_buffer[1] = popup_text_buffer[2];
            popup_text_buffer[2] = MSG_END;
        }
        print_big_text(damage_popup_positions[i].y, x, popup_text_buffer);
    }
}

/* 4901 Adds a line to the ring of 3 message lines below the picture of the work screen; lost if the ring is full */
void print_message_line(uint8_t *message)
{
    uint8_t pending = message_rows_pending, row;

    if (pending == 0)
        message_timer = MESSAGE_FRAMES;
    pending += MESSAGE_ROW_HEIGHT;
    if (pending != MESSAGE_ROWS_FULL && pending >= MESSAGE_RING_LAST)
        return;
    message_rows_pending = pending;
    if (pending >= MESSAGE_RING_LAST) {                 /* the first line scrolls out at once */
        message_timer = 0;
        message_ring_top += MESSAGE_ROW_HEIGHT;
        if (message_ring_top >= MESSAGE_RING_LAST)
            message_ring_top -= MESSAGE_RING_ROWS;
    }
    row = message_ring_write;
    message_ring_write = row + MESSAGE_ROW_HEIGHT;
    if (message_ring_write == MESSAGE_RING_ROWS)
        message_ring_write = 0;
    draw_target_segment = work_buffer_segment;
    print_message(MESSAGE_LAST_COLUMN, message, (uint8_t)(row + MESSAGE_PANEL_ROW) * SCREEN_ROW_BYTES);
    draw_target_segment = SEG_BACK_BUFFER;
    message_timer |= SIGN_BIT;                              /* text changed */
}
