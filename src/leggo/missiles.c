/* Running spells: programs (rune lists) of missiles and continuous spells, their movement and timing,
   and the coloured flashes on the floor. */
#include "leg.h"
#include "spellint.h"

#define NO_PROGRAM NO_ADDRESS(SpellProgram)

/* One list entry less uses the program: the last one gives slot and node back */
static void release_program(NEAR_PTR(SpellProgram) *slot, SpellProgram *program)
{
    if (--program->refs_minus_1 < 0) {
        *slot = NO_PROGRAM;
        free_node16((SpellNode *)program);
    }
}

/* 7d24 Copies the effect runes up to the next shape rune into a free continuous slot, with power and caster of the spell.
   They go through current_spell_runes; with a wrong `segment` (see effect_segment in runes.c) the old runes there are stored */
StoredContinuous store_continuous_segment(Rune *runes, int16_t runes_minus_1, Segment segment)
{
    StoredContinuous stored;
    ProgramSlot new_slot;
    Rune far *scratch = FARPTR(Rune, segment, DATA_OFFSET(current_spell_runes));
    Rune *node;
    int16_t i;

    for (i = 0; i < SPELL_RUNES_MAX; i++)
        scratch[i] = RUNE_END;
    do {
        *scratch++ = *runes++;
        if (*runes < RUNE_CONTINUOUS)
            break;
    } while (--runes_minus_1 >= 0);

    stored.next_rune = runes;
    stored.runes_left = runes_minus_1;
    stored.node_end = DATA_PTR(SpellProgram, OFFSET_IN(segment, scratch));
    stored.slot = RUNE_END;                         /* only valid if not full */
    new_slot = alloc_persistent_slot();
    stored.full = new_slot.full;
    if (!new_slot.full) {
        current_spell_runes[0] = 0;                 /* the Continuous rune becomes refs_minus_1 */
        node = (Rune *)new_slot.node;
        for (i = 0; i < SPELL_RUNES_MAX; i++)
            *node++ = current_spell_runes[i];
        continuous_spell_params[new_slot.slot].power = spell_power;
        continuous_spell_params[new_slot.slot].caster = spell_caster;
        stored.slot = (uint8_t)new_slot.slot;
        stored.node_end = (SpellProgram *)node;
    }
    return stored;
}

StoredContinuous store_persistent_program(Rune *runes, int16_t runes_minus_1)
{
    return store_continuous_segment(runes, runes_minus_1, SEG_DATA);
}

/* 7d61 Free slot for a continuous spell */
ProgramSlot alloc_persistent_slot(void)
{
    return alloc_program_slot(continuous_spell_nodes);
}

/* 7d64 Finds a free entry of a table of 16 programs and gives it a node */
ProgramSlot alloc_program_slot(NEAR_PTR(SpellProgram) *table)
{
    ProgramSlot result;

    for (result.slot = 0; result.slot <= PROGRAM_SLOT_LAST; result.slot++, table++)
        if (*table == NO_PROGRAM) {
            result.node = (SpellProgram *)alloc_node16();
            *table = result.node;
            result.full = false;
            return result;
        }
    result.node = NO_PROGRAM;
    result.full = true;
    return result;
}

/* Ends all continuous spells of a cell. Result: place of the last one in the list, 0 if there was none */
static ContinuousSpell *end_continuous_spells(uint8_t cell_xy)
{
    ContinuousSpell *removed = 0;
    ContinuousSpell *from = continuous_spell_list;
    ContinuousSpell *to = continuous_spell_list;
    NEAR_PTR(SpellProgram) *slot;
    uint16_t entries;

    for (entries = continuous_spell_count + 1; entries != 0; entries--) {
        *to = *from++;
        if (to->cell_xy != cell_xy) {
            to++;
            continue;
        }
        continuous_spell_count--;
        slot = &continuous_spell_nodes[to->slot & LIST_SLOT_MASK];
        release_program(slot, *slot);
        removed = to;
    }
    return removed;
}

/* 7f4f Ends all continuous spells of a cell */
void remove_persistent_at_cell(uint8_t cell_xy)
{
    end_continuous_spells(cell_xy);
}

/* 8520 Adds a missile; a full list loses its oldest one. The list is moved up within `segment`: see effect_segment in runes.c */
void add_missile_segment(uint8_t cell_xy, uint8_t slot, uint8_t direction, Segment segment)
{
    MissileEntry far *to = FARPTR(MissileEntry, segment, DATA_OFFSET(missile_list));
    uint16_t index = missile_count + 1;
    NEAR_PTR(SpellProgram) *oldest;
    int16_t i;

    if (index >= SPELL_LIST_MAX) {
        oldest = &missile_spell_nodes[missile_list[0].motion & LIST_SLOT_MASK];
        for (i = 0; i < SPELL_LIST_LAST; i++)
            to[i] = missile_list[i + 1];
        release_program(oldest, *oldest);
        index = SPELL_LIST_LAST;
    }
    missile_count = index;
    missile_list[index].cell_xy = cell_xy;
    missile_list[index].motion = (uint8_t)(slot | direction << 4 | MISSILE_HALF_STEP);
}

