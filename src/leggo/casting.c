/* Casting a prepared spell, using the magic item in a hand: built-in spells, special powers,
   charges that wear out. */
#include "leg.h"
#include "spellint.h"

/* 82a4 Power of a spell: 3d6 + bonus for intelligence + 2 * level */
SpellPowerRoll roll_spell_power(HeroRecord *hero, uint8_t spell_slot)
{
    SpellPowerRoll roll;

    roll.power = (uint8_t)roll_three_d6();
    roll.power += stat_bonus(hero->intelligence);
    roll.power += (uint8_t)(hero->level << 1);
    roll.spell_slot = spell_slot;
    return roll;
}

/* 82b9 Casts a prepared spell (0-9) or the built-in spell of an item (80h + number). A spell that starts with Missile
   only makes the hero take aim */
void cast_prepared_spell(HeroRecord *hero, uint8_t spell_slot)
{
    hero->flags |= ACTOR_AIMING_SPELL;
    release_prepared_spell(hero, spell_slot, NO_TARGET);
}

/* 82c0 The same with a target; a missile flies if the hero is not marked as aiming any more */
void release_prepared_spell(HeroRecord *hero, uint8_t spell_slot, uint16_t target_cell)
{
    SpellPowerRoll roll;

    roll = roll_spell_power(hero, spell_slot);
    cast_with_given_power(hero, roll.spell_slot, roll.power, target_cell);
}

/* Sprite frame of a hero who takes aim */
static uint8_t aiming_pose(HeroRecord *hero)
{
    return (uint8_t)(hero->facing * 5 + AIM_POSE_FIRST);
}

/* End of a cast */
static void stop_aiming(HeroRecord *hero)
{
    hero->flags &= ~ACTOR_AIMING_SPELL;
    hero->delay &= 8;
}

/* 82c3 The same with the power of an aimed item spell */
void cast_with_given_power(HeroRecord *hero, uint8_t spell_slot, uint8_t power, uint16_t target_cell)
{
    Rune *runes;
    Rune *source;
    uint8_t direction;
    int16_t i;

    spell_power = power;
    room_state_flags &= ~ROOM_UNTOUCHED;
    hero->delay = 0;
    missile_back_direction = DIRECTION_NONE;
    direction = hero->facing;
    spell_caster = selected_hero & 3;

    if (spell_slot & CASTER_ITEM_FLAG) {
        spell_caster |= CASTER_ITEM_FLAG;
        source = item_spell_ptrs[spell_slot & ~CASTER_ITEM_FLAG];
        for (i = 0; i < SPELL_RUNES_MAX; i++)
            item_spell_runes[i] = RUNE_END;
        runes = item_spell_runes;
        do
            *runes++ = *source;
        while (!(*source++ & SIGN_BIT));
        direction = face_target_cell(hero, target_cell);
        runes = item_spell_runes;
    } else {
        hero->order.action_mode |= ACT_CLASS;
        runes = prepared_spells[spell_slot];
        if (runes == NO_ADDRESS(Rune) || prepared_spell_charges[spell_slot] == 0) {
            stop_aiming(hero);
            return;
        }
        hero->order.action_mode &= ~ACT_CLASS;
        hero->delay = DELAY_FROZEN;
        hero->target = hero->cell;
        if (runes[0] == RUNE_MISSILE) {
            if (hero->flags & ACTOR_AIMING_SPELL) {
                hero->queued_spell = spell_slot;
                hero->sprite_frame = aiming_pose(hero);
                hero->path_steps_left = PATH_NONE;
                return;
            }
            direction = face_target_cell(hero, target_cell);
            hero->order.action_mode |= ACT_CLASS;
        }
        prepared_spell_charges[spell_slot]--;
    }
    run_spell_program(runes, hero->cell.x, hero->cell.y, direction, target_cell);
    stop_aiming(hero);
}

/* 837b Turns a hero to the target cell in casting pose. Result: direction 0-7 */
uint8_t face_target_cell(HeroRecord *hero, uint16_t target_cell)
{
    TargetDirection aim;
    uint8_t direction;

    aim = direction_to_target(WORD(hero->cell.y, hero->cell.x), target_cell);
    direction = aim.direction & DIRECTION_MASK;
    hero->facing = direction & 3;
    hero->sprite_frame = (uint8_t)(hero->facing * 5 + CAST_POSE_FIRST);
    if (direction >= DIRECTION_FIRST_DIAGONAL)
        hero->sprite_frame++;
    return direction;
}

/* Built-in spell of an item. Result: true if the hero has to aim first */
static bool8 use_spell_item(HeroRecord *hero, ItemType *type)
{
    Rune *source;
    Rune *node;
    Rune *to;
    Cell cell;
    Facing facing;
    uint8_t spell_number;

    room_state_flags &= ~ROOM_UNTOUCHED;
    spell_power = (uint8_t)((type->flags >> 2 & ITEM_POWER_BITS) + hero->intelligence);
    spell_power += (uint8_t)roll_three_d6();
    spell_number = type->param & ITEM_PARAM_NUMBER;
    source = item_spell_ptrs[spell_number];
    if (source[0] == RUNE_MISSILE) {
        hero->queued_spell = spell_number | CASTER_ITEM_FLAG;
        hero->queued_power = spell_power;
        hero->sprite_frame = aiming_pose(hero);
        hero->action = ACTION_IDLE;
        hero->flags |= ACTOR_AIMING_SPELL;
        hero->delay = DELAY_FROZEN;
        return true;
    }
    cell = hero->cell;
    facing = hero->facing;
    node = (Rune *)alloc_node16();
    to = node;
    do
        *to++ = *source;
    while (*source++ != RUNE_END);
    spell_caster = selected_hero | CASTER_ITEM_FLAG;
    run_spell_program(node, cell.x, cell.y, facing, NO_TARGET);
    free_node16((SpellNode *)node);
    return false;
}

