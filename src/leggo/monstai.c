/* Monsters: choice of prey and target, spells, blinking, reinforcements.
   Walking and fighting are the same for heroes and monsters: see actors.c. */
#include "leg.h"
#include "cell.h"

/* 297a Nearest hero that is in the room and not hidden */
NearestHero find_nearest_visible_hero(Monster *monster)
{
    NearestHero nearest;
    uint16_t best_distance = COUNT_NONE, distance;
    HeroRecord *hero = heroes;
    int16_t i;

    nearest.hero_index = 0;
    nearest.none = true;
    if (!ON_MAP(monster->cell)) return nearest;
    nearest.hero_index = BYTE_MAX ^ HERO_INDEX_LAST;
    for (i = 0; i < HERO_COUNT; i++, hero++) {
        if (hero->flags & ACTOR_HIDDEN || !ON_MAP(hero->cell)) continue;
        distance = manhattan_distance(monster->cell, hero->cell).distance;
        if (distance < best_distance) {
            best_distance = distance;
            nearest.hero_index = i;
            nearest.none = false;
        }
    }
    return nearest;
}

/* 29ad Sends the actor to the nearest monster that is not enthralled, or to the middle of the room if that one stands in an exit.
   Returns 1 if there is none */
bool8 target_nearest_enemy_monster(Actor *actor)
{
    NearestMonster nearest;
    Cell goal;

    nearest = find_nearest_uncharmed_monster(actor->cell);
    if (nearest.none) return true;
    actor->path_steps_left = PATH_NOT_PLANNED;
    goal = nearest.monster->cell;
    if (TILE_AT(goal) < TILE_FIRST_FLOOR) goal.x = goal.y = 4;
    actor->target = goal;
    return false;
}

/* 29d8 The monster on own_cell itself is not counted */
NearestMonster find_nearest_uncharmed_monster(Cell own_cell)
{
    NearestMonster nearest;
    Monster *monster;
    uint8_t distance;
    int16_t i;

    nearest.monster = 0;
    nearest.distance = BYTE_MAX;
    for (i = 0; i < MONSTER_SLOTS; i++) {
        monster = monster_actors[i];
        if (IS_FREE_SLOT(monster) || monster->flags & MONSTER_ENTHRALLED || (monster->cell.x | monster->cell.y) & NOT_THERE) continue;
        distance = manhattan_distance(own_cell, monster->cell).distance;
        if (distance != 0 && distance < nearest.distance) {
            nearest.distance = distance;
            nearest.monster = monster;
        }
    }
    nearest.none = nearest.distance >= SIGN_BIT;
    return nearest;
}

/* 2a10 Columns plus rows; signs: bit 0 = to lies further north, bit 1 = further west */
CellDistance manhattan_distance(Cell from, Cell to)
{
    CellDistance result;

    result.signs = 0;
    result.rows = to.y - from.y;
    if (to.y < from.y) {
        result.rows = from.y - to.y;
        result.signs |= 1;
    }
    result.columns = to.x - from.x;
    if (to.x < from.x) {
        result.columns = from.x - to.x;
        result.signs |= 2;
    }
    result.distance = result.rows + result.columns;
    return result;
}

static void set_random_target(Monster *monster)
{
    uint8_t y = random_byte(), x = random_byte();

    monster->target.x = (x & LOW(RANDOM_CELL_MASK)) + LOW(RANDOM_CELL_BASE);
    monster->target.y = (y & HIGH(RANDOM_CELL_MASK)) + HIGH(RANDOM_CELL_BASE);
}

/* Follows the prey; a hidden hero is lost sooner or later, a hero that left the room at once */
static void chase_prey(Monster *monster)
{
    HeroRecord *hero = get_hero_by_index(monster->stats->prey);

    if (hero->flags & ACTOR_HIDDEN && (random_byte() & ONE_IN_16_MASK) != 0) {
        if (random_byte() < LOSE_HIDDEN_PREY_MIN) {
            set_random_target(monster);
            return;
        }
    } else if (ON_MAP(hero->cell)) {
        monster->target = hero->cell;
        return;
    }
    monster->stats->prey |= PREY_NONE;
    monster->path_steps_left = PATH_NOT_PLANNED;
    set_random_target(monster);
}