void add_missile_spell(uint8_t cell_xy, uint8_t slot, uint8_t direction)
{
    add_missile_segment(cell_xy, slot, direction, SEG_DATA);
}

/* Moves a missile to its next cell. Result: true if it hit something; then entry->cell_xy is the cell where the spell works */
static bool8 missile_step_hits(MissileEntry far *entry)
{
    uint8_t x = entry->cell_xy >> 4;
    uint8_t y = entry->cell_xy & CELL_LOW_NIBBLE;
    uint8_t direction = (entry->motion >> 4) & DIRECTION_MASK;
    uint8_t next_xy;
    uint8_t fixture;
    uint16_t target_cell;
    Cell cell;
    CellActor occupant;
    TargetDirection aim;

    x += dir_dx[direction];
    y += dir_dy[direction];
    if (x >= ROOM_WIDTH || y >= ROOM_WIDTH)
        return true;                                /* the spell works on the cell before */
    next_xy = (uint8_t)(x << 4 | y);
    if (x == 0 || y == 0 || x >= MISSILE_CELL_LAST || y >= MISSILE_CELL_LAST) {
        entry->cell_xy = next_xy;
        return true;
    }
    cell.x = x;
    cell.y = y;
    occupant = find_actor_at_cell(cell);
    if (!occupant.none) {
        entry->cell_xy = next_xy;
        return true;
    }
    fixture = (uint8_t)(occupant.occupancy - OCC_FIXTURE_BIAS);
    if (occupant.occupancy >= OCC_FIXTURE_BIAS && fixture < OCC_FIXTURES
        && (object_frames[room_fixtures[fixture].gfx_other & GFX_TYPE_MASK].flags & FRAME_STOPS_MISSILE))
        return true;
    if (room_tiles[y * ROOM_WIDTH + x] == 0)
        return true;

    target_cell = missile_slot_params[entry->motion & LIST_SLOT_MASK].target_cell;
    if (!(target_cell & SIGN_BIT_WORD)) {
        aim = direction_to_target(WORD(y, x), target_cell);
        if (aim.same_cell) {
            entry->cell_xy = next_xy;
            return true;
        }
        entry->motion = (uint8_t)((entry->motion & LIST_SLOT_MASK) | (aim.direction & MISSILE_DIRECTION_BITS));
    }
    entry->cell_xy = next_xy;
    return false;
}

/* 8574 Moves all missiles one cell every second frame; those that hit cast the rest of their runes, the last one first */
void update_missile_spells(void)
{
    MissileEntry hits[SPELL_LIST_MAX];
    MissileEntry entry;
    MissileEntry *from = missile_list;
    MissileEntry *to = missile_list;
    SpellProgram *program;
    uint16_t left = missile_count;
    uint16_t entries = missile_count + 1;
    int16_t hit_count = 0;
    uint8_t slot;
    uint8_t direction;

    if (entries == 0)
        return;
    for (; entries != 0; entries--) {
        entry = *from++;
        entry.motion ^= MISSILE_HALF_STEP;
        if (!(entry.motion & MISSILE_HALF_STEP) && missile_step_hits(&entry)) {
            hits[hit_count++] = entry;
            left--;
        } else
            *to++ = entry;
    }
    missile_count = left;

    while (hit_count > 0) {
        entry = hits[--hit_count];
        slot = entry.motion & LIST_SLOT_MASK;
        spell_caster = missile_slot_params[slot].caster;
        spell_power = missile_slot_params[slot].power;
        program = missile_spell_nodes[slot];
        direction = (entry.motion >> 4) & DIRECTION_MASK;
        missile_back_direction = direction ^ DIRECTION_OPPOSITE;
        run_spell_triggered(program->runes, (uint8_t)(entry.cell_xy >> 4), (uint8_t)(entry.cell_xy & CELL_LOW_NIBBLE), direction);
        release_program(&missile_spell_nodes[slot], program);
    }
}

