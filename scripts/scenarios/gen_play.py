#!/usr/bin/env python3
"""Plays the original with a simple player and writes what it did: python scripts/scenarios/gen_play.py [NAME..]
  boss_kilijan, boss_unshrine, boss_king   the bosses fought to their death by the game itself: blows, loot, quest steps; then the story goes on
  play_battle                              a battle on the map won by killing everybody, with spells
  play_moonhenge                           on foot from town to MoonHenge, through its rooms with a key to another level and back, a level trained in the guild
The bosses start with the save files of story_NN; heroes get levels and weapons by poke, nothing else."""
import heapq, sys
from gen_dun import *
import gen_story

class Play(Gen):
    def __init__(s, name, text, *options): Live.__init__(s, name, text + '\nwritten by gen_play.py', list(options)); s.entries = 0; s.level = None
    def begin(s):
        """from the inventory that a loaded game shows to the map"""
        s.cmd('wait idle', 'click inventory_hot_areas[4]', 'wait 16', 'click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 3')
    def story(s, f):
        """commands made by gen_story.Part"""
        p = gen_story.Part(1, 'x', ''); p.l = []; p.keep = 'after_' + s.name; f(p); s.cmd(*p.l)
    def heroes(s, level, items, stat=22, hp=400):
        for h in range(4):
            s.cmd(f'poke heroes[{h}].level = {level}', f'poke heroes[{h}].hp = {hp}', f'poke heroes[{h}].hp_max = {hp}', f'poke heroes[{h}].luck = 12', f'poke heroes[{h}].luck_max = 12')
            for f in ('strength', 'dexterity', 'speed', 'constitution', 'intelligence', 'armour'): s.cmd(f'poke heroes[{h}].{f} = {stat}', f'poke heroes[{h}].{f}_base = {stat}')
            if items: s.cmd(f'poke heroes[{h}].inventory[12] = {items[h]:#x}', f'poke heroes[{h}].equipment[6] = 12')
    def arrived(s, d):
        s.cmd('until screen_mode_flags & 0x80 max 60', 'wait 2', f'expect dungeon_index == {d}'); s.until(lambda: not g_absent(s), 30)
    def monsters(s): return [i for i in range(8) if s.get(f'monster_actors[{i}]') != 0xffff]
    def hp(s): return [s.get(f'heroes[{h}].hp') if not s.get(f'heroes[{h}].cell') & 0x8000 else -1 for h in range(4)]
    def monster(s, i): o = s.get(f'monster_actors[{i}]') - off('node_pool'); return s.bytes(f'node_pool+{o}', 16)
    def mcell(s, i): m = s.monster(i); return m[0] << 4 | m[1] if m[0] < 16 else 0xffff
    def stats(s, i): return word(s.bytes(f'node_pool+{word(s.monster(i), 14) - off("node_pool")}', 16), 0)
    def fight(s, limit=2400, rally=40):
        """gather and attack until no monster is left in the room"""
        n = 0; s.cmd('key enter')
        while s.monsters() and n < limit:
            s.until(lambda: not s.monsters(), rally); n += rally
            if n % 120 == 0: print('   ', [hex(s.cell(h) or 0) for h in range(4)], [hex(s.get(f'heroes[{h}].order.action_mode')) for h in range(4)], s.hp(), [(i, hex(s.mcell(i)), s.stats(i)) for i in s.monsters()])
            if s.monsters(): s.cmd('key enter')
        print('  fight', 'won' if not s.monsters() else 'NOT WON', n, s.hp()); return not s.monsters()
    def go(s, c, limit=60):
        s.cmd(click_cell(c)); return s.until(lambda: s.cell(s.get('selected_hero')) == c, limit)
    def take(s, c, item, limit=60):
        """order to take, click on the place; the hero walks there"""
        s.order('take', c); ok = s.until(lambda: s.get('last_item_taken') == item, limit); print('  takes', hex(item), ok, hex(s.cell(0) or 0)); s.cmd(f'expect last_item_taken == {item:#x}', 'wait 3'); return ok
    def hold(s, item):
        """the key into the off hand of the hero who has it, and he leads"""
        h, i = next((h, i) for h in range(4) for i in range(16) if s.get(f'heroes[{h}].inventory[{i}]') == item)
        s.cmd(f'key f{h + 1}', 'wait 2')
        if s.get(f'heroes[{h}].equipment[7]') != i:                 # what is taken goes into the free hand by itself
            held = s.get(f'heroes[{h}].held_index'); s.cmd('click dungeon_hot_areas[2]', 'wait idle')
            for k in ([] if held & 0x80 else [held]) + ([] if held == i else [i]): s.cmd(f'click inventory_hot_areas[0] {k % 8 * 24 + 12} {k // 8 * 24 + 12}', 'wait idle')
            if held == i: s.cmd(f'click inventory_hot_areas[0] {i % 8 * 24 + 12} {i // 8 * 24 + 12}', 'wait idle')
            s.cmd('click inventory_hot_areas[1]', 'wait idle', 'shot equipped', 'click inventory_hot_areas[4]', 'wait 6')
        s.cmd(f'expect heroes[{h}].equipment[7] == {i}')
    def cells(s): return [hex(s.cell(h) or 0) for h in range(4)]
    def unlock(s, item, c, limit=60):
        """the key into the hand, order to open, click on the cell of the locked door"""
        s.hold(item); s.order('open', c); ok = s.until(lambda: not s.locked(c), limit); print('  unlocks', hex(c), ok, s.cells()); s.cmd('wait 30'); print('  door', [hex(x) for x in s.bytes('room_doors', 24)], s.cells(), hex(s.get(f'heroes[{s.get("selected_hero")}].order.action_mode'))); return ok
    def quest(s, c, stage, key=None):
        """walks to the cell of the next quest step, past a locked door"""
        if key: s.hold(key)
        s.order('open', c); h = s.get('selected_hero'); print('  quest', s.until(lambda: s.cell(h) == c or s.get('quest_stage') == L.CONST[stage], 90), hex(s.cell(h) or 0)); s.cmd('wait 4')
        if s.get('quest_stage') != L.CONST[stage]: s.cmd(f'key {KEYS["open"]}', 'wait 1'); print('  goes in', s.go(c, 40))
        s.until(lambda: s.get('quest_stage') == L.CONST[stage], 40); s.cmd('shot step'); s.stage(stage)
    def stage(s, stage): s.cmd(f'expect quest_stage == {stage}')
    def home(s): s.cmd('call leave_dungeon', 'wait 10', 'click town_regions[6]', 'wait 8', 'click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 3')
    def piles(s):
        """[(cell, item)] on the floor of this room"""
        b = s.bytes('floor_items_db', L.SYM['floor_items_db'][3]); o = s.get('floor_items_size'); end = o + word(b, o + 2); r = []; p = o + 4
        while p < end:
            for k in range(b[p+1] + 1): r.append((b[p], b[p+2+2*k]))
            p += 4 + 2*b[p+1]
        return r
