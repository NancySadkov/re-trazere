/* Monster set-up: upgrades, start values of new monsters, monsters that follow into the next room, */
/* and the loot of containers. */
#include "leg.h"
#include "cell.h"

#define CELL_WORD(cell) (*(uint16_t *)&(cell))  /* a cell of the main data segment as one word */
#define SPELL_NODES 16

/* 5025 Rolls one of 16: 7/16 nothing, else a hp, level or speed upgrade for one point. Returns the points left */
int16_t upgrade_monster_stat(int16_t points, Monster *monster)
{
    uint8_t choice = monster_upgrade_choice[seeded_random_byte() & FLAG_CHOICES - 1];

    if (choice & SIGN_BIT)
        return points;
    switch (monster_upgrade_handlers[choice / sizeof(handler)]) {
    case H_UPGRADE_ADD_HP:    upgrade_add_hp(monster->stats); break;
    case H_UPGRADE_ADD_LEVEL: upgrade_add_level(monster->stats); break;
    case H_UPGRADE_ADD_SPEED: upgrade_add_speed(monster->stats); break;
    }
    return points - 1;
}

/* 5043 */
void upgrade_add_hp(MonsterStats *stats)
{
    stats->hp += UPGRADE_HP;
    stats->hp_max += UPGRADE_HP;
}

/* 504b */
void upgrade_add_level(MonsterStats *stats)
{
    stats->level++;
    stats->hp += UPGRADE_LEVEL_HP;
    stats->hp_max += UPGRADE_LEVEL_HP;
}

/* 5056 */
void upgrade_add_speed(MonsterStats *stats)
{
    stats->speed += UPGRADE_SPEED;
}

/* 505b init_monster for every monster that did not come along from the previous room */
void init_room_monsters(void)
{
    Monster *monster;
    int16_t slot;

    for (slot = 0; slot < MONSTER_SLOTS; slot++) {
        monster = monster_actors[slot];
        if (!IS_FREE_SLOT(monster) && !(monster->flags & MONSTER_FOLLOWER))
            init_monster(monster);
    }
}

/* 5077 Random facing and delay, no flags; level, speed and hp from the dungeon level and the party's monster level */
void init_monster(Monster *monster)
{
    MonsterStats *stats;
    uint8_t level, hp_factor;
    uint8_t facing = random_byte() & 3;

    monster->facing = facing;
    monster->sprite_frame = facing;
    monster->delay = facing;
    monster->action = ACTION_IDLE;
    monster->path_steps_left = PATH_STEPS_NONE;
    CELL_WORD(monster->target) = CELL_NONE;
    monster->flags = MONSTER_PLAIN;

    stats = monster->stats;
    level = (uint8_t)(dungeon_level + monster_level);
    stats->speed = level / 2 + MONSTER_SPEED_BASE;
    stats->level = level;
    if (level >= HP_FACTOR_LEVEL)
        hp_factor = HP_FACTOR_LEVEL_25;
    else if (level >= HP_TABLE_LEVELS)
        hp_factor = HP_FACTOR_LEVEL_16;
    else
        hp_factor = monster_hp_per_level[level];
    stats->hp = stats->hp_max = (uint16_t)hp_factor * level + MONSTER_HP_BASE;
}

/* A monster of the battlefield stays behind: its slot is freed and its worth goes back into the reserve */
static void return_to_reserve(int16_t slot, uint8_t points)
{
    Monster *monster = monster_actors[slot];
    MonsterStats *stats = monster->stats;

    monster_reserve += points;
    free_node16((SpellNode *)monster);
    free_node16((SpellNode *)stats);
    monster_actors[slot] = NO_ADDRESS(Monster);
}

/* 50ce The party changes the room. Dungeon: all monsters follow, or all are dismissed if the previous room was untouched.
   Battlefield: rank 0 stays behind, rank 2 and the mage in slot 1 follow, of the others every second one */
void carry_monsters_to_next_room(void)
{
    HeroRecord *leader = get_active_hero();
    FollowerStart next;
    Monster *monster;
    Cell cell;
    int16_t slot;
    uint8_t rank;

    next.leader_facing = leader->facing;
    next.next_delay = FOLLOWER_FIRST_DELAY;
    cell = room_entry_cell;
    cell.x |= NOT_THERE;                                /* still outside */

    if (!(field_battle_flag & FIELD_POPULATED) && (room_state_flags & ROOM_PREVIOUS_UNTOUCHED)) {
        dismiss_all_monsters();
        return;
    }
    for (slot = 0; slot < MONSTER_SLOTS; slot++) {
        monster = monster_actors[slot];
        if (IS_FREE_SLOT(monster))
            continue;
        monster->stats->prey = NO_PREY;
        if (field_battle_flag & FIELD_POPULATED) {
            rank = monster->stats->sprite_bank;
            if (rank == 0) {
                return_to_reserve(slot, RESERVE_PER_LOST_PLAIN);
                continue;
            }
            if (rank != 2 && !(rank == 3 && slot == 1) && (random_byte() & SIGN_BIT)) {
                return_to_reserve(slot, RESERVE_PER_LOST_RANKED);
                continue;
            }
        }
        next = make_monster_follower(cell, next.leader_facing, next.next_delay, monster);
    }
}

