"""Scenarios item_*: all 179 entries of item_types in the inventory, every item with a spell or a power used until it is worn out, every weapon in a fight."""
from gen_common import *
SPELL, POWER = 0x20, 0x30
def kind(i): return ITEMS[i]['flags'] & 0x30
def allowed(i): return [h for h in range(4) if not ITEMS[i]['flags'] >> CLASS[h] & 1]
def user(i, first=RUNEMASTER):
    a = allowed(i); return first if first in a or not a else a[0]
def slot(s, n): return s.add(f'click inventory_hot_areas[0] {10 + 24*(n & 7)} {10 + 24*(n >> 3)}', 'wait idle')
def icon(s, n): return s.add(f'click inventory_hot_areas[{n}]', 'wait idle')
def bare(s, h): return s.poke(f'heroes[{h}].equipment', *[0xff]*9).poke(f'heroes[{h}].selected_slot', 0xff).poke(f'heroes[{h}].held_index', 0xff)

def equip():
    for part in range(3):
        lot = list(range(part*60, min(part*60+60, 179)))
        s = Scenario(f'item_equip{part+1}', f'items {lot[0]:02x}-{lot[-1]:02x} in the inventory: picture, name, equip (or "can not use"), one row taken off again, attributes at the end'); s.add('wait 3', 'dungeon 0', 'wait 22')
        groups = [[], [], [], []]
        for i in lot:
            a = allowed(i) or [0, 1, 2, 3]; groups[min(a, key=lambda h: len(groups[h]) if len(groups[h]) < 15 else 99)].append(i)
        rest = [i for g in groups for i in g[15:]]; groups = [g[:15] for g in groups]
        for g in groups:
            while rest and len(g) < 15: g.append(rest.pop())
        for h in range(4): s.poke(f'heroes[{h}].inventory', *(groups[h] + [0]*(16-len(groups[h])))); bare(s, h)
        s.add('click dungeon_hot_areas[2]', 'wait idle')
        for h in range(4):
            s.note(f'hero {h}: ' + ', '.join(item_name(i) for i in groups[h])); s.add(f'click inventory_hot_areas[{5+h}]', 'wait idle'); s.shot(f'hero{h}')
            for n, i in enumerate(groups[h]):
                slot(s, n); icon(s, 1); c = item_category(i)
                if h in allowed(i) and c and c != 7: s.expect(f'heroes[{h}].equipment[{c}]', '==', n)
                if not allowed(i): s.expect(f'heroes[{h}].equipment[7]', '!=', n)
                if n % 5 == 4: slot(s, n); icon(s, 1)
            s.shot(f'hero{h}_equipped')
        s.add('click inventory_hot_areas[4]'); s.wait(6).save()

    s = Scenario('item_move', 'moving, exchanging, giving away with a full and a free receiver, dropping equipped and other things, vanishing mystic weapons, disk and exit icons'); s.add('wait 3', 'dungeon 0', 'wait 22')
    for h in range(4): bare(s, h)
    s.poke('heroes[0].inventory', 1, 0x43, 0x59, 0x5e, 0x83, 0x84, 0x85, 0x99, 0, 0x17, 0x1d, 0x29, 0x35, 0x73, 0x5d, 0x4b).poke('heroes[1].inventory', *[0x42]*16).poke('heroes[2].inventory', *[0]*16).poke('heroes[0].equipment[0]', 0).poke('heroes[0].equipment[6]', 1).poke('heroes[3].inventory', *[0x42]*12, 0x5f, 0, 0, 0)
    s.add('click dungeon_hot_areas[2]', 'wait idle'); icon(s, 5)
    s.note('exchange an equipped item with another one, then with an empty slot'); slot(s, 0); slot(s, 10); s.expect('heroes[0].equipment[0]', '==', 10); slot(s, 10); slot(s, 8); s.expect('heroes[0].equipment[0]', '==', 8); slot(s, 0); slot(s, 0)
    s.note('to himself, to a full hero, to one with room'); slot(s, 1); icon(s, 5); icon(s, 6); s.expect('heroes[0].inventory[1]', '==', 0x43); icon(s, 7); s.expect('heroes[2].inventory[15]', '==', 0x43).expect('heroes[0].equipment[6]', '==', 0xff)
    slot(s, 2); icon(s, 7); s.expect('heroes[2].inventory[14]', '==', 0).expect('heroes[0].inventory[2]', '==', 0)
    s.note('drop: equipped, a key, a corpse, another thing'); slot(s, 8); icon(s, 2); s.expect('heroes[0].inventory[8]', '==', 1)
    for n in (6, 7, 11, 14): slot(s, n); icon(s, 2); s.expect(f'heroes[0].inventory[{n}]', '==', 0)
    s.note('Craven Image, Holy Relic, a bag of bat wings: only the Runemaster can empty it')
    for n in (4, 5): slot(s, n); icon(s, 1); s.expect(f'heroes[0].inventory[{n}]', '==', 0)
    s.shot('left'); icon(s, 2); icon(s, 1); slot(s, 3); icon(s, 1); s.expect('heroes[0].inventory[3]', '==', 0x5e); slot(s, 3); icon(s, 8); icon(s, 8); slot(s, 12); icon(s, 1); s.expect('heroes[3].inventory[12]', '==', 0); s.add('click inventory_hot_areas[4]'); s.wait(5).shot('floor').save()