def s_out(s): return [c for c in s.reach() if side_of(c) == 0 and s.square() & 15 == 0]     # north of row 0 is the way out
def a_free(s, c): return s.occ(c) == 0 and s.tiles()[index(c)] >= 5
def g_absent(s): return any(s.get(f'heroes[{h}].cell') & 0x80 and not s.get(f'heroes[{h}].cell') & 0x8000 for h in range(4))

PLAYS = {}
def play(f): PLAYS[f.__name__] = f; return f

@play
def boss_kilijan():
    g = Play('boss_kilijan', 'Kilijan is fought to his death in the Dark Tower; his key, the Ancient Staff, the quest step, the thanks of the Ancient', 'set load story_05')
    try:
        g.begin(); g.heroes(6, (0x4f, 0x53, 0x57, 0x4d), 30, 3000); g.story(lambda p: p.town(21).entry('tower', 4, 0x36, 0x61).keys('1').type('kilijan')); g.arrived(2); print(hex(g.cell()), g.monsters())
        print('  leaves', g.leave(0x60, 60)); g.cmd('expect room_map_y == 5', 'wait 8', 'shot kilijan'); g.lines.append('# the plates on the gallery open the way down')
        g.until(lambda: False, 6)
        for c, tile in ((0x06, 0x14), (0x04, 0x12)):
            old = g.occ(tile), g.tiles()[index(tile)]; g.order('push', c); print('  lever', hex(c), g.until(lambda: (g.occ(tile), g.tiles()[index(tile)]) != old, 50), [hex(g.cell(h) or 0) for h in range(4)]); g.cmd('wait 2')
        print('  plate', g.go(0x02), [hex(g.cell(h) or 0) for h in range(4)])
        g.cmd('shot way'); g.fight(); g.cmd('shot dead'); g.cmd('expect monster_actors[0] == 0xffff'); print([(hex(a), hex(b)) for a, b in g.piles()])
        g.take(next(a for a, b in g.piles() if b == 0x8b), 0x8b); g.cmd('shot key'); g.lines.append('# the staff, then the exit with his key')
        g.take(0x61, 0x58); g.cmd('shot staff'); g.quest(0x82, 'QUEST_FAGRANC_LEVEL_4', 0x8b)
        g.home(); g.story(lambda p: p.town(22).add('shot thanks', 'print heroes[0].gold_lo heroes[3].gold_lo').leave_town().save())
        g.save()
    finally: g.close()

