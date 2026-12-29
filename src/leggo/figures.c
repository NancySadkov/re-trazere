/* Pictures in the dungeon room: items on the floor, heroes and monsters, bursts, continuous spells, missiles, retreat sign;
   loading of the figure sprites. Room cells are shown isometrically: x = 16 * (cell x - cell y), y = 8 * (cell x + cell y). */
#include "leg.h"

/* 0feb Draws all items on the floor of the room into the background picture */
void draw_floor_items(void)
{
    uint8_t *next = (uint8_t *)floor_items_db + floor_items_size;
    FloorPile *pile;
    FloorItem *entry;
    ItemType *type;
    int16_t bytes_left;
    int16_t entries_left;
    int16_t cell_x, cell_y;
    Offset image;
    uint8_t icon;
    uint8_t rows;

    bytes_left = ((FloorRecord *)next)->size - sizeof(FloorRecord);
    next += sizeof(FloorRecord);
    while (bytes_left != 0) {
        pile = (FloorPile *)next;
        cell_x = pile->cell_xy >> 4;
        cell_y = pile->cell_xy & CELL_LOW_NIBBLE;
        entry = &pile->first_item;
        for (entries_left = pile->last_entry; entries_left >= 0; entries_left--) {
            type = &item_types[entry->item];
            select_colour_map(type->colour_map);
            icon = type->icon & WITHOUT_SIGN_BIT;
            image = floor_item_image_offsets[icon];
            rows = (uint16_t)(floor_item_image_offsets[icon + 1] - image) / FLOOR_ITEM_ROW_BYTES;
            blit3_es((cell_x + cell_y) * 8 + ROOM_ORIGIN_Y + ((uint8_t)(FLOOR_ITEM_CELL_ROWS - rows) >> 1), 0,
                     (cell_x - cell_y) * CELL_HALF_WIDTH + FLOOR_ITEM_X, 1, rows, FARPTR(uint8_t, SEG_TILES, FLOOR_ITEM_IMAGES + image), work_buffer_segment);
            entry++;
        }
        bytes_left -= (uint8_t *)entry - next;
        next = (uint8_t *)entry;
    }
}

/* 109a Draws a hero (object f0h-f3h) or monster (f4h-ffh): hidden ones in the shadow colours; hidden ones and those with
   an armed teleport with a flashing outline */
void draw_actor_sprite(uint16_t object_code)
{
    uint16_t actor_index = object_code - OBJ_ACTOR;
    Actor *actor;
    Monster *monster;
    MonsterStats *stats;
    ColourMap *colours;
    uint8_t colour_index;
    uint8_t flags;
    uint8_t size_class;
    uint16_t bank;
    Segment segment;
    uint8_t frame;
    int16_t far *offsets;
    uint8_t *outline_colours;
    int16_t x, y;
    ImageOffset image;

    if (LOW(actor_index) >= ACTOR_FIRST_MONSTER) {
        monster = figure_pointers[actor_index];
        if (monster == NO_ADDRESS(Monster))
            return;
        actor = (Actor *)monster;
        stats = monster->stats;
        segment = save_block_segment;
        bank = (actor_index << 1 & KEEP_HIGH_BYTE) | stats->sprite_bank;      /* high byte: see draw_room */
        size_class = monster_sprite_files[bank];
        if (size_class > SIZE_CLASS_HERO)
            size_class = SIZE_CLASS_HERO;
        colour_index = stats->colour_map;
        flags = monster->flags & ACTOR_FLAGS_DRAWN;
        if (stats->entered_room != ROOM_ENTERED)
            flags |= ACTOR_TURNED_BACK;
        colours = monster_colour_maps;
    } else {
        actor = (Actor *)get_hero_by_index(actor_index);
        segment = SEG_HERO_SPRITES;
        flags = actor->flags;
        size_class = SIZE_CLASS_HERO;
        colours = (ColourMap *)hero_colour_maps;
        bank = actor_index;
        colour_index = actor_index;
    }
    if (flags & ACTOR_HIDDEN) {
        colours = (ColourMap *)shadow_palette;
        colour_index = 0;
    }
    select_colour_map_from(colour_index, colours);

    frame = actor->sprite_frame;
    if (flags & ACTOR_TURNED_BACK)
        frame ^= 2;
    offsets = FARPTR(int16_t, SEGMENT_OF(actor_offset_tables), actor_offset_tables[size_class] + frame * 4);
    x = (actor->cell.x - actor->cell.y) * CELL_HALF_WIDTH + ROOM_ORIGIN_X + offsets[0];
    y = (uint8_t)(actor->cell.x + actor->cell.y) * 8 + ACTOR_ORIGIN_Y + offsets[1];
    image = bank * HERO_BANK_BYTES + (uint8_t)(frame * 4) * SPRITE_FRAME_UNIT;

    if (flags & ACTOR_TELEPORT)
        outline_colours = teleport_outline_cycle;
    else if (flags & ACTOR_HIDDEN)
        outline_colours = hidden_outline_cycle;
    else {
        draw_sprite32(y, x, image, segment);
        return;
    }
    outline_colour_bits = outline_colours[frame_counter & OUTLINE_CYCLE_MASK];
    expand_end_or_outline_hook = OPCODE_NOP;
    draw_sprite32(y, x, image, segment);
    expand_end_or_outline_hook = OPCODE_RET;
}

