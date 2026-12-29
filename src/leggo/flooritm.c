/* Items on the floor. The store holds one FloorRecord per visited room, each with a FloorPile per cell; */
/* the record of the current room is always the last one, at floor_items_size. */
#include "leg.h"

/* Record at an offset of the store */
#define RECORD_AT(offset) ((FloorRecord *)(floor_items_db + (offset)))
/* Record that contains these piles */
#define RECORD_OF(piles) ((FloorRecord *)((piles) - FLOOR_RECORD_HEADER))
#define LAST_ENTRY(items) ((items)[-1])         /* FloorPile.last_entry, seen from the first item of the pile */

/* Copies from the first word to the last, so data may move to a lower address */
static void copy_words(uint16_t far *to, uint16_t far *from, uint16_t count)
{
    while (count-- != 0)
        *to++ = *from++;
}

/* 5cc5 Moves the last item of a pile into the last empty place of the inventory, where it becomes the held item.
   Gold needs no place; its number is left in last_item_taken */
PickupResult pick_up_floor_item(uint8_t cell_xy, HeroRecord *hero)
{
    FloorPileLookup pile = floor_find_pile(cell_xy);
    uint8_t *items;
    Offset entry_offset;
    int16_t place;

    if (!pile.found)
        return PICKUP_NO_PILE;
    items = pile.piles + pile.pile_offset + 2;
    entry_offset = LAST_ENTRY(items) * 2;
    last_item_taken = items[entry_offset];
    if (last_item_taken != ITEM_BAG_OF_GOLD) {
        for (place = INVENTORY_LAST; hero->inventory[place] != ITEM_NONE; place--)
            if (place == 0)
                return PICKUP_INVENTORY_FULL;
        hero->inventory[place] = last_item_taken;
        hero->held_index = place;
    }
    floor_pile_take_one(pile.pile_offset, pile.piles, items, entry_offset);
    return PICKUP_TAKEN;
}

/* 5d0d Takes one of the items of an entry; the last one removes the entry */
void floor_pile_take_one(Offset pile_offset, uint8_t *piles, uint8_t *items, Offset entry_offset)
{
    FloorItem *entry = (FloorItem *)(items + entry_offset);

    if (--entry->count == 0)
        floor_pile_remove_entry(pile_offset, piles, items, entry_offset);
}

/* 5d13 Deletes an entry of a pile, or the whole pile if it is the only one, and closes the gap */
void floor_pile_remove_entry(Offset pile_offset, uint8_t *piles, uint8_t *items, Offset entry_offset)
{
    FloorRecord *record = RECORD_OF(piles);
    uint8_t *gap;
    uint16_t gap_size;

    if (LAST_ENTRY(items)-- == 0) {
        gap = piles + pile_offset;
        gap_size = sizeof(FloorPile);
    } else {
        gap = items + entry_offset;
        gap_size = sizeof(FloorItem);
    }
    record->size -= gap_size;
    copy_words((uint16_t *)gap, (uint16_t *)(gap + gap_size), ((uint8_t *)record + record->size - gap) / 2);
}

/* 5d41 Deletes the oldest rooms from the store until there is space again; rooms with keys, crystals or corpses are kept */
void floor_store_make_space(void)
{
    Offset offset, end;
    uint16_t record_size;

    for (;;) {
        end = floor_items_size + RECORD_AT(floor_items_size)->size;
        if (end < FLOOR_STORE_LIMIT)
            return;
        for (offset = 0; ; offset += RECORD_AT(offset)->size) {
            if (offset >= floor_items_size)
                return;                                 /* nothing left to delete */
            if (floor_record_find_item(ITEM_FIRST_QUEST, ITEM_LAST_QUEST_PLUS_1, offset, floor_items_db).not_found)
                break;
        }
        record_size = RECORD_AT(offset)->size;
        floor_items_size -= record_size;
        copy_words((uint16_t *)RECORD_AT(offset), (uint16_t *)RECORD_AT(offset + record_size), (uint16_t)(end - offset - record_size) / 2);
    }
}

/* 5d93 Looks in one record for an item first_item <= item < end_item; returns the cell of the pile */
FloorItemSearch floor_record_find_item(uint8_t first_item, uint8_t end_item, Offset record_offset, uint8_t *store)
{
    FloorItemSearch search;
    FloorRecord *record = (FloorRecord *)(store + record_offset);
    uint8_t *pos = (uint8_t *)(record + 1);
    uint8_t *end = (uint8_t *)record + record->size;
    FloorItem *item;
    int16_t left;

    search.cell_xy = 0;
    search.found = false;
    search.not_found = true;
    while (pos < end) {
        search.cell_xy = ((FloorPile *)pos)->cell_xy;
        item = &((FloorPile *)pos)->first_item;
        for (left = ((FloorPile *)pos)->last_entry + 1; left != 0; left--, item++)
            if (item->item >= first_item && item->item < end_item) {
                search.found = true;
                search.not_found = false;
                return search;
            }
        pos = (uint8_t *)item;
    }
    return search;
}

