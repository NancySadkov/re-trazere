/* The twelve effect runes: what a spell does to the figure, the doors and the corpses of one cell,
   and the skill the Runemaster gains by casting. */
#include "leg.h"
#include "spellint.h"

static Segment run_spell_effect(uint16_t effect, uint8_t occupant, HeroRecord *target, uint8_t cell_x, uint8_t cell_y, Segment segment);

/* 7d80 Applies the runes of current_spell_runes to a cell: trigger of a rune floor tile, flash, all effects, then the added up damage.
   runes_end is only where run_spell_program stopped copying, but fire_cell_trigger takes it as the acting figure: a type 0Ah trigger
   under a rune tile would read its cell from there (original bug).
   segment: contents of ES; the result is what the original leaves there, see effect_segment in runes.c */
Segment apply_effects_segment(uint8_t cell_x, uint8_t cell_y, Rune *runes_end, Segment segment)
{
    uint8_t cell_xy = (uint8_t)(cell_x << 4 | cell_y);
    uint8_t tile = room_tiles[cell_y * ROOM_WIDTH + cell_x];
    Rune tile_rune = (uint8_t)(tile - TILE_SPELL_RUNE);
    Rune *rune;
    HeroRecord *target;
    CellActor found;
    Cell cell;
    uint8_t matches = 0;
    uint8_t kind;
    uint8_t occupant;
    uint8_t effect;
    int16_t runes_left;

    if (tile >= TILE_SPELL_RUNE && tile_rune <= RUNE_LAST) {
        for (rune = current_spell_runes; !(*rune & SIGN_BIT); rune++)
            if (*rune == tile_rune)
                matches++;
        if (matches != 0)
            fire_cell_trigger(cell_xy, matches, tile_rune, (Actor *)runes_end);
    }

    kind = current_spell_runes[0];
    if (!(kind & SIGN_BIT))
        kind -= RUNE_FIRST_EFFECT;
    add_tile_effect(cell_xy, (uint8_t)(kind & FLASH_KIND_MASK));

    cell.x = cell_x;
    cell.y = cell_y;
    found = find_actor_at_cell(cell);
    target = (HeroRecord *)found.actor;
    combat.damage = 0;
    combat.target_index = found.index;
    combat.attacker_index = spell_caster & CASTER_MASK;

    rune = current_spell_runes;
    for (runes_left = SPELL_RUNES_MAX; runes_left != 0; runes_left--) {
        effect = (uint8_t)(*rune++ - RUNE_FIRST_EFFECT);
        if (effect >= SPELL_EFFECTS)
            break;
        occupant = combat.target_index;
        segment = run_spell_effect(effect, occupant, target, cell_x, cell_y, segment);
        if ((occupant & SIGN_BIT) && !(combat.target_index & SIGN_BIT))
            target = &heroes[combat.target_index];  /* Vivify: the later runes act on the revived hero */
    }
    if (combat.damage != 0)
        segment = apply_damage_segment(segment);
    return segment;
}

void apply_effects_at_cell(uint8_t cell_x, uint8_t cell_y, Rune *runes_end)
{
    apply_effects_segment(cell_x, cell_y, runes_end, SEG_DATA);
}

/* 7e2e Counts the use of an effect rune by a hero and returns the skill bonus: 5 uses give 5, 15: 10, 35: 15, 75: 20, 155: 25 */
uint16_t rune_skill_bonus(uint16_t effect)
{
    uint8_t uses;
    uint8_t step = SKILL_FIRST_STEP;
    uint8_t tier = 0;
    uint8_t bonus = 0;

    if (spell_caster & CASTER_ITEM_FLAG)
        return 0;
    uses = rune_use_counters[effect];
    if (uses != SKILL_COUNTER_MAX)
        rune_use_counters[effect]++;
    while (uses >= step) {
        bonus += SKILL_BONUS_STEP;
        uses -= step;
        step <<= 1;
        tier++;
    }
    return (uint8_t)((uses >> tier) + bonus);
}

