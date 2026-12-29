/* LEGGO: creation of the monsters of a room: groups near the entrance, the two leaders of a field battle,
   the bosses with their guards, upgrades, sprites and loot. */
#include "leg.h"
#include "cell.h"

#define CAPTAIN_FLAGS (MONSTER_ERRATIC | MONSTER_ANTIMAGE | MONSTER_PHANTOM)
#define MAGE_FLAGS (MONSTER_ERRATIC | MONSTER_ANTIMAGE | MONSTER_CASTER)
#define FIRST_BOSS_GUARD 3                  /* boss table entries 3 and 4 come with boss 2 and enter later */
#define FILE_UGLY_TEETH 2                   /* monsters of picture file 2 carry the bag of ugly teeth */

/* 4c3f A new monster with its stats in the first free slot; full = all 8 are used */
NewMonster alloc_monster(void)
{
    NewMonster result;
    int16_t i;

    result.monster = NO_ADDRESS(Monster);
    result.full = true;
    for (i = 0; i < MONSTER_SLOTS; i++)
        if (IS_FREE_SLOT(monster_actors[i])) {
            result.monster = (Monster *)alloc_node16();
            monster_actors[i] = result.monster;
            result.monster->stats = (MonsterStats *)alloc_node16();
            result.monster->flags = MONSTER_PLAIN;
            result.full = false;
            break;
        }
    return result;
}

/* Number of monsters - 1 of a group, drawn from the room's random numbers: 3-8, low rolls give 3 (dungeon 0) or 2-3; field battle 2 */
static int16_t roll_group_size(uint16_t room_hash)
{
    int16_t last;
    uint8_t random;
    uint8_t seed = LOW(room_hash);

    do
        random = seeded_random_byte();
    while (!(--room_hash & SIGN_BIT_WORD));
    if (field_battle_flag == FIELD_NEW)
        return 1;
    last = (int16_t)(seed & 7) - (random & 7);
    if (last < 2) {
        last = 2;
        if (dungeon_index != 0)
            last = (seeded_random_byte() & 1) + 1;
    }
    return last;
}

/* 4c72 Puts a group into the room: the first two on the cells 7 steps from the entrance (first and last of the wave), the others beside them */
void place_monster_group(void)
{
    FloodResult flood;
    NewMonster new_monster;
    Cell none, first, second, *cell;
    int16_t left;
    uint16_t hash;

    hash = seed_room_random();
    if ((field_battle_flag & FIELD_POPULATED) && field_battle_flag != FIELD_NEW) {
        do                                  /* the random numbers are drawn all the same */
            seeded_random_byte();
        while (!(--hash & SIGN_BIT_WORD));
        return;
    }
    left = roll_group_size(hash);
    none.x = none.y = LOW(CELL_NONE);
    heroes[0].flags |= ACTOR_TELEPORT;      /* locked doors block the search */
    flood = flood_from_cell(room_entry_cell, none, MONSTER_GROUP_WAVES, 0, (Actor *)&heroes[0]);
    heroes[0].flags &= ~ACTOR_TELEPORT;
    if (flood.status != PATH_NONE)
        return;
    new_monster = alloc_monster();
    if (new_monster.full)
        return;
    first = flood.wave[0];
    new_monster.monster->cell = first;
    if (--left < 0)
        return;
    second = flood.wave[1];
    if (!(second.x & NOT_THERE)) {
        second = flood.wave_end[-1];
        new_monster = alloc_monster();
        if (new_monster.full)
            return;
        new_monster.monster->cell = second;
        if (--left < 0)
            return;
    }
    flood = flood_from_cell(first, second, 0, 0, (Actor *)new_monster.monster);
    if (flood.status != PATH_NONE)
        return;
    for (cell = flood.wave; left >= 0 && !(cell->x & NOT_THERE); cell++, left--) {
        new_monster = alloc_monster();
        if (new_monster.full)
            return;
        new_monster.monster->cell = *cell;
    }
}