/* 5dc4 Adds an item to a pile of the current room, as its last entry. If the pile has the item already, that entry
   moves to the end with a higher count */
void floor_add_item(uint8_t cell_xy, uint8_t item, uint8_t count)
{
    FloorPileLookup pile;
    FloorPile *new_pile;
    FloorItem *entry;
    FloorRecord *record;
    uint8_t *items;
    uint16_t *from;
    int16_t entry_offset;
    uint16_t words;

    floor_store_make_space();
    pile = floor_find_pile(cell_xy);
    record = RECORD_OF(pile.piles);
    if (!pile.found) {
        record->size += sizeof(FloorPile);
        new_pile = (FloorPile *)(pile.piles + pile.pile_offset);
        new_pile->cell_xy = cell_xy;
        new_pile->last_entry = 0;
        new_pile->first_item.item = item;
        new_pile->first_item.count = count;
        return;
    }

    items = pile.piles + pile.pile_offset + 2;
    for (entry_offset = LAST_ENTRY(items) * 2; entry_offset >= 0; entry_offset -= sizeof(FloorItem)) {
        entry = (FloorItem *)(items + entry_offset);
        if (entry->item == item) {
            count += entry->count;
            if (LAST_ENTRY(items) == 0) {
                entry->count = count;
                return;
            }
            floor_pile_remove_entry(pile.pile_offset, pile.piles, items, entry_offset);
            break;
        }
    }

    /* Makes room behind the last entry. The word behind the record is moved as well, one more than needed */
    from = (uint16_t *)((uint8_t *)record + record->size);
    record->size += sizeof(FloorItem);
    entry = (FloorItem *)items + ++LAST_ENTRY(items);
    for (words = from - (uint16_t *)entry + 1; words != 0; words--, from--)
        from[1] = from[0];
    entry->item = item;
    entry->count = count;
}

/* 5e3b Finds the pile on a cell of the current room; if there is none, the offset is the end of the piles */
FloorPileLookup floor_find_pile(uint8_t cell_xy)
{
    FloorPileLookup lookup;
    FloorRecord *record = RECORD_AT(floor_items_size);
    FloorPile *pile;
    uint16_t piles_size = record->size - FLOOR_RECORD_HEADER;

    lookup.piles = (uint8_t *)(record + 1);
    lookup.pile_offset = 0;
    lookup.found = false;
    while (lookup.pile_offset < piles_size) {
        pile = (FloorPile *)(lookup.piles + lookup.pile_offset);
        if (pile->cell_xy == cell_xy) {
            lookup.found = true;
            break;
        }
        lookup.pile_offset += pile->last_entry * sizeof(FloorItem) + sizeof(FloorPile);
    }
    return lookup;
}

/* 5e6b Makes the record of the room just entered the last one of the store, or appends an empty one */
void floor_open_room_record(void)
{
    uint8_t map_xy = (uint8_t)((room_map_x << 4) | room_map_y);
    uint8_t dungeon_and_level = (uint8_t)((dungeon_index << 4) | dungeon_level);
    uint16_t old_size = floor_items_size;
    uint16_t far *buffer = FARPTR(uint16_t, SEG_BACK_BUFFER, 0);
    FloorRecord *record;
    Offset offset;
    uint16_t record_size, tail_size;

    for (offset = 0; offset < old_size; offset += record->size) {
        record = RECORD_AT(offset);
        if (record->map_xy == map_xy && record->dungeon_level == dungeon_and_level) {
            record_size = record->size;
            floor_items_size -= record_size;
            copy_words(buffer, (uint16_t *)record, record_size / 2);
            tail_size = old_size - offset - record_size;
            if (tail_size != 0) {
                copy_words((uint16_t *)record, (uint16_t *)RECORD_AT(offset + record_size), tail_size / 2);
                copy_words((uint16_t *)RECORD_AT(floor_items_size), buffer, record_size / 2);
            }
            return;
        }
    }
    record = RECORD_AT(offset);
    record->map_xy = map_xy;
    record->dungeon_level = dungeon_and_level;
    record->size = FLOOR_RECORD_HEADER;
}

/* 5ee8 Forgets the items on the wilderness battlefield; the other records pass through the back buffer */
void floor_purge_wilderness(void)
{
    uint16_t far *buffer = FARPTR(uint16_t, SEG_BACK_BUFFER, 0);
    FloorRecord *record;
    Offset offset;
    uint16_t kept_size = 0;

    if (floor_items_size == 0)
        return;
    offset = 0;
    do {
        record = RECORD_AT(offset);
        if (record->dungeon_level != FLOOR_KEY_WILDERNESS) {
            copy_words(buffer + kept_size / 2, (uint16_t *)record, record->size / 2);
            kept_size += record->size;
        }
        offset += record->size;
    } while (offset < floor_items_size);
    floor_items_size = kept_size;
    copy_words((uint16_t *)floor_items_db, buffer, kept_size / 2);
}
