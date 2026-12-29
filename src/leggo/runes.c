/* Runs the rune programs of spells: Forward, Surround, Missile and Continuous steer, all other runes work on the cell.
   Programs of missiles and continuous spells wait in 16 byte nodes. */
#include "leg.h"
#include "spellint.h"

#define PACKED_CELL(x, y) ((uint8_t)(((x) << 4) | (y)))

/* 798d A new node filled with ff, from the free list or from the end of the used part. The end of the pool is not checked */
SpellNode *alloc_node16(void)
{
    SpellNode *node;
    uint16_t *words;
    int16_t i;

    if (DATA_OFFSET(spell_node_free_list) & SIGN_BIT_WORD) node = spell_node_heap_top++;
    else {
        node = spell_node_free_list;
        spell_node_free_list = node->next;
    }
    words = (uint16_t *)node;
    for (i = 0; i < NODE_BYTES / 2; i++) words[i] = WORD(RUNE_END, RUNE_END);
    return node;
}

/* 79be Puts a node on the free list */
void free_node16(SpellNode *node)
{
    node->next = spell_node_free_list;
    spell_node_free_list = node;
}

/* Is there the number of a stored program (80h + slot) behind a Missile or Continuous rune? */
static bool8 is_stored_program(Rune *runes)
{
    return (runes[1] & PROGRAM_SLOT_FLAG) && runes[1] != RUNE_END;
}

/* Missile: launches the rest of the program as a missile. A missile never flies back to where its program came from */
static void launch_missile(Rune *runes, int16_t runes_left, uint8_t x, uint8_t y, uint8_t direction, uint16_t target_cell, Segment segment)
{
    StoredMissile stored;

    if (is_stored_program(runes)) {
        if (missile_back_direction == direction) return;
        stored.slot = runes[1] & PROGRAM_SLOT_MASK;
        missile_spell_nodes[stored.slot]->refs_minus_1++;
    } else {
        stored = store_missile_program(runes, runes_left, target_cell, SEG_DATA);
        if (stored.full) return;
        segment = SEG_DATA;
    }
    add_missile_segment(PACKED_CELL(x, y), stored.slot, direction, segment);
}

/* Surround before Missile: the same missile in all directions but one */
static void launch_missiles_around(Rune *runes, int16_t runes_left, uint8_t x, uint8_t y, uint16_t target_cell)
{
    StoredMissile stored = store_missile_program(runes, runes_left, target_cell, SEG_DATA);
    int16_t direction;

    if (stored.full) return;
    stored.node->refs_minus_1 = -1;
    for (direction = DIRECTION_LAST; direction >= 0; direction--)
        if (missile_back_direction != direction) {
            stored.node->refs_minus_1++;
            add_missile_spell(PACKED_CELL(x, y), stored.slot, direction);
        }
}

/* Copies the runes behind a Surround to `list`. The programs of a Missile or Continuous in them are stored now, once for all directions,
   and replaced by 80h + slot. Original bug: a Forward or second Surround is treated like a Missile, the runes behind it are lost */
static void prepare_surround_list(Rune *list, Rune *runes, int16_t runes_left, uint16_t target_cell)
{
    StoredContinuous continuous;
    StoredMissile missile;
    Rune rune;

    for (;;) {
        rune = *runes;
        if (rune < RUNE_CONTINUOUS) {
            missile = store_missile_program(runes, runes_left, target_cell, SEG_DATA);
            if (missile.full) *list = RUNE_END;
            else {
                *list++ = rune;
                missile.node->refs_minus_1 = -1;
                *list = missile.slot | PROGRAM_SLOT_FLAG;
            }
            return;
        }
        if (rune == RUNE_CONTINUOUS) {
            continuous = store_persistent_program(runes, runes_left);
            runes = continuous.next_rune;
            runes_left = continuous.runes_left;
            if (continuous.full) *list = RUNE_END;
            else {
                *list++ = rune;
                continuous.node_end[-1].refs_minus_1 = -1;
                *list++ = continuous.slot | PROGRAM_SLOT_FLAG;
            }
        } else *list++ = *runes++;
        if (--runes_left < 0) return;
    }
}

/* Surround: three times the power, the rest of the program runs in the 8 cells around */
static void surround(Rune *runes, int16_t runes_left, uint8_t x, uint8_t y, uint16_t target_cell)
{
    Rune *list;
    uint16_t power = spell_power * 3;
    uint8_t near_x, near_y;
    int16_t direction;

    if (power >= SURROUND_POWER_LIMIT) power = POWER_MAX;
    spell_power = power;
    runes++;
    if (--runes_left < 0) return;
    if (*runes == RUNE_MISSILE) {
        launch_missiles_around(runes, runes_left, x, y, target_cell);
        return;
    }
    list = (Rune *)alloc_node16();
    prepare_surround_list(list, runes, runes_left, target_cell);
    for (direction = DIRECTION_LAST; direction >= 0; direction--) {
        near_x = x + dir_dx[direction];
        near_y = y + dir_dy[direction];
        if (near_x < ROOM_WIDTH && near_y < ROOM_WIDTH && room_tiles[near_y * ROOM_WIDTH + near_x])
            run_spell_program(list, near_x, near_y, direction, target_cell);
    }
    free_node16((SpellNode *)list);
    free_unused_spell_programs(continuous_spell_nodes);
    free_unused_spell_programs(missile_spell_nodes);
}