@play
def boss_unshrine():
    g = Play('boss_unshrine', 'The lord of the UnShrine is fought to his death with mystic weapons; his key opens the gate to the Dragon Crystal; the quest step; the crystal goes to a keep', 'set load story_10')
    try:
        g.begin(); g.heroes(7, (0x59, 0x5a, 0x5b, 0x5c), 120, 3000)
        g.cmd('poke weekday = 5', 'poke game_hour = 23', 'poke game_minute = 56', 'wait 12', 'expect unshrine_node != 0')
        g.story(lambda p: p.town(23).keys('1').type('tetrahagael').add('wait 3').type('skalet rha').add('wait 3').entry('unshrine', 0, 0x85, 0x58).type('a mystic one')); g.arrived(5); print(g.cells(), g.monsters())
        g.fight(300); print('  leaves', g.leave(0x59, 60)); g.cmd('expect dungeon_level == 1', 'wait 8', 'shot lord'); print(g.cells()); g.fight(); print([(hex(a), hex(b)) for a, b in g.piles()]); g.cmd('shot dead', 'expect monster_actors[0] == 0xffff')
        g.take(next(a for a, b in g.piles() if b == 0x93), 0x93); g.unlock(0x93, 0x57); g.cmd('shot gate'); g.take(0x59, 0x97); g.cmd('shot crystal'); g.quest(0x50, 'QUEST_FAGRANC_LEVEL_7')
        g.home(); g.story(lambda p: p.town(11).keys('3').add('shot miracle').keys('space').leave_town().save()); g.save()
    finally: g.close()

@play
def boss_king():
    g = Play('boss_king', 'The last fight: the King and his two guards are fought to their death; his Ornate Key opens the last door; victory; then the game goes on with a saved one', 'set load story_13', 'file LEGEND03.SAV story_03.sav')
    try:
        g.begin(); g.heroes(4, (0x59, 0x5a, 0x5b, 0x5c), 200, 25000)
        g.story(lambda p: p.town(18).entry('castle', 2, 0x88, 0x15).keys('1', '1').add('key space')); g.arrived(6); print(g.cells(), g.monsters()); g.fight(300)
        g.take(0x27, 0x8b); g.unlock(0x8b, 0x05); print('  leaves', g.leave(0x05, 60), g.cells(), [hex(g.get(f'heroes[{h}].order.action_mode')) for h in range(4)]); g.cmd('shot left'); g.cmd('expect room_map_x == 7', 'wait 8', 'shot king'); print(g.cells(), g.monsters()); g.fight(); print([(hex(a), hex(b)) for a, b in g.piles()])
        g.cmd('shot dead', 'expect monster_actors[0] == 0xffff', 'expect monster_actors[1] == 0xffff', 'expect monster_actors[2] == 0xffff'); g.take(next(a for a, b in g.piles() if b == 0x90), 0x90); g.unlock(0x90, 0x50); print('  leaves', g.leave(0x50, 60)); g.cmd('expect room_map_y == 7', 'wait 4', 'shot last_room')
        g.cmd(click_cell(0x43)); print('  victory', g.until(lambda: g.get('screen_mode_flags') & 0x80 == 0 or g.ses.st[0].reason == 2, 40)); g.cmd('wait idle', 'shot victory', 'key space', 'wait idle', 'shot picture', 'key space', 'wait idle', 'shot menu')
        g.cmd('key f1', 'wait idle', 'key 3', 'wait idle', 'key enter', 'wait idle', 'key enter', 'wait idle', 'shot loaded', 'expect quest_stage == QUEST_FAGRANC_LEVEL_2'); g.save()
    finally: g.close()