/* Adds to the pending damage. A deadly sum hits at once: a hero stays the target if he has luck, a monster that is not of the
   vulnerable kind takes only an eighth */
static Segment accumulate_damage(uint8_t occupant, HeroRecord *target, uint16_t amount, Segment segment)
{
    MonsterStats *stats;
    bool8 has_luck;

    combat.damage += amount;
    if (occupant < ACTOR_FIRST_MONSTER) {
        if (combat.damage < target->hp)
            return segment;
        has_luck = target->luck != 0 || target->luck_max != 0;
        segment = apply_damage_segment(segment);
        combat.damage = 0;
        if (!has_luck)
            combat.target_index = ACTOR_NOBODY;
        return segment;
    }
    stats = target->order.monster;
    if (combat.damage < stats->hp)
        return segment;
    if (!(stats->type_flags & MONSTER_LETHAL_IMMUNE))
        combat.damage >>= 3;
    segment = apply_damage_segment(segment);
    combat.target_index = ACTOR_NOBODY;
    combat.damage = 0;
    return segment;
}

/* 7e90 Damage: about 1.5 * (power - 8) dice of 8, none with Antimage */
static Segment effect_damage(uint16_t power, uint8_t occupant, HeroRecord *target, Segment segment)
{
    if ((occupant & SIGN_BIT) || (target->flags & ACTOR_ANTIMAGE))
        return segment;
    power = power < DAMAGE_POWER_MINUS ? 0 : power - DAMAGE_POWER_MINUS;
    return accumulate_damage(occupant, target, roll_n_plus_one_d8(((uint16_t)(power * 3) >> 1) + 2), segment);
}

/* 7f01 Healing: power / 2 dice of 6, up to the maximum */
static void effect_healing(uint16_t power, uint8_t occupant, HeroRecord *target)
{
    MonsterStats *stats;
    uint16_t hp;

    if (occupant & SIGN_BIT)
        return;
    hp = roll_n_plus_one_d6((power >> 1) + 1);
    if (occupant < ACTOR_FIRST_MONSTER) {
        hp += target->hp;
        target->hp = hp < target->hp_max ? hp : target->hp_max;
        update_health_column(target);
    } else {
        stats = target->order.monster;
        hp += stats->hp;
        stats->hp = hp < stats->hp_max ? hp : stats->hp_max;
    }
}

/* 7f35 Dispell: ends all spells on the figure and the continuous spells of the cell */
static void effect_dispell(uint8_t occupant, HeroRecord *target, uint8_t cell_xy)
{
    if (!(occupant & SIGN_BIT)) {
        strip_spell_status(target, occupant);
        redraw_status_if_selected(occupant);
    }
    remove_persistent_at_cell(cell_xy);
}

/* 8024 Speed: no delay between actions */
static void effect_speed(uint8_t occupant, HeroRecord *target)
{
    if (occupant & SIGN_BIT)
        return;
    target->flags |= ACTOR_HASTE;
    if (target->delay != DELAY_FROZEN)
        target->delay = 0;
}

/* 803d Paralyze: 2 * power dice of 8 as delay. Only the vulnerable kind of monsters; the caster gets part of their experience */
static void effect_paralyze(uint16_t power, uint8_t occupant, HeroRecord *target)
{
    MonsterStats *stats;
    uint16_t delay;

    if ((occupant & SIGN_BIT) || (target->flags & ACTOR_ANTIMAGE))
        return;
    if (occupant >= ACTOR_FIRST_MONSTER) {
        stats = target->order.monster;
        if (!(stats->type_flags & MONSTER_LETHAL_IMMUNE))
            return;
        stats->paralysing_hero = spell_caster;
    }
    delay = roll_n_plus_one_d8(power << 1);
    target->delay = delay < DELAY_PARALYZE_LIMIT ? (uint8_t)delay : DELAY_PARALYZE_MAX;
    target->flags &= ~ACTOR_AIMING_SPELL;           /* a monster is no longer enthralled */
    if (target->action == ACTION_WALKING)
        target->sprite_frame |= FRAME_PARALYZED;
}