/* Original bug, effect_segment: the original copies the runes to current_spell_runes through ES, but an effect that drew something comes
   back with ES = work buffer or back buffer. The next group of effect or Continuous runes of the same program (Damage, Forward, Healing)
   then goes to that segment, and the runes of the group before work once more. Behind the work buffer lies the sound driver: with AdLib,
   Roland or speaker its tables are overwritten and the game soon hangs. effect_segment is the ES of the original */

/* The program from `runes` on; runes_left + 1 is its greatest length, a rune with bit 7 ends it */
static void run_runes(Rune *runes, int16_t runes_left, uint8_t x, uint8_t y, uint8_t direction, uint16_t target_cell)
{
    StoredContinuous stored;
    Rune far *copy;
    Segment effect_segment = SEG_DATA;
    int16_t i;

    do {
        if (*runes & SIGN_BIT) return;
        switch (*runes) {
        case RUNE_FORWARD:
            x += dir_dx[direction & DIRECTION_MASK];
            y += dir_dy[direction & DIRECTION_MASK];
            if (x >= ROOM_WIDTH || y >= ROOM_WIDTH) return;
            runes++;
            break;
        case RUNE_SURROUND:
            surround(runes, runes_left, x, y, target_cell);
            return;
        case RUNE_MISSILE:
            launch_missile(runes, runes_left, x, y, direction, target_cell, effect_segment);
            return;
        case RUNE_CONTINUOUS:
            if (is_stored_program(runes)) {
                stored.slot = runes[1] & PROGRAM_SLOT_MASK;
                continuous_spell_nodes[stored.slot]->refs_minus_1++;
                runes += 2;
                runes_left -= 2;
            } else {
                stored = store_continuous_segment(runes, runes_left, effect_segment);
                runes = stored.next_rune;
                runes_left = stored.runes_left;
                if (stored.full) break;
                effect_segment = SEG_DATA;
            }
            direction = add_continuous_segment(PACKED_CELL(x, y), stored.slot, direction, effect_segment);
            break;
        default:                                                        /* all effect runes up to the next steering rune at once */
            copy = FARPTR(Rune, effect_segment, DATA_OFFSET(current_spell_runes));
            for (i = 0; i < SPELL_RUNES_MAX; i++) copy[i] = RUNE_END;
            do *copy++ = *runes++;
            while (*runes >= RUNE_DAMAGE && --runes_left >= 0);
            effect_segment = apply_effects_segment(x, y, DATA_PTR(Rune, OFFSET_IN(effect_segment, copy)), effect_segment);
        }
    } while (runes_left >= 0 && --runes_left >= 0);
}

/* 7b14 Runs a stored program (missile hit, continuous spell, room script); it has no target */
void run_spell_triggered(Rune *runes, uint8_t cell_x, uint8_t cell_y, uint8_t direction)
{
    run_runes(runes, PROGRAM_RUNES_LAST, cell_x, cell_y, direction, NO_TARGET);
}

/* 7b1c Runs a program of up to 16 runes from a cell on. spell_power and spell_caster belong to it */
void run_spell_program(Rune *runes, uint8_t cell_x, uint8_t cell_y, uint8_t direction, uint16_t target_cell)
{
    run_runes(runes, SPELL_RUNES_LAST, cell_x, cell_y, direction, target_cell);
}

/* 7cd1 Frees the programs of a table that nothing uses */
void free_unused_spell_programs(NEAR_PTR(SpellProgram) *table)
{
    SpellProgram *node;
    int16_t slots_left;

    for (slots_left = PROGRAM_SLOTS; slots_left; slots_left--, table++) {
        node = *table;
        if (node != NO_ADDRESS(SpellProgram) && node->refs_minus_1 == -1) {
            *table = NO_ADDRESS(SpellProgram);
            free_node16((SpellNode *)node);
        }
    }
}

/* 7ced Stores a missile program with target, power and caster. The counter takes the place of the Missile rune.
   data_segment is always the main data segment */
StoredMissile store_missile_program(Rune *runes, int16_t runes_minus_1, uint16_t target_cell, Segment data_segment)
{
    StoredMissile stored;
    ProgramSlot program;
    MissilePayload *payload;
    Rune *copy;
    uint16_t runes_left;

    program = alloc_program_slot(missile_spell_nodes);
    stored.slot = program.slot;
    stored.node = program.node;
    stored.full = program.full;
    if (stored.full) return stored;
    copy = (Rune *)program.node;
    for (runes_left = runes_minus_1 + 1; runes_left; runes_left--) *copy++ = *runes++;
    payload = missile_slot_params + program.slot;
    payload->target_cell = target_cell;
    payload->power = spell_power;
    payload->caster = spell_caster;
    program.node->refs_minus_1 = 0;
    return stored;
}