/* 5144 Frees every monster; each adds its level above the normal one + 1 to the reserve */
void dismiss_all_monsters(void)
{
    uint8_t normal_level = (uint8_t)(dungeon_level + monster_level);
    Monster *monster;
    MonsterStats *stats;
    int16_t slot;
    uint8_t level;

    for (slot = 0; slot < MONSTER_SLOTS; slot++) {
        monster = monster_actors[slot];
        if (IS_FREE_SLOT(monster))
            continue;
        monster_actors[slot] = NO_ADDRESS(Monster);
        stats = monster->stats;
        level = stats->level;
        free_node16((SpellNode *)stats);
        free_node16((SpellNode *)monster);
        monster_reserve += (uint8_t)(level - normal_level) + 1;
    }
}

/* 5199 Queues a monster outside the entry, on its way to the middle of the room. Returns the delay of the next one */
FollowerStart make_monster_follower(Cell cell, Facing leader_facing, uint8_t delay, Monster *monster)
{
    FollowerStart next;

    monster->facing = leader_facing;
    monster->sprite_frame = leader_facing;
    monster->action = ACTION_IDLE;
    monster->cell = cell;
    CELL_WORD(monster->target) = CELL_MIDDLE;
    monster->path_steps_left = PATH_STEPS_NONE;
    monster->delay = delay;
    monster->flags &= MONSTER_HASTE | MONSTER_CASTER | MONSTER_PHANTOM | MONSTER_ANTIMAGE | MONSTER_ERRATIC;
    monster->flags |= MONSTER_FOLLOWER;
    room_state_flags |= ROOM_PARTY_RETREATING;
    room_state_flags &= (uint8_t)~ROOM_UNTOUCHED;
    next.next_delay = delay + FOLLOWER_DELAY_STEP;
    next.leader_facing = leader_facing;
    return next;
}

static void free_spell_nodes(NEAR_PTR(SpellProgram) *nodes)
{
    SpellProgram *node;
    int16_t i;

    for (i = 0; i < SPELL_NODES; i++) {
        node = nodes[i];
        if (node != NO_ADDRESS(SpellProgram)) {
            nodes[i] = NO_ADDRESS(SpellProgram);
            free_node16((SpellNode *)node);
        }
    }
}

/* 51c7 Removes all missiles */
void clear_missile_spells(void)
{
    missile_count = COUNT_NONE;
    free_spell_nodes(missile_spell_nodes);
}

/* 51d2 Removes all lasting area spells */
void clear_area_spells(void)
{
    continuous_spell_count = COUNT_NONE;
    free_spell_nodes(continuous_spell_nodes);
}

/* 51f2 Every second container gets one item. Its price tier is the chapter of the story or lower, 1 in 32 is one higher */
void place_container_loot(void)
{
    RoomObject *fixture = room_fixtures;
    PickedItem picked;
    uint16_t left, tier, lower_tier;
    uint8_t cell_xy, loot_class;

    for (left = fixture_count + 1; left != 0; left--, fixture++) {
        if ((uint8_t)random_below_six() >= 3)
            continue;
        cell_xy = fixture->cell_xy;
        loot_class = object_frames[fixture->gfx_other & GFX_TYPE_MASK].flags & FRAME_LOOT_MASK;
        if (loot_class == 0)
            continue;
        tier = quest_stage & QUEST_STAGE_MASK;
        if ((random_byte() & ONE_IN_32_MASK) == ONE_IN_32_MASK)
            tier++;
        else {
            lower_tier = random_below((uint8_t)(tier * 2));
            if (lower_tier < tier)
                tier = lower_tier;
        }
        picked = pick_item_by_price_tier(tier, loot_class_lists[loot_class - 1]);
        if (!picked.none)
            floor_add_item(cell_xy, picked.item, picked.count);
    }
}

/* 5260 Picks one item of the categories in the list (ends with bit7) whose price fits the tier. Items of three
   categories (bags of reagents, scrolls, item 9dh on) are also taken at any price with a chance of 28h/100h */
PickedItem pick_item_by_price_tier(uint16_t tier, uint8_t *category_list)
{
    uint16_t price_max = shop_price_caps[tier];
    uint16_t price_min = (&loot_price_tiers)[tier];
    uint16_t *candidates = &draw_list_count;            /* the draw list is free at this time */
    uint16_t *end = candidates;
    ItemCategoryRange *range;
    PickedItem picked;
    uint16_t item, left;
    bool8 any_price;

    while (!(*category_list & SIGN_BIT)) {
        range = &item_category_ranges[*category_list++];
        item = range->first_item;
        any_price = item == CATEGORY_FIRST_SCROLL || item == CATEGORY_FIRST_ITEM_9D || item == CATEGORY_FIRST_BAG;
        for (left = range->last_index + 1; left != 0; left--, item++)
            if ((any_price && random_byte() < RARE_ITEM_CHANCE)
                || (item_prices[item] <= price_max && item_prices[item] >= price_min))
                *end++ = item * 2;
    }
    picked.none = end == candidates;
    if (picked.none) {
        picked.item = 0;
        picked.count = LOW(COUNT_NONE);
    } else {
        picked.item = candidates[random_below((uint8_t)(end - candidates))] / 2;
        picked.count = 1;
    }
    return picked;
}