/* 8087 Antimage: protects from Damage, Paralyze, Thrall and mostly from Disrupt */
static void effect_antimage(uint8_t occupant, HeroRecord *target)
{
    if (occupant & SIGN_BIT)
        return;
    target->flags |= ACTOR_ANTIMAGE;
    redraw_status_if_selected(occupant);
}

/* 8095 Thrall: a monster fights for the hero who cast it; cast by a monster it frees the monster again */
static void effect_thrall(uint8_t occupant, HeroRecord *target)
{
    MonsterStats *stats;

    if ((occupant & SIGN_BIT) || occupant < ACTOR_FIRST_MONSTER || (target->flags & MONSTER_ANTIMAGE))
        return;
    target->flags &= ~MONSTER_ENTHRALLED;
    target->flags |= ~spell_caster & MONSTER_ENTHRALLED;
    target->path_steps_left = PATH_NONE;
    target->target = target->cell;
    stats = target->order.monster;
    stats->prey |= PREY_NONE;
    stats->controller = spell_caster == CASTER_MONSTER ? CASTER_MONSTER : spell_caster & ACTOR_HERO_MASK;
}

/* Make Weapon with the cheat name unlocks the door of the cell */
static void unlock_door_by_cheat(uint8_t cell_xy)
{
    RoomObject *door = room_doors;
    uint16_t doors;

    for (doors = door_count + 1; doors != 0; doors--, door++)
        if (door->cell_xy == cell_xy) {
            if ((door->gfx & DOOR_GFX_MASK) >= DOOR_LOCKED_FIRST) {
                door->gfx -= DOOR_LOCK_BIAS;
                door->gfx_other -= DOOR_LOCK_BIAS;
            }
            return;
        }
}

/* Inventory index of an item, searched from the end; negative if the hero has none */
static int16_t find_in_inventory(HeroRecord *hero, Item item)
{
    int16_t index;

    for (index = INVENTORY_LAST; index >= 0; index--)
        if (hero->inventory[index] == item)
            break;
    return index;
}

/* 80d8 Make Weapon: the hero gets (or renews) his magic weapon, stronger with the level of the Runemaster */
static void effect_make_weapon(uint8_t occupant, HeroRecord *target, uint8_t cell_xy)
{
    Item weapon = (uint8_t)(MAGIC_WEAPON_FIRST + occupant);
    uint8_t bonus;
    int16_t index;

    if (heroes[0].misc_flags & CHEAT_INVULNERABLE)
        unlock_door_by_cheat(cell_xy);
    if (occupant >= ACTOR_FIRST_MONSTER)
        return;
    index = find_in_inventory(target, weapon);
    if (index < 0)
        index = find_in_inventory(target, 0);
    if (index < 0)
        return;
    target->inventory[index] = weapon;
    target->equipment[SLOT_WEAPON] = (uint8_t)index;
    bonus = heroes[HERO_RUNEMASTER].level;
    bonus += (uint8_t)(bonus + 1) >> 1;
    item_types[weapon].param = (uint8_t)((bonus << 3) + 1);     /* bonus on attribute 1, strength */
    compute_effective_stats((HeroStatView *)target);
    if (selected_hero != occupant)
        return;
    draw_target_segment = work_buffer_segment;
    draw_quick_items();
    draw_action_bar();
    draw_target_segment = SEG_BACK_BUFFER;
}

/* 8184 Teleport: the next move of the figure is a jump */
static void effect_teleport(uint8_t occupant, HeroRecord *target)
{
    if (occupant & SIGN_BIT)
        return;
    if (target->delay == 0)
        target->delay = 1;
    target->flags |= ACTOR_TELEPORT;
}

/* 8197 Regeneration, heroes only */
static void effect_regeneration(uint8_t occupant, HeroRecord *target)
{
    if (occupant >= ACTOR_FIRST_MONSTER)
        return;
    target->flags |= ACTOR_REGENERATION;
    redraw_status_if_selected(occupant);
}