def spell(g):
    """the Runemaster throws the first spell at the nearest monster, if he is ready"""
    c = g.cell(3); m = [x for x in (g.mcell(i) for i in g.monsters()) if x < 0xa0]
    if c is None or not m or g.get('prepared_spell_charges[0]') == 0: return False
    to = min(m, key=lambda x: abs((x >> 4) - (c >> 4)) + abs((x & 15) - (c & 15))); g.cmd('key f4', 'wait 1', 'key 1')
    if not g.until(lambda: g.get('heroes[3].flags') & 0x40, 4): return False
    n = g.get('prepared_spell_charges[0]'); g.cmd(click_cell(to)); return g.until(lambda: g.get('prepared_spell_charges[0]') < n, 6)

@play
def play_battle():
    g = Play('play_battle', 'A battle on the map against an army of 10, fought until nobody is left: blows, missiles of the Runemaster, loot, experience; the army is destroyed', 'set load spells')
    try:
        g.begin(); g.heroes(3, (0x48, 0x49, 0x46, 0x47), 24, 300)
        g.cmd('poke node_pool = 2 4 0xff 0xff', 'poke prepared_spell_charges[0] = 30', 'poke current_scene = 0xff', 'click 199 90', 'wait 5', 'poke army_mobs[4].strength = 10', 'poke army_mobs[4].x = @party_mob.x', 'poke army_mobs[4].y = @party_mob.y', 'until current_scene == 15 max 30', 'wait 5', 'click town_regions[11] 40 12', 'wait 3', 'until field_battle_flag != 0 max 40', 'wait 20', 'shot battle')
        before = [g.get(f'heroes[{h}].experience_lo') for h in range(4)]; cast = n = quiet = 0
        while n < 3000 and quiet < 3:
            cast += bool(spell(g)); g.cmd('key enter'); g.until(lambda: not g.monsters(), 24); n += 24; left = g.get('monster_reserve')
            if n % 120 == 0: print('   ', n, cast, hex(left), g.hp(), [(hex(g.mcell(i)), g.stats(i)) for i in g.monsters()], flush=True)
            if n == 240: g.cmd('shot fight')
            quiet = quiet + 1 if left & 0x8000 and not g.monsters() else 0
        print('  ', cast, 'spells', g.cells(), [(hex(a), hex(b)) for a, b in g.piles()], before, [g.get(f'heroes[{h}].experience_lo') for h in range(4)])
        g.cmd('shot won', 'expect monster_reserve & 0x8000', f'expect heroes[0].experience_lo > {before[0]}')
        gold = [g.get(f'heroes[{h}].gold_lo') for h in range(4)]
        for _ in range(8):
            p = g.piles()
            if not p: break
            g.order('take', p[0][0]); print('   takes', [hex(x) for x in p[0]], g.until(lambda: g.piles() != p, 40)); g.cmd('wait 4')
        gold = [(h, a, g.get(f'heroes[{h}].gold_lo')) for h, a in enumerate(gold)]; print('   gold', gold); h, a, b = max(gold, key=lambda x: x[2] - x[1]); g.cmd(f'expect heroes[{h}].gold_lo == {b}')
        g.cmd('shot loot', 'click dungeon_hot_areas[1]', 'wait 12', 'shot destroyed', 'key space', 'wait 10', 'expect screen_mode_flags == 0', 'expect army_mobs[4].strength == RESERVE_SPENT', 'click 60 120', 'wait 40', 'shot on'); g.save()
    finally: g.close()

