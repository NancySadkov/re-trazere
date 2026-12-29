"""Scenarios spell_*: every rune alone and in chains, cast by the Runemaster in the arena of gen_common.py.
Sound type 4 (no driver) where an effect rune stands behind another group of effects: there the original writes into the sound driver and hangs."""
import random
from gen_common import *
R = RUNEMASTER; M = lambda i, f: S.mon(i, f)
EFFECTS = RUNES[4:]

def test(text, *runes, target=None, mons=({},), cells=((2, 7), (4, 7), (6, 7), (4, 5)), wait=3, special={}, before=(), **heroes):
    """one spell: monsters default to the cell in front of the Runemaster, who looks north from (4, 5)"""
    S.note(f'{text}: ' + ' '.join(runes)); l = [dict(dict(x=4, y=4, hp=250), **m) for m in mons]
    S.floor(special).heroes(cells, **heroes).monsters(*l).room(); S.poke('selected_hero', R); S.spell(0, *runes); S.add(*before); S.key('1')
    if target: S.wait(1).click(*target)
    S.wait(wait)
    return S

def effects():
    global S
    S = Scenario('spell_effects', 'each of the 12 effect runes on a monster, a protected one, on the Runemaster himself and on an empty cell'); S.dungeon(every=2)
    changed = dict(damage=('hp', '<', 250), healing=('hp', '>', 100), dispell=('flags', '==', 0), speed=('flags', '&', HASTE), paralyze=('paralysing_hero', '==', R), antimage=('flags', '&', ANTIMAGE),
                   thrall=('controller', '==', R), make_weapon=('hp', '==', 250), teleport=('flags', '&', TELEPORT), regeneration=('flags', '==', 0), vivify=('hp', '==', 250))
    for e in EFFECTS:
        test('on a monster', 'forward', e, mons=[dict(hp=100 if e == 'healing' else 250, hp_max=250, flags=HASTE | ANTIMAGE | THRALL | PHANTOM if e == 'dispell' else 0, delay=60 if e == 'teleport' else FROZEN)])
        if e == 'disrupt': S.expect('monster_actors[0]', '==', 0xffff)
        else: f, op, v = changed[e]; S.expect(M(0, f), op, v)
        test('on a monster with Antimage that is no common one', 'forward', e, mons=[dict(hp=40, flags=ANTIMAGE, vulnerable=0, rank=1, colour=0x8b)])
        if e in ('damage', 'disrupt'): S.expect(M(0, 'hp'), '==', 40)
    S.shot('monsters'); S.save()

    S = Scenario('spell_self', 'each effect rune on heroes: the Runemaster himself, all neighbours by Surround, with Antimage, strong constitution'); S.dungeon(every=2)
    near = ((3, 4), (5, 5), (4, 6), (4, 5))
    want = dict(damage=('hp', '<', 300), healing=('hp', '>', 30), dispell=('flags', '==', 0), speed=('flags', '&', HASTE), antimage=('flags', '&', ANTIMAGE), teleport=('flags', '&', TELEPORT), regeneration=('flags', '&', 2), make_weapon=('inventory[15]', '==', 0x5c))
    for e in EFFECTS:
        flags = HASTE | ANTIMAGE | TELEPORT | 2 if e == 'dispell' else 0
        test('on himself', e, mons=[], cells=near, hp=30 if e == 'healing' else 300, hp_max=300, flags=flags)
        if e in want: S.expect(f'heroes[3].{want[e][0]}', *want[e][1:])
        test('on the others', 'surround', e, mons=[], cells=near, hp=30 if e == 'healing' else 300, hp_max=300, flags=(flags, flags, ANTIMAGE, 0), constitution=(9, 30, 12, 12))
        if e in ('healing', 'speed', 'antimage', 'teleport', 'regeneration', 'dispell'): S.expect(f'heroes[0].{want[e][0]}', *want[e][1:])
        if e == 'make_weapon': [S.expect(f'heroes[{i}].inventory[15]', '==', 0x59+i) for i in range(3)]
    S.shot('heroes'); S.key('f1'); S.wait(3).shot('berserker'); S.save()