/* For a monster without a path. Returns 0 if it found nobody and does not move in this frame */
static bool8 choose_target(Monster *monster)
{
    NearestHero nearest;

    if (monster->stats->prey & PREY_NONE) {
        if (random_byte() < NEW_PREY_MIN || room_state_flags & ROOM_UNTOUCHED) {
            set_random_target(monster);
            return true;
        }
        if (monster->flags & MONSTER_ENTHRALLED) {
            if (!target_nearest_enemy_monster((Actor *)monster)) return true;
            monster->flags &= ~MONSTER_ENTHRALLED;
        }
        nearest.none = true;
        if (monster->flags & MONSTER_ERRATIC) {
            nearest.hero_index = random_byte() & 3;
            nearest.none = !ON_MAP(heroes[nearest.hero_index].cell);
        }
        if (nearest.none) nearest = find_nearest_visible_hero(monster);
        if (nearest.none) {
            monster->flags |= MONSTER_ERRATIC;
            return false;
        }
        monster->stats->prey = nearest.hero_index;
    }
    chase_prey(monster);
    return true;
}

/* Decisions of a monster that is ready to act: spell, blink, target. Returns 0 if it does not move in this frame */
static bool8 plan_monster_action(Monster *monster)
{
    int16_t skips;

    monster->stats->paralysing_hero = NO_PREY;
    if (!(room_state_flags & ROOM_UNTOUCHED)) {
        if (!ON_MAP(monster->cell)) return true;
        if (monster->flags & MONSTER_CASTER && seeded_random_byte() >= MONSTER_CAST_LEVEL) {
            for (skips = random_below_six() + 2; skips; skips--) seeded_random_byte();
            monster_cast_spell(monster);
        }
    }
    if (monster->flags & MONSTER_PHANTOM && (random_byte() & ONE_IN_32_MASK) == 0) {
        monster->flags |= MONSTER_TELEPORT;
        monster->delay |= BLINK_DELAY;
        monster->path_steps_left = PATH_NOT_PLANNED;
        monster->sprite_frame = monster->facing;
        monster->action = ACTION_IDLE;
    }
    if (monster->flags & MONSTER_TELEPORT && !(monster->path_steps_left & SIGN_BIT) && ON_MAP(monster->target))
        monster_teleport_along_path(monster->target, LOW(DATA_OFFSET(monster->stats)), monster);     /* the axis order is a leftover in BX */
    if (!(monster->path_steps_left & SIGN_BIT)) return true;
    return choose_target(monster);
}

/* 2ac4 */
void update_all_monsters(void)
{
    Monster *monster;
    int16_t i;

    current_actor_index = ACTOR_FIRST_MONSTER;
    for (i = 0; i < MONSTER_SLOTS; i++) {
        monster = monster_actors[i];
        if (!IS_FREE_SLOT(monster) && (monster->delay != 0 || plan_monster_action(monster))) update_actor((Actor *)monster);
        current_actor_index++;
    }
}

/* Random effect rune as the end of the spell, sometimes with Dispell in front. The Guild cellar has no Disrupt */
static void add_effect_runes(Rune *rune)
{
    Rune effect;

    if (seeded_random_byte() >= PREFIX_DISPELL_MIN) *rune++ = RUNE_DISPELL;
    effect = monster_effect_runes[seeded_random_byte() & FLAG_CHOICES - 1];
    if (effect == RUNE_DISRUPT && dungeon_index == DUNGEON_GUILD_CELLAR) effect = RUNE_TELEPORT;
    *rune = effect;
}

/* Missile with one or two random runes, against the target. Runes beyond monster_first_runes come from monster_effect_runes */
static void build_attack_spell(void)
{
    Rune rune;

    rune = monster_first_runes[random_byte() & FIRST_RUNE_MASK];
    if (rune == RUNE_DISRUPT && dungeon_index == DUNGEON_GUILD_CELLAR) rune = RUNE_SPEED;
    spell_scratch[1] = rune;
    if (rune < RUNE_DAMAGE) add_effect_runes(spell_scratch + 2);
    else {
        rune = monster_first_runes[seeded_random_byte() & FIRST_RUNE_MASK];
        if (rune < RUNE_DAMAGE) {
            spell_scratch[2] = rune;
            add_effect_runes(spell_scratch + 3);
        }
    }
}