/* 81ad Disrupt: more than 1000 points of damage; with Antimage or without power a random part of the amount.
   Original bug: the multiplications overwrite the register with the number of the figure, so accumulate_damage gets a byte of a
   product instead. A hero is usually handled like a monster (his command bits taken as a pointer to monster data). */
static Segment effect_disrupt(uint16_t power, uint8_t occupant, HeroRecord *target, Segment segment)
{
    MonsterStats *stats;
    uint16_t amount;
    uint32_t product;

    if (occupant & SIGN_BIT)
        return segment;
    amount = target->hp;
    if (occupant >= ACTOR_FIRST_MONSTER) {
        stats = target->order.monster;
        if (!(stats->type_flags & MONSTER_LETHAL_IMMUNE))
            return segment;
        amount = stats->hp;
    }
    amount++;
    if (power != 0) {
        product = (uint32_t)amount * power;
        amount = (uint16_t)(product >> 8) + DISRUPT_BASE_DAMAGE;
        occupant = LOW(amount);
        amount += roll_n_plus_one_d8(power);
        if (!(target->flags & ACTOR_ANTIMAGE))
            return accumulate_damage(occupant, target, amount, segment);
    }
    product = (uint32_t)amount * random_byte();
    return accumulate_damage((uint8_t)(product >> WORD_BITS), target, (uint16_t)(product >> 8), segment);
}

/* 81f9 Vivify: a hero whose corpse lies on the empty cell stands up with 0 hit points and more luck */
static void effect_vivify(uint8_t occupant, uint8_t cell_x, uint8_t cell_y)
{
    FloorPileLookup pile;
    HeroRecord *hero;
    uint8_t *items;
    uint8_t hero_index;
    uint8_t luck;
    int16_t entry;

    if (!(occupant & SIGN_BIT))
        return;
    pile = floor_find_pile((uint8_t)(cell_x << 4 | cell_y));
    if (!pile.found)
        return;
    items = pile.piles + pile.pile_offset + 2;
    for (entry = items[-1]; entry >= 0; entry--)
        if (items[entry * 2] >= CORPSE_FIRST && items[entry * 2] < CORPSE_FIRST + CORPSES)
            break;
    if (entry < 0)
        return;
    hero_index = items[entry * 2] - CORPSE_FIRST;
    floor_pile_remove_entry(pile.pile_offset, pile.piles, items, entry * 2);

    combat.target_index = hero_index;
    dead_heroes_mask &= ~bit_masks_byte[hero_index];
    game_over_countdown = 0;
    hero = &heroes[hero_index];
    hero->cell.x = cell_x;
    hero->cell.y = cell_y;
    hero->hp = 0;
    hero->delay = 0;
    luck = (spell_power >> 4) + 1;
    hero->luck += luck;
    hero->luck_max += luck;
    occupancy_map[cell_y * ROOM_WIDTH + cell_x] = OCC_HERO_FIRST + hero_index;
    draw_floor_cell(cell_y, cell_x);
    redraw_party_panel();
    draw_floor_items();
}

/* 7e65 One effect rune on a cell and its occupant (0-3 hero, 4-0bh monster, ffh none). Constitution above 12 weakens spells on heroes.
   The original changes caller_target when Vivify revives a hero; here apply_effects_at_cell sees it by combat.target_index */
#pragma argsused
void apply_spell_effect(uint16_t effect, uint8_t occupant, HeroRecord *target, uint8_t cell_x, uint8_t cell_y, HeroRecord *caller_target)
{
    run_spell_effect(effect, occupant, target, cell_x, cell_y, SEG_DATA);
}