/* 4d15 A free exit cell (not one to another level) on a random side of the room, but not the side where the party came in */
ExitCell pick_random_exit_cell(void)
{
    ExitCell result;
    uint16_t entry_side;
    int16_t sides, tries, scan;
    uint8_t tile;

    if (room_entry_cell.y == 0)
        entry_side = SIDE_NORTH;
    else if (room_entry_cell.x == ROOM_LAST)
        entry_side = SIDE_EAST;
    else if (room_entry_cell.y == ROOM_LAST)
        entry_side = SIDE_SOUTH;
    else if (room_entry_cell.x == 0)
        entry_side = SIDE_WEST;
    else
        entry_side = random_byte() & 3;
    result.side = random_byte() & 3;
    for (sides = 4; sides != 0; sides--) {
        if (result.side != entry_side) {
            result.cell.x = result.cell.y = exit_side_fixed_coord[result.side];
            scan = random_byte() & EXIT_SCAN_MASK;
            if (scan >= ROOM_SIZE)
                scan -= 6;
            for (tries = ROOM_SIZE; tries != 0; tries--) {
                if (result.side & 1)        /* east and west */
                    result.cell.y = exit_side_scan_order[scan];
                else
                    result.cell.x = exit_side_scan_order[scan];
                tile = TILE_AT(result.cell);
                if (occupancy_map[(uint8_t)CELL_INDEX(result.cell)] == OCC_EXIT && tile != 0 && tile < TILE_LEVEL_EXIT) {
                    result.found = true;
                    return result;
                }
                if (--scan < 0)
                    scan = ROOM_LAST;
            }
        }
        result.side = (result.side + 1) & 3;
    }
    result.found = false;
    return result;
}

/* 4da2 Points for the upgrades of the monsters of a room */
uint8_t calc_monster_upgrade_points(void)
{
    uint8_t points = calc_party_level().monster_level + LOW(dungeon_level) + 2;

    points += seeded_random_byte() & 7;
    points += seeded_random_byte() & 7;
    return points;
}

/* 4dbf Gives a monster an item out of the categories of a list; the farther the quest, the dearer */
void give_monster_loot(uint8_t *category_list, MonsterStats *stats)
{
    uint16_t tier = (quest_stage & QUEST_STAGE_MASK) + 1;
    PickedItem picked;

    if (tier > LOOT_TIER_MAX)
        tier = LOOT_TIER_MAX;
    picked = pick_item_by_price_tier(tier, category_list);
    stats->carried_item = picked.none ? ITEM_NO_ITEM : picked.item;
}

/* One of the two leaders of a field battle */
static void make_battle_leader(Monster *monster, MonsterFlags flags, uint8_t levels, uint8_t *loot)
{
    MonsterStats *stats = monster->stats;

    monster->flags = flags;
    stats->level += levels;
    stats->hp += BATTLE_LEADER_HP;
    stats->hp_max = stats->hp;
    give_monster_loot(loot, stats);
}

/* 4dde Monsters of a room entered for the first time: captain and mage in a field battle, nobody in random rooms and corridors,
   a boss if a trigger asked for him, else a group with upgrades */
void populate_room_monsters(void)
{
    int16_t i;

    if (field_battle_flag & FIELD_POPULATED) {
        if (field_battle_flag != FIELD_NEW)
            return;
        place_monster_group();
        field_battle_flag &= FIELD_POPULATED;
        init_room_monsters();
        if (IS_FREE_SLOT(monster_actors[0]))
            return;
        make_battle_leader(monster_actors[0], CAPTAIN_FLAGS, BATTLE_CAPTAIN_LEVELS, captain_loot_list);
        if (!IS_FREE_SLOT(monster_actors[1]))
            make_battle_leader(monster_actors[1], MAGE_FLAGS, BATTLE_MAGE_LEVELS, mage_loot_list);
    } else {
        if (current_room_id & ROOM_GENERATED)
            return;
        if (room_state_flags & ROOM_BOSS_REQUESTED) {
            create_boss_encounter();
            return;
        }
        place_monster_group();
        init_room_monsters();
        distribute_monster_upgrades(calc_monster_upgrade_points());
    }
    for (i = 0; i < MONSTER_SLOTS; i++)
        if (!IS_FREE_SLOT(monster_actors[i]) && !(monster_actors[i]->flags & MONSTER_FOLLOWER))
            set_monster_rank_sprite(monster_actors[i]);
}

/* 4e7e Looks of a monster. Rank 3 for casters, else 0-2 by how far its level is above that of the dungeon level; some levels
   have pictures for the lower ranks only */