/* 1182 Next picture of every burst; bursts end at frame 8 or 12 */
void advance_burst_effects(void)
{
    uint16_t last = effect_flash_count;
    uint16_t flashes = last + 1;
    EffectFlash *source = effect_flashes;
    EffectFlash *target = effect_flashes;
    EffectFlash flash;
    uint8_t frame;

    if (flashes == 0)
        return;
    do {
        flash = *source++;
        flash.frame++;
        *target++ = flash;
        frame = flash.frame & CELL_LOW_NIBBLE;
        if (frame == FLASH_LAST_FRAME_A || frame == FLASH_LAST_FRAME_B) {
            last--;
            target--;
        }
    } while (--flashes != 0);
    effect_flash_count = last;
}

/* 11b3 Draws burst n (object 10h + n); its frame byte holds colours and picture */
void draw_burst_effect(uint16_t object_code)
{
    EffectFlash *flash = &effect_flashes[object_code - OBJ_EFFECT_FLASH];
    int16_t cell_x = flash->cell_xy >> 4;
    int16_t cell_y = flash->cell_xy & CELL_LOW_NIBBLE;
    int16_t y = (cell_x + cell_y) * 8 + ACTOR_ORIGIN_Y;
    int16_t frame = flash->frame & CELL_LOW_NIBBLE;

    if (y < 0)
        return;
    select_colour_map_from(flash->frame >> 4, burst_colour_maps);
    blit3(y, (cell_x - cell_y) * CELL_HALF_WIDTH + ROOM_ORIGIN_X, 2, burst_frame_heights[frame],
          FARPTR(uint8_t, SEG_TILES, BURST_IMAGES + burst_frame_offsets[frame]));
}

/* Index of the colours of a spell: its effect, with or without the mark 80h of continuous spells */
static uint8_t spell_colour_index(SpellProgram *program)
{
    uint8_t effect = program->runes[0];

    if (!(effect & SIGN_BIT))
        effect -= RUNE_DAMAGE;
    return effect & RUNE_LAST;
}

/* 1215 Draws continuous spell n (object 40h + n) at a screen offset, 4 pictures */
void draw_stationary_spell(uint16_t object_code, Offset screen_offset)
{
    uint16_t index = object_code - OBJ_STATIONARY_SPELL;
    uint16_t frame;

    select_colour_map_from(spell_colour_index(continuous_spell_nodes[index]), stationary_spell_colour_maps);
    frame = (index + frame_counter) & 3;
    if (screen_offset < stationary_spell_heights[frame])
        return;
    blit3_aligned(LOW(SPELL_IMAGE_DIMS), HIGH(SPELL_IMAGE_DIMS), FARPTR(uint8_t, SEG_TILES, SPELL_IMAGES + frame * 2 * SPELL_IMAGE_BYTES),
                  FARPTR(PlanarWords, draw_target_segment, screen_offset - stationary_spell_heights[frame]));
}