class Walk(Play):
    """goes through the rooms of a dungeon; fights where monsters are; hurt heroes are healed by poke (the only one)"""
    healed = 0
    def heal(s):
        for h in range(4):
            a, m = s.get(f'heroes[{h}].hp'), s.get(f'heroes[{h}].hp_max')
            if not s.get(f'heroes[{h}].cell') & 0x8000 and a * 4 < m * 3: s.cmd(f'poke heroes[{h}].hp = {m}'); s.healed += 1
    def clear(s, limit=600):
        n = 0
        while s.monsters() and n < limit:
            s.heal(); s.cmd('key enter', 'wait 2'); s.until(lambda: not s.monsters() or False, 5); n += 7
        for _ in range(3):
            p = [x for x in s.piles() if x[1] in range(0x5d, 0x73)]
            if s.monsters() or not p: break
            s.order('take', p[0][0]); s.until(lambda: p[0] not in s.piles() or s.monsters(), 40); s.cmd('wait 2')
        return n
    def square(s): return s.get('room_map_x') << 4 | s.get('room_map_y')
    def pass_exit(s, c):
        s.clear(); at = s.here()
        for i in range(3):
            if s.here() != at or s.leave(c, 40): break
            if s.monsters(): s.clear()
            else: s.order('open', c); s.until(lambda: s.here() != at, 24)
        ok = s.here() != at
        if ok: s.until(lambda: not g_absent(s) and s.cell(s.get('selected_hero')) is not None, 24); s.cmd('wait 1')
        return ok
    def to(s, goal, code):
        """room by room on the shortest way to the room goal; locked doors are opened with a key of the party"""
        while s.square() != goal:
            q = s.square(); n = s.clear(); s.squares += 1; at = s.here()
            if s.squares > 70: raise L.Fault('lost')
            for attempt in range(5):
                way, locks = search(code, q, s.cell(s.get('selected_hero')), lambda a, c, t: a == goal); c = [c for a, c in way if a == q][-1]; to = next(a for a, _ in way if a != q); side = STEP.index(to - q)
                print('   ', hex(q), 'fight', n, s.hp(), hex(c), '->', hex(to), flush=True)
                locks = [x for x in locks if (q, x[0]) in way and (q, x[1]) in way and s.shut(x)]
                if locks:
                    far = lambda c: abs((c >> 4) - (locks[0][0] >> 4)) + abs((c & 15) - (locks[0][0] & 15)); me = s.get('selected_hero')
                    for h in range(4):                          # nobody may stand before the door
                        if attempt and h != me and s.cell(h) and far(s.cell(h)) < 3:
                            to = [c for c in range(0xa0) if c & 15 < 10 and a_free(s, c) and 3 <= far(c) <= 5]; print('    hero', h, 'makes way')
                            for c in to:
                                s.cmd(f'key f{h + 1}', 'wait 2', click_cell(c))
                                if s.until(lambda: far(s.cell(h) or 0) >= 3, 20): break
                    if s.shut(locks[0]): s.unlock(locks[0][2] + 0x85, s.shut(locks[0])[0])
                    else: s.cmd(f'key f{me + 1}', 'wait 2')      # the old order was carried out as soon as the way was free
                    s.cmd('shot unlocked'); continue
                if s.pass_exit(c if q in s.fixed(code) else next(x for x in s.reach() if side_of(x) == side)): break
            if s.here() == at: raise L.Fault(f'no way out of {q:#x}')
    def fixed(s, code): return {x for x, _ in Level(code).placed}
    def shut(s, lock):
        """the locked door between two cells: [its cell]"""
        return [s.get(f'room_doors[{i}].cell_xy') for i in range(s.get('door_count') + 1 & 0xffff) if s.get(f'room_doors[{i}].gfx_other') & 0x7f >= 0x4c and s.get(f'room_doors[{i}].cell_xy') in lock[:2]]
    squares = 0