void set_monster_rank_sprite(Monster *monster)
{
    MonsterStats *stats = monster->stats;
    uint8_t level_code = (uint8_t)(dungeon_index << 4 | dungeon_level);
    uint8_t usual = LOW(dungeon_level) + monster_level, level = stats->level, rank = 0, file;

    if (monster->flags & MONSTER_CASTER)
        rank = 3;
    else {
        if (!(field_battle_flag & FIELD_POPULATED))
            level++;
        if (level_code != LEVEL_WEAK_MONSTERS && level >= usual && (uint8_t)(level - usual) >= 2) {
            rank = 1;
            if (level_code != LEVEL_RANK1_A && level_code != LEVEL_RANK1_B && (uint8_t)(level - usual) >= 5)
                rank = 2;
        }
    }
    stats->sprite_bank = rank;
    file = monster_sprite_files[rank];
    if (file == FILE_UGLY_TEETH)
        stats->carried_item = ITEM_BAG_OF_UGLY_TEETH;
    stats->colour_map = file * 8 + (seeded_random_byte() & 7);
}

/* 4ef6 The boss of the dungeon takes the place of all monsters: 0 in dungeon 2, 1 in dungeon 5, else 2 with two guards */
void create_boss_encounter(void)
{
    uint16_t boss = 2, hp;
    uint8_t level;

    room_state_flags &= ~(ROOM_UNTOUCHED | ROOM_BOSS_REQUESTED);
    dismiss_all_monsters();
    if (dungeon_index == 2)
        boss = 0;
    else if (dungeon_index == 5)
        boss = 1;
    hp = BOSS_HP << boss;
    level = calc_party_level().monster_level * 4;
    create_boss_monster(boss, hp, level);
    if (boss == 2) {
        create_boss_monster(FIRST_BOSS_GUARD, hp, level);
        create_boss_monster(FIRST_BOSS_GUARD + 1, hp, level);
    }
}

/* 4f2d A boss or guard out of the boss tables. type_flags = 0: cannot be paralysed */
void create_boss_monster(uint16_t boss_index, uint16_t hp, uint8_t level)
{
    Monster *monster = alloc_monster().monster;
    MonsterStats *stats = monster->stats;

    stats->type_flags = 0;
    stats->hp = hp;
    stats->hp_max = hp;
    stats->level = level;
    stats->sprite_bank = boss_ranks[boss_index];
    stats->carried_item = boss_drops[boss_index];
    stats->colour_map = boss_sprites[boss_index];
    monster->flags = boss_flags[boss_index];
    monster->facing = FACE_SOUTH;
    monster->action = ACTION_IDLE;
    monster->path_steps_left = PATH_STEPS_NONE;
    monster->sprite_frame = BOSS_FRAME;
    monster->cell.x = boss_positions[boss_index] >> 4;
    monster->cell.y = boss_positions[boss_index] & CELL_LOW_NIBBLE;
    if (boss_index >= FIRST_BOSS_GUARD)
        monster->cell.x |= NOT_THERE;
    monster->target.x = monster->target.y = LOW(CELL_NONE);
    monster->delay = boss_delays[boss_index];
}

/* One round of random flags for all new monsters, a point for each hit. Returns the points left, negative = none */
static uint8_t roll_monster_flags(MonsterFlags *flags, uint8_t mask, uint8_t points)
{
    Monster *monster;
    MonsterFlags flag;
    int16_t i;

    for (i = 0; i < MONSTER_SLOTS && !(points & SIGN_BIT); i++) {
        monster = monster_actors[i];
        if (IS_FREE_SLOT(monster) || (monster->flags & MONSTER_FOLLOWER))
            continue;
        flag = flags[seeded_random_byte() & mask];
        if (flag != 0) {
            monster->flags |= flag;
            points--;
        }
    }
    return points;
}

/* 4f98 Spends the points on flags (two rounds) and then on better stats, round after round until none is left */
void distribute_monster_upgrades(uint8_t points)
{
    Monster *monster;
    bool8 anyone;
    int16_t i;

    points = roll_monster_flags(monster_flags_first, 7, points);
    points = roll_monster_flags(monster_flags_second, FLAG_CHOICES - 1, points);
    do {
        anyone = false;
        for (i = 0; i < MONSTER_SLOTS; i++) {
            if (points & SIGN_BIT)
                return;
            monster = monster_actors[i];
            if (IS_FREE_SLOT(monster) || (monster->flags & MONSTER_FOLLOWER))
                continue;
            points = (uint8_t)upgrade_monster_stat(points, monster);
            anyone = true;
        }
    } while (anyone);
}