/* Special power of an item, numbers of item_power_handlers */
static void use_item_power(HeroRecord *hero, uint8_t power_number)
{
    switch (item_power_handlers[power_number]) {
    case H_ITEM_EFFECT_HIDE_USER:
        item_effect_hide_user(hero);
        break;
    case H_ITEM_EFFECT_BERSERK_USER:
        item_effect_berserk_user(hero);
        break;
    case H_ITEM_EFFECT_FULL_HEAL:
        item_effect_full_heal(hero);
        break;
    case H_ITEM_EFFECT_NOTHING:
        item_effect_nothing();
        break;
    case H_ITEM_EFFECT_FULL_HEAL_ENTRY:
        item_effect_full_heal_entry(hero);
        break;
    case H_ITEM_EFFECT_LUCK_PLUS_ONE:
        item_effect_luck_plus_one(hero);
        break;
    case H_ITEM_EFFECT_UNUSED_SIX:
        item_effect_unused_six();
        break;
    case H_ITEM_EFFECT_UNUSED_SEVEN:
        item_effect_unused_seven();
        break;
    case H_ITEM_EFFECT_LUCK_PLUS_THREE:
        item_effect_luck_plus_three(hero);
        break;
    }
}

/* 83a6 Uses the magic of an equipped item, if the hero is ready and the item has any */
void use_equipped_item(HeroRecord *hero, uint16_t equip_slot, ActionBits action)
{
    uint8_t index = hero->equipment[equip_slot];
    uint8_t kind;
    ItemType *type;

    if (hero->delay >= CAST_DELAY_LIMIT || (index & SIGN_BIT))
        return;
    type = &item_types[hero->inventory[index]];
    kind = type->flags & ITEM_TYPE_MASK;
    if (kind < ITEM_TYPE_SPELL)
        return;
    if (kind == ITEM_TYPE_SPELL) {
        if (!use_spell_item(hero, type))
            hero->delay = 1;
    } else {
        room_state_flags &= ~ROOM_UNTOUCHED;
        use_item_power(hero, (uint8_t)(type->param & ITEM_PARAM_NUMBER));
        hero->delay = 1;
    }
    hero->target = hero->cell;
    hero->path_steps_left = PATH_NONE;
    consume_item_charge(hero, equip_slot);
    highlight_action(action, hero);
}

/* 8475 Moon Ring, Moon Potion, Moon Staff: hides the hero */
void item_effect_hide_user(HeroRecord *hero)
{
    hero->flags |= ACTOR_HIDDEN;
}

/* 847a Hero Helm, Staff, Scroll and Potion, Battle Horn: rage */
void item_effect_berserk_user(HeroRecord *hero)
{
    hero->flags |= FLAGS_RAGE;
}

/* 847f Healing potion */
void item_effect_full_heal(HeroRecord *hero)
{
    hero->hp = hero->hp_max;
    add_tile_effect((uint8_t)(hero->cell.x << 4 | hero->cell.y), FLASH_KIND_FULL_HEAL);
}

/* 8496 Second table entry of the healing potion */
void item_effect_full_heal_entry(HeroRecord *hero)
{
    item_effect_full_heal(hero);
}

/* 8499 No power */
void item_effect_nothing(void)
{
}

/* 849a luck and luck_max grow by one, added as one word */
void item_effect_luck_plus_one(HeroRecord *hero)
{
    *(uint16_t *)&hero->luck += LUCK_PLUS_1;
}

/* 84a0 Not used by any item */
void item_effect_unused_six(void)
{
}

/* 84a1 Not used by any item */
void item_effect_unused_seven(void)
{
}

/* 84a2 luck and luck_max grow by three */
void item_effect_luck_plus_three(HeroRecord *hero)
{
    *(uint16_t *)&hero->luck += LUCK_PLUS_3;
}

/* 84a8 Wears out the used item. The charges belong to the item type, not to the single item: 0 lasts for ever, 1 is gone now,
   else 20 percent chance to lose one. The last one sets the type back to 7 charges and destroys the item */
void consume_item_charge(HeroRecord *hero, uint16_t equip_slot)
{
    uint8_t index = hero->equipment[equip_slot];
    ItemType *type = &item_types[hero->inventory[index]];
    uint8_t charges = type->param & ITEM_CHARGES_MASK;

    if (charges == 0)
        return;
    if (charges != ITEM_ONE_CHARGE) {
        if (random_byte() >= ITEM_WEAR_CHANCE)
            return;
        if (charges != ITEM_TWO_CHARGES) {
            type->param -= ITEM_ONE_CHARGE;
            return;
        }
        type->param |= ITEM_CHARGES_MASK;
    }

    if (hero->held_index == index)
        hero->held_index = EQUIPMENT_SLOT_NONE;
    hero->equipment[equip_slot] = EQUIPMENT_SLOT_NONE;
    hero->inventory[index] = 0;
    if (hero->selected_slot != LOW(equip_slot))
        return;
    hero->selected_slot = EQUIPMENT_SLOT_NONE;
    if (hero->hero_class != CLASS_TROUBADOUR || LOW(equip_slot) != SLOT_INSTRUMENT)
        return;
    active_song = SONG_NONE;
    recompute_party_stats();
    draw_status_strip();
}