/* Second part of the spells for a fellow monster and against a continuous spell */
static void add_surround_missile(void)
{
    spell_scratch[2] = RUNE_SURROUND;
    spell_scratch[3] = RUNE_MISSILE;
    add_effect_runes(spell_scratch + 4);
}

/* Copies one of the 8 prepared spells */
static void copy_combo_spell(void)
{
    uint8_t random = seeded_random_byte() + frame_counter;
    Rune *spell = monster_combo_spells + (random >> 6 & 3 | random << 2 & COMBO_SPELL_CHOICES) * SPELL_RUNES_MAX;
    int16_t i;

    for (i = SPELL_RUNES_LAST; i >= 0; i--) spell_scratch[i] = spell[i];
}

/* 2c0a From task 2 on: 1 in 6 each a prepared spell (from task 6 on), a good spell for the nearest monster, Dispell on a
   continuous spell. Otherwise an attack */
void monster_cast_spell(Monster *monster)
{
    NearestMonster nearest;
    TargetDirection aim;
    Cell to;
    uint8_t stage = quest_stage & QUEST_STAGE_MASK, choice = BYTE_MAX, xy;
    int16_t i;

    if (monster->delay >= CAST_DELAY_LIMIT) return;
    for (i = 2; i < SPELL_RUNES_MAX; i++) spell_scratch[i] = RUNE_END;
    spell_scratch[0] = RUNE_MISSILE;
    if (stage >= 2) choice = random_below_six();

    if (choice == 0 && stage >= 6) {
        copy_combo_spell();
        to.x = to.y = LOW(CELL_NONE);
        aim.direction = SIX_SIDES;                          /* no aim: DL still holds the number of sides of the die */
    } else {
        if (choice == 1) nearest = find_nearest_uncharmed_monster(monster->cell);
        if (choice == 1 && !nearest.none) {
            to = nearest.monster->cell;
            spell_scratch[1] = monster_buff_runes[random_byte() & 3];
            add_surround_missile();
        } else if (choice == 2 && (int16_t)continuous_spell_count >= 0) {
            xy = continuous_spell_list[random_below((uint8_t)(continuous_spell_count + 1))].cell_xy;
            to.x = xy >> 4;
            to.y = xy & CELL_LOW_NIBBLE;
            spell_scratch[1] = RUNE_DISPELL;
            add_surround_missile();
        } else {
            to = monster->target;
            if (!ON_MAP(to)) return;
            build_attack_spell();
        }
        aim = direction_to_target(WORD(monster->cell.y, monster->cell.x), WORD(to.y, to.x));
        if (aim.same_cell) to.x = to.y = LOW(CELL_NONE);
    }
    monster->facing = aim.direction & 3;
    monster->sprite_frame = POSE_ACTION_FIRST + 5 * monster->facing;
    spell_caster = CASTER_MONSTER;
    spell_power = (uint8_t)(roll_three_d6() + 3 * monster->stats->level) >> 1;
    run_spell_program(spell_scratch, monster->cell.x, monster->cell.y, aim.direction & 7, WORD(to.y, to.x));
    monster->action = ACTION_IDLE;
    monster->path_steps_left = PATH_NOT_PLANNED;
    monster->delay = MONSTER_SPELL_DELAY;
}