def use():
    l = [i for i in range(1, 179) if kind(i) >= SPELL and allowed(i)]; n = (len(l)+3)//4
    for part in range(4):
        lot = l[part*n:part*n+n]; s = Scenario(f'item_use{part+1}', f'using the items with a spell or a power {lot[0]:02x}-{lot[-1]:02x} with a click on their icon; the arena of gen_common.py'); s.add('set sound 4'); s.dungeon(every=2)
        for i in lot:
            h = user(i); c = item_category(i); sp = item_spell(ITEMS[i]['param'] & 31) if kind(i) == SPELL else []
            s.note(f'{i:02x} {item_name(i)}: ' + (' '.join(RUNES[r] for r in sp) or f"power {ITEMS[i]['param'] & 31}"))
            cells = [(2, 6), (6, 6), (4, 7), (4, 5)]; cells[h], cells[3] = cells[3], cells[h]
            s.floor().heroes(cells, hp=100, hp_max=200).monsters(dict(x=4, y=4), dict(x=5, y=4, hp=60), dict(x=3, y=3, hp=200)).room(); bare(s, h)
            s.poke('selected_hero', h).poke(f'heroes[{h}].inventory[3]', i).poke(f'heroes[{h}].equipment[{c}]', 3)
            if c not in (6, 7): s.poke(f'heroes[{h}].selected_slot', c)
            s.add(f'click dungeon_hot_areas[{ {7: 4, 6: 5}.get(c, 6) }]')
            if sp and sp[0] == 2: s.wait(1).click(4, 3)
            s.wait(6)
            if ITEMS[i]['param'] >> 5 < 2 and c == 7: s.expect(f'heroes[{h}].inventory[3]', '==', 0)
            if kind(i) == POWER: s.expect(f'heroes[{h}].' + ('flags', 'flags', 'hp')[ITEMS[i]['param'] & 31], *((('&', PHANTOM), ('!=', 0), ('==', 200))[ITEMS[i]['param'] & 31]))
        s.shot('last').save()

    s = Scenario('item_charges', 'ten things used again and again until the last charge is gone; paralysed or busy heroes can not use them'); s.add('set sound 4'); s.dungeon(every=2)
    for i in (0x02, 0x3f, 0x4d, 0x66, 0x6c, 0xaf, 0x22, 0x26):
        h = user(i); c = item_category(i); s.note(f'{i:02x} {item_name(i)}'); s.floor().heroes(hp=300, hp_max=400).monsters(dict(x=8, y=1)).room(); bare(s, h)
        s.poke('selected_hero', h).poke(f'heroes[{h}].inventory[3]', i).poke(f'heroes[{h}].equipment[{c}]', 3)
        if c not in (6, 7): s.poke(f'heroes[{h}].selected_slot', c)
        for k in range(12):
            s.poke(f'heroes[{h}].delay', 0).add(f'click dungeon_hot_areas[{ {7: 4, 6: 5}.get(c, 6) }]')
            if i == 0x6c: s.wait(1).click(4, 3)
            s.wait(2)
    s.poke('heroes[3].delay', 200).add('click dungeon_hot_areas[4]').wait(2).save()

def weapons():
    w = [i for i in range(0x42, 0x5d)]
    for part in range(2):
        s = Scenario(f'item_weapons{part+1}', 'every weapon in a fight: neighbour, two cells away, five cells away, then the bare hand'); s.add('set sound 4'); s.dungeon(every=3)
        for i in w[part*14:part*14+14] + [0]:
            h = user(i, BERSERKER); s.note(f'{i:02x} {item_name(i)}'); cells = [(1, 8), (8, 8), (8, 7), (7, 8)]; cells[h] = (4, 6)
            for y in (5, 4, 1):
                s.floor().heroes(cells, hp=200, hp_max=200).monsters(dict(x=4, y=y, hp=250, level=1)).room(); bare(s, h); s.poke('selected_hero', h).poke(f'heroes[{h}].inventory[3]', i)
                if i: s.poke(f'heroes[{h}].equipment[6]', 3)
                s.poke(f'heroes[{h}].attack_bonus', 200).strike(h).wait(9).strike(h).wait(9)
                if y == 5: s.expect(s.mon(0, 'hp'), '<', 250)
        s.shot('last').save()