def shapes():
    global S
    S = Scenario('spell_shapes', 'Forward, Surround, Missile and Continuous: targets, walls, borders, furniture, out of range'); S.dungeon()
    ring = [dict(x=3+i % 3, y=3+i//3) for i in range(3)] + [dict(x=3, y=4), dict(x=5, y=4)]
    test('three times forward', 'forward', 'forward', 'forward', 'damage', mons=[dict(y=2)]).expect(M(0, 'hp'), '<', 250)
    test('forward out of the room', *['forward']*7, 'damage')
    test('forward into a wall', 'forward', 'damage', special={(4, 4): 0xc0}, mons=[])
    test('forward on an empty cell', 'forward', 'damage', mons=[dict(x=7, y=2)]).expect(M(0, 'hp'), '==', 250)
    test('around', 'surround', 'damage', mons=[dict(m, y=m['y']+1) for m in ring[:5]], cells=((2, 7), (4, 7), (6, 7), (4, 5))); [S.expect(M(i, 'hp'), '<', 250) for i in range(3)]
    S.shot('surround')
    test('around in a corner', 'surround', 'paralyze', mons=[dict(x=1, y=1)], cells=((2, 7), (4, 7), (6, 7), (1, 2)))
    test('missile straight', 'missile', 'damage', target=(4, 1), mons=[dict(y=2)], wait=2).expect('missile_count', '==', 0); S.shot('missile').wait(7).expect(M(0, 'hp'), '<', 250)
    test('missile with a bend', 'missile', 'damage', target=(6, 1), mons=[dict(x=6, y=1)], wait=11).expect(M(0, 'hp'), '<', 250)
    test('missile diagonal', 'missile', 'damage', target=(7, 2), mons=[dict(x=7, y=2)], wait=9).expect(M(0, 'hp'), '<', 250)
    for x, y in ((8, 8), (1, 8), (1, 1), (1, 5), (8, 5)): test('missile into the other directions', 'missile', 'disrupt', target=(x, y), mons=[], wait=11)
    test('missile on his own cell', 'missile', 'healing', target=(4, 5), hp=20, wait=3)
    test('missile into the void', 'missile', 'damage', target=(4, 1), special={(4, 2): 0}, wait=8, mons=[])
    test('missile through an exit', 'missile', 'damage', target=(5, 0), mons=[], wait=11)
    test('missile then around', 'missile', 'damage', 'surround', 'paralyze', target=(4, 2), mons=ring, wait=10)
    test('missiles all around', 'surround', 'missile', 'damage', mons=ring, wait=1).expect('missile_count', '>=', 5); S.wait(4).shot('surround_missile').wait(6)
    test('missile that starts missiles', 'missile', 'missile', 'surround', 'missile', 'damage', target=(4, 3), mons=ring, wait=16)
    S.save()

    S = Scenario('spell_continuous', 'spells that stay: many cells, replaced, dispelled, stepped on, more than 16 programs and 48 entries, missiles over 48'); S.add('set sound 4'); S.dungeon(every=3)
    test('one cell', 'forward', 'continuous', 'damage', wait=40).expect(M(0, 'hp'), '<', 250); S.expect('continuous_spell_count', '==', 0).shot('one')
    S.spell(0, 'forward', 'dispell').key('1').wait(3).expect('continuous_spell_count', '==', 0xffff)
    test('ring', 'surround', 'continuous', 'paralyze', wait=36).expect('continuous_spell_count', '==', 7); S.shot('ring')
    S.note('replaced by other ones, until all 16 programs are used')
    for i in range(18): S.spell(0, 'surround' if i % 3 == 0 else 'forward', *['forward']*(i % 4), 'continuous', EFFECTS[(5*i) % 11], 'healing').poke('heroes[3].facing', i & 3).key('1').wait(3)
    S.wait(34).shot('many')
    test('missile leaves a ring', 'missile', 'surround', 'continuous', 'healing', target=(6, 3), mons=[dict(x=6, y=3, hp=50, hp_max=250)], wait=11).expect('continuous_spell_count', '>=', 5); S.shot('missile_ring').wait(33)
    S.note('overflow of the list of continuous spells')
    for x, y in ((2, 2), (5, 2), (7, 5), (2, 5), (5, 7), (7, 7), (4, 4), (7, 2)):
        S.poke('heroes[3].cell', x | y << 8).poke('heroes[3].delay', 0).spell(0, 'continuous', 'speed', 'surround', 'continuous', 'antimage').key('1').wait(3)
    S.shot('overflow').wait(30)
    S.note('overflow of the list of missiles')
    test('missiles', 'surround', 'missile', 'surround', 'missile', 'paralyze', mons=[dict(x=3+i % 3, y=2+i//3) for i in range(8)], wait=1)
    for i in range(8): S.poke('heroes[3].delay', 0).key('1').wait(1)
    S.wait(20).save()

def vivify():
    global S
    S = Scenario('spell_vivify', 'Vivify on corpses of all four heroes, on other piles and empty cells, with runes behind it'); S.add('set sound 4'); S.dungeon(every=2)
    def corpse(i, x, y, *more):
        S.poke(f'heroes[{i}].cell', 0x8000 | x | 0x80 | y << 8).poke(f'heroes[{i}].hp', 0).poke(f'heroes[{i}].delay', 0xff)
        for it in more + (0x99+i,): S.add(f'call floor_add_item cell_xy={x << 4 | y:#x} item={it:#x} count=1', 'wait 1')
    for i in range(3):
        cells = [(2, 7), (4, 7), (6, 7), (4, 5)]; cells[i] = None
        test('nobody there', 'forward', 'vivify', mons=[], cells=cells); corpse(i, 4, 4, *((0x5d, 0x42)[:i])); S.poke('dead_heroes_mask', 1 << i); S.shot(f'corpse{i}')
        S.poke('heroes[3].delay', 0).key('1').wait(3).expect(f'heroes[{i}].cell', '==', 0x404).expect('dead_heroes_mask', '==', 0).shot(f'alive{i}')
    test('with healing', 'forward', 'vivify', 'healing', 'regeneration', mons=[], cells=((2, 7), (4, 7), None, (4, 5))); corpse(2, 4, 4); S.poke('heroes[3].delay', 0).key('1').wait(3).expect('heroes[2].hp', '>', 0)
    test('the Runemaster by a potion of the Berserker', 'vivify', mons=[], cells=((2, 7), (4, 7), (6, 7), None)); corpse(3, 2, 6); S.poke('dead_heroes_mask', 8).poke('selected_hero', 0).poke('heroes[0].facing', 0)
    S.poke('heroes[0].inventory[12]', 0x82).poke('heroes[0].equipment[7]', 12).add('click dungeon_hot_areas[4]').wait(4).expect('heroes[3].cell', '<', 0x8000).expect('dead_heroes_mask', '==', 0).expect('heroes[0].inventory[12]', '==', 0).shot('scroll')
    test('under a monster', 'forward', 'vivify', cells=((2, 7), None, (6, 7), (4, 5))); corpse(1, 4, 4); S.poke('heroes[3].delay', 0).key('1').wait(3).expect('heroes[1].hp', '==', 0)
    S.save()

def chains():
    """random programs over all runes, the same in every run"""
    global S
    rnd = random.Random(1992)
    for part in range(3):
        S = Scenario(f'spell_chains{part+1}', 'random programs of 3 to 15 runes with monsters and heroes around'); S.add('set sound 4'); S.dungeon(every=3)
        for n in range(22):
            k = rnd.randint(3, 15); runes = [rnd.choice(RUNES[:4] if rnd.random() < .38 else EFFECTS) for _ in range(k)]
            cells = rnd.sample([(x, y) for x in range(2, 8) for y in range(2, 8)], 12)
            mons = [dict(x=c[0], y=c[1], hp=rnd.choice((20, 80, 300)), flags=rnd.choice((0, 0, ANTIMAGE, HASTE, THRALL, CASTER)), vulnerable=rnd.random() < .7, rank=rnd.randint(0, 3), colour=rnd.randint(0, 207), item=rnd.choice((0xff, 0x44, 0x5d)), delay=rnd.choice((FROZEN, 1, 30))) for c in cells[4:4+rnd.randint(1, 8)]]
            test(f'number {n}', *runes, target=rnd.choice(cells) if runes[0] == 'missile' else None, mons=mons, cells=cells[:4], hp=rnd.choice((40, 200)), hp_max=200, facing=rnd.randint(0, 3), wait=9)
        S.save()

def world():
    global S
    S = Scenario('spell_world', 'spells on tiles with a rune, on a locked door (Make Weapon opens it under the cheat name), on a full list, missiles against furniture'); S.dungeon(every=2)
    for r in range(16): test('rune tile', 'forward', *([RUNES[r]] if r > 3 else []), 'damage', EFFECTS[(r+3) % 12], mons=[], special={(4, 4): 0xb0 + r})
    for flag in (0, 0xff):
        for x, y in ((4, 4), (4, 3)):
            S.poke('door_count', 0).poke('room_doors', 0x44 | 0x5200 | 0x520000)
            test('door', *['forward']*(5-y), 'make_weapon', mons=[], misc_flags=flag)
    S.poke('door_count', 0xffff).poke('trigger_cell_map', *[0]*100).save()
    S = Scenario('spell_furniture', 'missiles in the furnished first room: into chests, plaques, walls and the exits'); S.add('wait 3', 'dungeon 0', 'wait 22', 'key f4', 'wait 2').spell(0, 'missile', 'damage', 'surround', 'paralyze')
    for x, y in ((2, 1), (3, 1), (7, 1), (1, 6), (2, 8), (5, 0), (0, 4), (9, 4), (5, 9)): S.poke('heroes[3].delay', 0).key('1').wait(1).click(x, y).wait(14)
    S.save()

for f in (effects, shapes, vivify, chains, world): f()