# ---- ways through a level, from the files of the original: cells connected by floor, doors that need a key cost much
STEP = (-1, 0x10, 1, -0x10)
def turn_cell(c, t): m = [0]*100; m[index(c)] = 1; i = turned(m, t).index(1); return i % 10 << 4 | i // 10
def plan(code):
    lv = Level(code); rooms = {}
    for sq, t in lv.placed:
        block = set(); lock = {}
        for c, g in lv.objects(t & 15):
            if 0x4c <= g & 0x7f < 0x60:
                n = c + 0x10 if g & 0x80 else c + 1; a = turn_cell(c, t); b = turn_cell(n, t) if n >> 4 < 10 and n & 15 < 10 else 2*a - turn_cell(c - (n - c), t)
                lock[a, b] = lock[b, a] = next((l[3] for l in LOCKS if l[0] == code and l[1] == t & 15 and l[2] == c), 0xff)
            elif g & 0x7f > 4: block.add(turn_cell(c, t))
        rooms[sq] = turned(lv.rooms[t & 15], t), block, lock
    return lv, rooms
def search(code, start, cell, end):
    """cheapest way [(square, cell)] from the cell to the first place where end(square, cell, tile) holds, and its locks [(cell, cell, key)]"""
    lv, rooms = plan(code); q = [(0, 0, start, cell, None, ())]; seen = {}; n = 0
    while q:
        cost, _, sq, c, old, locks = heapq.heappop(q)
        if (sq, c) in seen: continue
        seen[sq, c] = old; new = []; r, block, lock = rooms.get(sq, (None, (), {}))
        if end(sq, c, r and r[index(c)]):
            way = [(sq, c)]
            while seen[way[0]]: way.insert(0, seen[way[0]])
            return way, locks
        for d in range(4):
            b = sq + STEP[d]
            if r is None or 0 < r[index(c)] < 3 and side_of(c) == d:                                          # corridors have ways to all sides
                if not lv.exists(b >> 4, b & 15): continue
                if b not in rooms: new.append((1, b, 0, locks))
                else: new += [(1, b, e, locks) for e in exits(rooms[b][0]) if side_of(e) == (d + 2) % 4 and rooms[b][0][index(e)] < 3 and (r is None or (e & 15 == c & 15 if d & 1 else e >> 4 == c >> 4))]
            if r is None: continue
            m = neighbour(c, d)
            if inside(m) and (0 < r[index(m)] < 0xb0 or r[index(m)] >= 0xd0) and m not in block and lock.get((c, m), 0) < 0x68: new.append((1000 if (c, m) in lock else .01, sq, m, locks + ((c, m, lock[c, m]),) if (c, m) in lock else locks))
        for w, b, m, k in new: n += 1; heapq.heappush(q, (cost + w, n, b, m, (sq, c), k))
    raise L.Fault(f'no way from {start:#x} {cell:#x}')