def worn():
    s = Scenario('item_wear', 'charges: seven, two, the last one; a worn item vanishes, the song of a worn instrument ends; powers that no item has'); s.dungeon(every=2)
    for i, h in ((0x3f, 0), (0x0c, 0), (0xaf, 1), (0x4d, 3)):
        c = item_category(i); s.note(f'{i:02x} {item_name(i)} with two charges'); s.floor().heroes(hp=300, hp_max=400).monsters().room(); bare(s, h)
        s.poke('selected_hero', h).poke(f'heroes[{h}].inventory[3]', i).poke(f'heroes[{h}].equipment[{c}]', 3).poke('active_song', 8 if i == 0xaf else 0xff)
        if c != 6: s.poke(f'heroes[{h}].selected_slot', c)
        s.poke(f'item_types[{i}].param', 0x40 | ITEMS[i]['param'] & 31)
        for k in range(24): s.poke(f'heroes[{h}].delay', 0).add(f'click dungeon_hot_areas[{5 if c == 6 else 6}]').wait(1)
    for f in ('luck_plus_one', 'luck_plus_three', 'nothing', 'unused_six', 'unused_seven', 'full_heal_entry'):
        s.add(f'call item_effect_{f}' + ('' if f in ('nothing', 'unused_six', 'unused_seven') else ' hero=0x4')).wait(1)
    s.expect('heroes[0].luck', '==', 10).expect('heroes[0].hp', '==', 400).save()

    s = Scenario('item_drop', 'dropping keys, corpses, gold and mystic weapons in a dungeon, on a battlefield and in town'); inv = (0x86, 0x99, 0x5d, 0x5a, 0x43, 0x93, 0x9c, 0x84)
    def drop():
        s.poke('heroes[0].inventory', *inv, *[0]*8); bare(s, 0); icon(s, 5)
        for n in range(8): slot(s, n); icon(s, 2)
        s.shot(f'left{len(s.l)}').add('click inventory_hot_areas[4]').wait(4)
    s.dungeon(); s.floor().heroes().monsters().room(); s.wait(1).add('click dungeon_hot_areas[2]', 'wait idle'); drop(); s.expect('heroes[0].inventory[0]', '==', 0).shot('floor')
    s.poke('field_battle_flag', 0x81).wait(1).add('click dungeon_hot_areas[2]', 'wait idle'); drop(); s.expect('heroes[0].inventory[0]', '==', 0x86).expect('dead_heroes_mask', '!=', 0).save()

def classes():
    for part in range(3):
        s = Scenario(f'item_class{part+1}', 'every item that a class may equip, equipped by a hero of that class (the ones item_equip gives to another class), and one that he may not'); s.add('wait 3', 'dungeon 0', 'wait 22')
        lots = []
        for h in range(4):
            # not the bags and lucky charms, which are used up at once
            l = [i for i in range(1, 179) if h in allowed(i) and item_category(i) and not 0x5e <= i <= 0x65 and i not in (0x83, 0x84)]; n = (len(l)+2)//3; l = l[part*n:part*n+n]; lots.append(l + [])
        for r in range((max(map(len, lots))+15)//16):
            for h in range(4):
                g = lots[h][r*16:r*16+16]; s.poke(f'heroes[{h}].inventory', *(g + [0]*(16-len(g)))); bare(s, h)
                for v in ('strength', 'intelligence', 'speed', 'dexterity', 'constitution'): s.poke(f'heroes[{h}].{v}', 12).poke(f'heroes[{h}].{v}_base', 12)
            s.add('click dungeon_hot_areas[2]', 'wait idle')
            for h in range(4):
                g = lots[h][r*16:r*16+16]; s.add(f'click inventory_hot_areas[{5+h}]', 'wait idle')
                for n, i in enumerate(g):
                    s.note(f'{CLASS_NAMES[h]}: {i:02x} {item_name(i)}'); slot(s, n); icon(s, 1)
                    if item_category(i) != 7: s.expect(f'heroes[{h}].equipment[{item_category(i)}]', '==', n)          # things for either hand choose their place
                s.shot(f'r{r}_hero{h}')
            s.add('click inventory_hot_areas[4]').wait(4)
        s.save()
CLASS_NAMES = ('Berserker', 'Troubadour', 'Assassin', 'Runemaster')

def orders():
    s = Scenario('item_orders', 'every class uses the item in the off hand, the weapon and the selected item while he is still busy: the order waits'); s.dungeon()
    for h in range(4):
        a = [i for i in range(1, 179) if h in allowed(i) and kind(i) >= SPELL]
        for area, c in ((4, 7), (5, 6), (6, None)):
            i = next((i for i in a if (item_category(i) == c if c else item_category(i) not in (6, 7))), None)
            if i is None: s.note(f'{CLASS_NAMES[h]}: nothing to use in place {c}'); i = next(x for x in range(1, 179) if h in allowed(x) and item_category(x) == c)
            c = item_category(i); s.note(f'{CLASS_NAMES[h]}: {item_name(i)}'); s.floor().heroes(hp=100, hp_max=200).monsters(dict(x=1, y=1)).room(); bare(s, h)
            s.poke('selected_hero', h).poke(f'heroes[{h}].inventory[3]', i).poke(f'heroes[{h}].equipment[{c}]', 3).poke(f'heroes[{h}].selected_slot', c if area == 6 else 0xff).poke(f'heroes[{h}].delay', 6)
            s.add(f'click dungeon_hot_areas[{area}]').wait(3).poke(f'heroes[{h}].delay', 0).wait(10)
    s.save()

if __name__ == '__main__':
    F = dict(equip=equip, use=use, weapons=weapons, worn=worn, classes=classes, orders=orders)
    for n in sys.argv[1:] or F: F[n]()