/* 125c Draws missile n (object 50h + n) if it is over the floor */
void draw_spell_missile(uint16_t object_code)
{
    MissileEntry *missile = &missile_list[object_code - OBJ_MISSILE];
    int16_t cell_x = missile->cell_xy >> 4;
    int16_t cell_y = missile->cell_xy & CELL_LOW_NIBBLE;
    uint8_t motion = missile->motion;
    uint16_t half_step;
    int16_t x, y;

    if (cell_x >= ROOM_SIZE || cell_y >= ROOM_SIZE)
        return;
    select_colour_map_from(spell_colour_index(missile_spell_nodes[motion & CELL_LOW_NIBBLE]), missile_colour_maps);
    half_step = (motion >> 4 & 7) * 2 + (motion >> 7);
    x = (cell_x - cell_y) * CELL_HALF_WIDTH + ROOM_ORIGIN_X + missile_half_step_x[half_step];
    y = (cell_x + cell_y) * 8 + MISSILE_ORIGIN_Y + missile_half_step_y[half_step];
    if (y < 0)
        return;
    blit3(y, x, LOW(MISSILE_IMAGE_DIMS), HIGH(MISSILE_IMAGE_DIMS), FARPTR(uint8_t, SEG_TILES, MISSILE_IMAGES + half_step * 2 * MISSILE_IMAGE_BYTES));
}

/* Loads four files SPIT\Mnn.PAC and draws the status strip again */
static void load_sprite_files(uint8_t *file_numbers, Segment segment)
{
    int16_t bank;

    for (bank = 3; bank >= 0; bank--) {
        *(uint16_t *)&sprite_file_name[6] = byte_to_hex(file_numbers[bank]).text;
        load_packed_file((char *)sprite_file_name, FARPTR(uint8_t, segment, bank * HERO_BANK_BYTES));
    }
    clear_back_buffer();
    draw_status_strip();
}

/* 12ed Sprites of the heroes, M1A-M1D or the other pictures M1E-M21 */
void load_party_sprites(void)
{
    int16_t hero_index;

    for (hero_index = HERO_COUNT - 1; hero_index >= 0; hero_index--)
        party_sprite_files[hero_index] = hero_index + HERO_SPRITE_FILE_FIRST +
            ((heroes[hero_index].misc_flags & MISC_ALTERNATE_PICTURE) ? HERO_SPRITE_FILE_ALTERNATE : 0);
    load_sprite_files(party_sprite_files, SEG_HERO_SPRITES);
}

/* 1316 Sprites of the four monster kinds of the level */
void load_monster_sprites(void)
{
    require_dungeon_disk();
    load_sprite_files(monster_sprite_files, save_block_segment);
}

/* 1350 Flickering sign and alarm while the party retreats */
void animate_retreat_icon(void)
{
    if (!(room_state_flags & ROOM_PARTY_RETREATING))
        return;
    if ((random_byte() & 3) == 0)
        play_sound_effect(SFX_RETREAT_ALARM);
    if (frame_counter & 1)
        blit4_masked(RETREAT_ICON_A_Y, RETREAT_ICON_X, LOW(RETREAT_ICON_A_DIMS), HIGH(RETREAT_ICON_A_DIMS),
                     FARPTR(uint8_t, SEG_TILES, RETREAT_ICON_A_IMAGE));
    if (random_byte() & SIGN_BIT)
        blit4_masked(RETREAT_ICON_B_Y, RETREAT_ICON_X, LOW(RETREAT_ICON_B_DIMS), HIGH(RETREAT_ICON_B_DIMS),
                     FARPTR(uint8_t, SEG_TILES, RETREAT_ICON_B_IMAGE));
}