/* 86c8 Direction 0-7 (in both nibbles) from one cell to another; between axis and diagonal the choice is random */
TargetDirection direction_to_target(uint16_t from_cell, uint16_t to_cell)
{
    TargetDirection result;
    CellDistance distance;
    Cell from, to;
    uint8_t group, smaller, larger, chance;

    result.direction = DIRECTION_NONE;
    result.same_cell = true;
    if (from_cell == to_cell)
        return result;
    from.x = LOW(from_cell);
    from.y = HIGH(from_cell);
    to.x = LOW(to_cell);
    to.y = HIGH(to_cell);
    distance = manhattan_distance(from, to);
    if (distance.rows == 0)
        group = TABLE_HORIZONTAL;
    else if (distance.columns == 0)
        group = 0;
    else if (distance.columns == distance.rows)
        group = TABLE_DIAGONAL;
    else {
        if (distance.columns < distance.rows) {
            group = 0;
            smaller = distance.columns;
            larger = distance.rows;
        } else {
            group = TABLE_HORIZONTAL;
            smaller = distance.rows;
            larger = distance.columns;
        }
        chance = BYTE_MAX;
        do {
            chance >>= 1;
            larger >>= 1;
        } while (smaller < larger);
        if (chance >= random_byte())
            group = TABLE_DIAGONAL;
    }
    result.direction = direction_nibble_table[group + distance.signs];
    result.same_cell = (result.direction & SIGN_BIT) != 0;
    return result;
}

/* 8709 Starts a coloured flash on a cell, at most two per cell, with its sound */
void add_tile_effect(uint8_t cell_xy, uint8_t kind)
{
    uint16_t index = effect_flash_count + 1;
    uint16_t i;
    uint8_t same_cell = 0;
    uint8_t frame;
    uint8_t sound;

    if (index != 0) {
        if (LOW(index) >= SPELL_LIST_MAX)
            return;
        for (i = 0; i < index; i++)
            if (effect_flashes[i].cell_xy == cell_xy && ++same_cell == 2)
                return;
    }
    effect_flash_count = index;
    frame = effect_start_frame[kind];
    effect_flashes[index].cell_xy = cell_xy;
    effect_flashes[index].frame = frame;
    sound = SFX_BURST;
    if ((frame & FLASH_FRAME_MASK) != 8) {
        sound = random_byte() & SFX_EFFECT_FLASH_MASK;
        if (sound == 0)
            sound = SFX_FLASH_8FRAME_3;
    }
    play_sound_effect(sound);
}

/* 8765 Puts a continuous spell on a cell in place of an older one; a full list loses its oldest entry (moved within `segment`).
   Result: the direction in which the rune program goes on. Original bug: ending an older spell overwrites DL, the direction, with the
   list offset of that spell */
uint8_t add_continuous_segment(uint8_t cell_xy, uint8_t slot, uint8_t direction, Segment segment)
{
    ContinuousSpell far *to = FARPTR(ContinuousSpell, segment, DATA_OFFSET(continuous_spell_list));
    NEAR_PTR(SpellProgram) *oldest;
    ContinuousSpell *ended;
    uint16_t index;
    int16_t i;

    ended = end_continuous_spells(cell_xy);
    if (ended != 0)
        direction = LOW(DATA_OFFSET(ended));
    index = continuous_spell_count + 1;
    if (index >= SPELL_LIST_MAX) {
        oldest = &continuous_spell_nodes[continuous_spell_list[0].slot & LIST_SLOT_MASK];
        for (i = 0; i < SPELL_LIST_LAST; i++)
            to[i] = continuous_spell_list[i + 1];
        release_program(oldest, *oldest);
        index = SPELL_LIST_LAST;
    }
    continuous_spell_count = index;
    continuous_spell_list[index].cell_xy = cell_xy;
    continuous_spell_list[index].slot = slot;
    return direction;
}

void add_continuous_spell(uint8_t cell_xy, uint8_t slot)
{
    add_continuous_segment(cell_xy, slot, 0, SEG_DATA);
}

/* 87af Every second frame one of the 16 continuous programs has its turn and is cast on all its cells */
void update_continuous_spells(void)
{
    uint16_t entries = continuous_spell_count + 1;
    ContinuousSpell *entry = continuous_spell_list;
    SpellProgram *program;
    uint8_t phase;
    uint8_t slot;

    if (entries == 0)
        return;
    phase = frame_counter & CONTINUOUS_PERIOD_MASK;
    if (phase & 1)
        return;
    slot = (uint8_t)(CONTINUOUS_LAST_OFFSET - phase) >> 1;
    program = continuous_spell_nodes[slot];
    if (program == NO_PROGRAM)
        return;
    spell_power = continuous_spell_params[slot].power;
    spell_caster = continuous_spell_params[slot].caster;
    for (; entries != 0; entries--, entry++)
        if (entry->slot == slot)
            run_spell_triggered(program->runes, (uint8_t)(entry->cell_xy >> 4), (uint8_t)(entry->cell_xy & CELL_LOW_NIBBLE), 0);
}