@play
def play_moonhenge(short=False):
    g = Walk('zz_moon' if short else 'play_moonhenge', 'On foot: a party of level 3 walks to Treihadwyl, asks in the guild, walks along the roads to MoonHenge, gives the word, goes room by room to the stairs, up, down and out again, walks back and trains the gained level. Poked at the start: level, values, weapons and an experience a little short of level 4, a Ruby Key; later only the health of badly hurt heroes', 'set every 6')
    try:
        g.cmd('wait 3'); g.heroes(3, (0x4f, 0x53, 0x57, 0x4d), 40, 600); g.cmd(*[f'poke heroes[{h}].{k} = {v}' for h in range(4) for k, v in (('experience_hi', 1), ('experience_lo', 28000), ('gold_lo', 1500))]); g.cmd('poke heroes[0].inventory[11] = 0x8e', 'poke heroes[0].equipment[7] = 11')       # level 4 begins at 96000; Ruby Key
        def walk(x, y, site):
            m = lambda f: g.get('party_mob.' + f)
            for _ in range(30):
                g.cmd(f'click {x} {y}', 'wait 1'); n = m('dest')
                g.until(lambda: g.get('screen_mode_flags') & 0xc0 or m('grid') == n and m('x') == m('target_x') and m('y') == m('target_y'), 2500); print('  at', hex(m('grid')), hex(n), hex(g.get('screen_mode_flags')), 'scene', g.get('current_scene'), g.frames, 'frames', flush=True)
                if g.get('current_scene') != 15 or not g.get('screen_mode_flags') & 1: break
                g.cmd('wait 9', 'key 1', 'wait 4', 'key space', 'wait 30'); print('  hides', hex(g.get('screen_mode_flags')), hex(g.get('field_battle_flag')))
                if g.get('screen_mode_flags') & 0x80:
                    g.cmd('shot vanguard'); g.clear(240); print('  fought', g.hp(), hex(g.get('monster_reserve'))); g.cmd('key esc', 'wait 20', 'click dungeon_hot_areas[1]', 'wait 12', 'key space', 'wait 10')
            if not g.get('screen_mode_flags') & 0x40: g.cmd(f'click {x} {y}'); g.until(lambda: g.get('screen_mode_flags') & 0x40, 60)
            g.cmd('wait 9', f'expect current_site == {site}')
        if short: g.cmd('town 20', 'until screen_mode_flags & 0x40 max 60', 'wait 9')
        else: walk(152, 91, 7); g.cmd('shot treihadwyl', 'key 4', 'wait 3', 'key 1', 'wait 3', 'shot not_yet', 'key esc', 'wait 3', 'click town_regions[6]', 'wait 5', 'click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 3'); walk(244, 41, 20)
        g.cmd('shot moonhenge'); g.story(lambda p: p.keys('1').type('zendites')); g.arrived(4); start = g.square(); print('  enters', hex(start), g.cells(), 'level', g.get('dungeon_level')); g.cmd('shot entry')
        g.to(0x86, 0x40); g.cmd('shot stairs'); level = g.get('dungeon_level')
        for c in (0x95, 0x39):
            if g.pass_exit(c) and g.get('dungeon_level') != level: break
        print('  stairs', hex(c), g.here()); g.cmd(f'expect dungeon_level == {level ^ 1}', 'shot other_level'); g.clear(); g.cmd('wait 4')
        back = [e for e in exits(g.tiles()) if g.tiles()[index(e)] in (3, 4)]; print('  back', [hex(c) for c in back], any(g.pass_exit(c) and g.get('dungeon_level') == level for c in back), g.here()); g.cmd(f'expect dungeon_level == {level}')
        g.to(start, 0x40); g.clear(); t = g.tiles(); out = [c for c in s_out(g)]; print('  out', [hex(c) for c in out]); g.cmd(click_cell(out[0])); g.until(lambda: not g.get('screen_mode_flags') & 0x80, 90)
        g.cmd('wait 12', 'shot outside', 'expect screen_mode_flags !& 0x80'); print('  healed', g.healed, 'gold', [g.get(f'heroes[{h}].gold_lo') for h in range(4)], 'experience', [g.get(f'heroes[{h}].experience_lo') for h in range(4)], g.frames, 'frames')
        if short: return
        g.cmd('click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 3'); walk(152, 91, 7)
        level = [g.get(f'heroes[{h}].level') for h in range(4)]; e = [g.get(f'heroes[{h}].experience_hi') << 16 | g.get(f'heroes[{h}].experience_lo') for h in range(4)]; h = e.index(max(e)); print('  experience', e, 'trains hero', h)
        if g.get('selected_hero') != h: g.cmd(f'click town_regions[{[x for x in range(4) if x != g.get("selected_hero")].index(h)}]', 'wait 3')
        g.cmd(f'expect selected_hero == {h}', 'key 4', 'wait 3', 'key 1', 'wait 3', 'shot offer', 'key y', 'wait 4', 'shot trained', f'expect heroes[{h}].level == {level[h] + 1}', 'click town_regions[4]', 'wait idle', 'shot values', 'click inventory_hot_areas[4]', 'wait 10'); g.save()
    finally: g.close()

if __name__ == '__main__':
    import traceback
    for n, f in PLAYS.items():
        if len(sys.argv) < 2 or any(n.startswith(a) for a in sys.argv[1:] if a != 'short'):
            try: f(True) if 'short' in sys.argv else f()
            except Exception as e: print(f'FAILED {n}: {e!r}\n' + ''.join(traceback.format_exc().split('\n')[-6:]), flush=True)