/* 2d79 Jumps to the free cell on the last wave of the path search from the target, that is as near to the target as possible */
void monster_teleport_along_path(Cell target, uint8_t axis_order, Monster *monster)
{
    FloodResult flood;
    Cell none, *cell;
    uint16_t old_index;

    none.x = none.y = LOW(CELL_NONE);
    flood = flood_from_cell(target, none, 0, axis_order, (Actor *)monster);
    monster->flags &= ~MONSTER_TELEPORT;
    if (flood.status != PATH_NONE) return;
    for (cell = flood.wave; ON_MAP(*cell); cell++) {
        if (occupancy_map[(uint8_t)CELL_INDEX(*cell)] != OCC_FREE) continue;
        occupancy_map[(uint8_t)CELL_INDEX(*cell)] = LOW(current_actor_index) | OCC_ACTOR;
        old_index = (uint8_t)CELL_INDEX(monster->cell);
        monster->cell = *cell;
        occupancy_map[old_index] = tile_to_occupancy(room_tiles[old_index]);
        monster->sprite_frame = monster->facing;
        monster->action = ACTION_IDLE;
        monster->path_steps_left = PATH_NOT_PLANNED;
        add_tile_effect(PACKED_XY(monster->cell), EFFECT_KIND_TELEPORT);
        return;
    }
}

/* The reserve of a dungeon sleeps (bit 15) and counts up every 256 frames; the higher it is the sooner it wakes, with half of
   the monsters (a quarter on the first level of the Guild cellar). Returns 1 if monsters may come */
static bool8 wake_reserve(void)
{
    uint16_t reserve;

    if (!(monster_reserve & RESERVE_WAITING)) return true;
    if (frame_counter != 0) return false;
    reserve = monster_reserve + 1;
    if (HIGH(reserve) >= RESERVE_SPENT) reserve = 0;
    monster_reserve = reserve | RESERVE_WAITING;
    reserve &= ~RESERVE_WAITING;
    if ((random_byte() & RESERVE_ROLL_MASK) >= reserve) return false;
    if (!(room_state_flags & ROOM_PARTY_RETREATING) && (random_byte() & 3) == 0) {
        monster_reserve = reserve | RESERVE_WAITING;
        return false;
    }
    monster_reserve = reserve >> 1;
    if (dungeon_index == DUNGEON_GUILD_CELLAR && dungeon_level == 0) monster_reserve >>= 1;
    return true;
}

/* Spends the reserve on special abilities and better values of a new monster */
static void strengthen_monster(Monster *monster)
{
    MonsterFlags ability;

    ability = spawn_flags_minor[random_byte() & 7];
    if (ability != MONSTER_PLAIN) {
        monster->flags |= ability;
        monster_reserve--;
    }
    monster->flags |= spawn_flags_major[random_byte() & FLAG_CHOICES - 1];
    do {
        monster_reserve = upgrade_monster_stat(upgrade_monster_stat(monster_reserve, monster), monster);
        if ((int16_t)monster_reserve < 0) break;
    } while (random_below_six() < 3);
}

/* 2dec Every 16 frames one monster of the reserve comes in through an exit */
void spawn_reinforcements(void)
{
    ExitCell exit;
    NewMonster place;
    Monster *monster;
    uint16_t limit;

    if (!(field_battle_flag & FIELD_POPULATED)) {
        if (!reinforcements_enabled) return;
        if (!wake_reserve()) return;
    }
    if (frame_counter & ONE_IN_16_MASK || monster_reserve & RESERVE_WAITING) return;
    exit = pick_random_exit_cell();
    if (!exit.found) return;
    place = alloc_monster();
    if (place.full) return;

    monster = place.monster;
    monster->delay = HIGH(exit.side);
    monster->cell.x = exit.cell.x | NOT_THERE;
    monster->cell.y = exit.cell.y;
    room_state_flags &= ~ROOM_UNTOUCHED;
    monster_reserve--;
    init_monster(monster);
    monster->facing = monster->sprite_frame = LOW(exit.side) ^ 2;
    monster->target.x = LOW(CELL_MIDDLE);
    monster->target.y = HIGH(CELL_MIDDLE);
    limit = random_byte() & WITHOUT_SIGN_BIT;
    if (!(field_battle_flag & FIELD_POPULATED)) limit >>= 2;
    if (limit < monster_reserve) strengthen_monster(monster);
    if ((random_byte() & ONE_IN_32_MASK) == 0) {
        monster->stats->level += 2;
        monster_reserve -= 2;
    }
    set_monster_rank_sprite(monster);
}