/* Result: the segment that the effect leaves in ES */
static Segment run_spell_effect(uint16_t effect, uint8_t occupant, HeroRecord *target, uint8_t cell_x, uint8_t cell_y, Segment segment)
{
    uint8_t cell_xy = (uint8_t)(cell_x << 4 | cell_y);
    int16_t power = rune_skill_bonus(effect) + spell_power;
    uint8_t resistance;

    if (occupant < ACTOR_FIRST_MONSTER && effect != EFFECT_ANTIMAGE) {
        resistance = target->constitution - RESIST_CONSTITUTION;
        if (!(resistance & SIGN_BIT)) {
            power -= resistance;
            if (power < 0)
                power = 0;
        }
    }
    switch (spell_effect_handlers[effect]) {
    case H_EFFECT_DAMAGE:
        segment = effect_damage(power, occupant, target, segment);
        break;
    case H_EFFECT_HEALING:
        effect_healing(power, occupant, target);
        if (occupant < ACTOR_FIRST_MONSTER)
            segment = work_buffer_segment;
        break;
    case H_EFFECT_DISPELL:
        effect_dispell(occupant, target, cell_xy);
        if (occupant == selected_hero && status_icons_shown())
            segment = SEG_BACK_BUFFER;
        break;
    case H_EFFECT_SPEED:
        effect_speed(occupant, target);
        break;
    case H_EFFECT_PARALYZE:
        effect_paralyze(power, occupant, target);
        break;
    case H_EFFECT_ANTIMAGE:
        effect_antimage(occupant, target);
        if (occupant == selected_hero)
            segment = SEG_BACK_BUFFER;
        break;
    case H_EFFECT_THRALL:
        effect_thrall(occupant, target);
        break;
    case H_EFFECT_MAKE_WEAPON:
        effect_make_weapon(occupant, target, cell_xy);
        if (occupant == selected_hero && find_in_inventory(target, (uint8_t)(MAGIC_WEAPON_FIRST + occupant)) >= 0)
            segment = work_buffer_segment;
        break;
    case H_EFFECT_TELEPORT:
        effect_teleport(occupant, target);
        break;
    case H_EFFECT_REGENERATION:
        effect_regeneration(occupant, target);
        if (occupant == selected_hero)
            segment = SEG_BACK_BUFFER;
        break;
    case H_EFFECT_DISRUPT:
        segment = effect_disrupt(power, occupant, target, segment);
        break;
    case H_EFFECT_VIVIFY:
        effect_vivify(occupant, cell_x, cell_y);
        if ((occupant & SIGN_BIT) && !(combat.target_index & SIGN_BIT))
            segment = work_buffer_segment;
        break;
    }
    return segment;
}

/* 7f8f Redraws the status line if it shows this hero */
void redraw_status_if_selected(uint8_t hero_index)
{
    if (selected_hero == hero_index)
        draw_status_strip();
}

/* 7f99 Ends the spells on a figure. A hero also loses his magic weapon and takes the first other weapon he can use */
void strip_spell_status(HeroRecord *target, uint8_t target_index)
{
    Item item;
    uint8_t class_bit;
    int16_t index;

    target->flags &= FLAGS_DISPELL_KEEP;
    if (target->delay != DELAY_FROZEN)
        target->delay = 0;
    if (target_index >= ACTOR_FIRST_MONSTER) {
        target->flags &= ~MONSTER_ENTHRALLED;
        return;
    }
    target->flags &= ~ACTOR_REGENERATION;
    if (target->hero_class == CLASS_BERSERKER || target->hero_class == CLASS_ASSASSIN)
        target->order.action_mode &= ~ACT_CLASS;

    index = find_in_inventory(target, (uint8_t)(MAGIC_WEAPON_FIRST + target_index));
    if (index >= 0) {
        target->inventory[index] = 0;
        if (target->held_index == (uint8_t)index)
            target->held_index = EQUIPMENT_SLOT_NONE;
        if (target->equipment[SLOT_WEAPON] == (uint8_t)index)
            target->equipment[SLOT_WEAPON] = EQUIPMENT_SLOT_NONE;
        class_bit = bit_masks_byte[target->hero_class];
        for (index = 0; index < INVENTORY_SLOTS; index++) {
            item = target->inventory[index];
            if (get_item_category(item) == CATEGORY_WEAPON && !(item_types[item].flags & class_bit)) {
                target->equipment[SLOT_WEAPON] = (uint8_t)index;
                break;
            }
        }
    }
    compute_effective_stats((HeroStatView *)target);
}
