#!/usr/bin/env python3
"""Writes the scenarios of the dungeon contents: python scripts/scenarios/gen_dun.py [NAME..]     (names or beginnings of names, see SCENARIOS)
  dun_rooms_LL     every square of a level is entered: fixed, turned and corridor rooms, monsters and loot of the first visit
  dun_walk_LL      the party walks through exits from room to room, with clicks, against the monsters that are there
  dun_stairs_D     every stair of a dungeon, there and back;     dun_leave     the ways out to the town
  dun_locks_*      every key: nothing, wrong key, right key in either hand;     dun_plaques     every inscription
  dun_containers, dun_items, dun_orders, dun_map, dun_disk, dun_flight, dun_boss_2/5/6"""
from gen_live import *
from gen_common import item_name
SIDES = 'north east south west'.split(); XOR = [DS[off('dungeon_entry_table') + 4*d + 3] for d in range(7)]; DELTA = (-1, 1, 1, -1)
KEYS = dict(push='f5', take='f6', look='f7', open='f8', shut='f9', ability='f10')
def signed(b): return b - 256 if b > 127 else b
def turned(r, t):
    """tiles of template r in the room word t"""
    o = [0]*100
    for y in range(10):
        for x in range(10):
            a, b = (9-y if t & 0x80 else y), (9-x if t & 0x40 else x)
            if t & 0x20: a, b = b, a
            o[a*10+b] = r[y*10+x]
    return o
def side_of(c):
    x, y = c >> 4, c & 15; return 0 if y == 0 else 1 if x == 9 else 2 if y == 9 else 3 if x == 0 else None
def exits(tiles): return [c for c in range(0xa0) if c & 15 < 10 and side_of(c) is not None and 0 < tiles[index(c)] < 5]

class Gen(Live):
    def __init__(s, name, text, *options): super().__init__(name, text + '. Written by gen_dun.py', list(options)); s.cmd('wait 3'); s.entries = 0
    def save(s):
        if s.frames > 300: s.lines.insert(1, f'set every {s.frames // 150}')
        super().save()
    def reach(s):
        """exit cells that the active hero can walk to now: past furniture and locked doors"""
        o = s.bytes('occupancy_map', 100); t = s.tiles(); wall = set(); a = s.cell(s.get('selected_hero'))
        for k in range(s.get('door_count') + 1 & 0xffff):
            g, c = s.get(f'room_doors[{k}].gfx_other'), s.get(f'room_doors[{k}].cell_xy')
            if g & 0x7f >= 0x4c: wall |= {(c, 1), (c + 0x10, 3)} if g & 0x80 else {(c, 2), (c + 1, 0)}
        seen = {a}; todo = [a]
        while a is not None and todo:
            c = todo.pop()
            for d in range(4):
                n = neighbour(c, d)
                if (c, d) in wall or n in seen or not inside(n) or not (o[index(n)] in (0, 0xb0) or 0xd0 <= o[index(n)] < 0xf4): continue
                seen.add(n)
                if o[index(n)] != 0xb0: todo.append(n)
        return [c for c in exits(t) if c in seen and c != a]
    def dungeon(s, code, sq, cell, strong=True):
        if s.entries and s.entries % 4 == 0 and s.get('screen_mode_flags') & 0x80: s.cmd('call click_exit_inventory        # empties the stack: every entry by a call leaves something there', 'wait 1')
        s.entries += 1; s.level = Level(code); s.cmd(f'dungeon {code >> 4} {code & 15} {sq:#x} {cell:#x}', 'wait 1')
        if strong: s.strong()
    def strong(s):
        for h in range(4): s.cmd(f'poke heroes[{h}].hp = 900', f'poke heroes[{h}].hp_max = 900')
    def seen(s, code):
        """all rooms of the level visited before: no monsters, no loot"""
        s.cmd(f'poke level_room_bitmaps+{Level(code).store + 32:#x} = ' + ' '.join(['0xff']*32) + '        # no monsters')
    def here(s): return s.get('dungeon_level'), s.get('room_map_x'), s.get('room_map_y'), s.get('screen_mode_flags') & 0x80
    def cell(s, h=0): c = s.get(f'heroes[{h}].cell'); return None if c & 0x8080 else (c & 15) << 4 | c >> 8
    def put(s, h, c, facing=0, **more):
        o = s.cell(h); w = c >> 4 | (c & 15) << 8
        if o is not None and s.get(f'occupancy_map[{index(o)}]') == 0xf0 + h: s.cmd(f'poke occupancy_map[{index(o)}] = 0')
        s.cmd(f'poke heroes[{h}].cell = {w:#x}', f'poke heroes[{h}].target = {w:#x}', f'poke heroes[{h}].action = 0xff', f'poke heroes[{h}].path_steps_left = 0xff', f'poke heroes[{h}].delay = 0',
              f'poke heroes[{h}].facing = {facing}', f'poke heroes[{h}].sprite_frame = {facing}', f'poke occupancy_map[{index(c)}] = {0xf0 + h:#x}')
        for k, v in more.items(): s.cmd(f'poke heroes[{h}].{k} = {v:#x}')
    def alone(s):
        for h in (1, 2, 3): s.cmd(f'poke heroes[{h}].delay = 0xf0')
    def until(s, cond, limit):
        """waits frame by frame, written as one wait"""
        n = 0
        while n < limit and not cond(): s.ses.do_wait('1'); n += 1
        if n: s.lines.append(f'wait {n}')
        return cond()
    def occ(s, c): return s.get(f'occupancy_map[{index(c)}]')
    def tiles(s): return s.bytes('room_tiles', 100)
    def locked(s, c):
        """is the exit cell behind a locked door? A door belongs to its cell or to the one before"""
        for k in range(s.get('door_count') + 1 & 0xffff):
            d = s.get(f'room_doors[{k}].cell_xy')
            if s.get(f'room_doors[{k}].gfx_other') & 0x7f >= 0x4c and d in (c, neighbour(c, 0), neighbour(c, 3)): return True
        return False
    def leave(s, c, limit=45):
        """click on exit cell c and wait until the party is gone"""
        a = s.here(); s.cmd(click_cell(c)); return s.until(lambda: s.here() != a, limit)

    def order(s, key, c=None):
        """order for the selected hero, then a click on the place: its own cell or the thing ahead"""
        s.cmd(f'key {KEYS[key]}', 'wait 1', click_cell(s.cell(s.get('selected_hero')) if c is None else c))
    def leave_any(s, sides=(1, 2, 3, 0), limit=40, tile=3):
        """through the first exit that lets the party out"""
        t = s.tiles()
        for c in sorted((c for c in exits(t) if side_of(c) in sides and t[index(c)] < tile and not s.locked(c)), key=lambda c: sides.index(side_of(c))):
            if s.leave(c, limit): return c
        return None

SCENARIOS = {}
def scenario(f): SCENARIOS[f.__name__] = f; return f

def rooms(code):
    lv = Level(code); g = Gen(f'dun_rooms_{code:02x}', f'every room of level {code:02x} is entered for the first time', 'set every 2'); fixed = dict((x, t) for x, t in lv.placed)
    def entry(sq):
        if sq in fixed:
            e = exits(turned(lv.rooms[fixed[sq] & 15], fixed[sq])); return e[0] if e else 0x55
        for d in range(4):
            x, y = (sq >> 4) + (0, 1, 0, -1)[d], (sq & 15) + (-1, 0, 1, 0)[d]
            if not lv.exists(x, y): continue
            n = fixed.get(x << 4 | y); p = [4]
            if n is not None: p = [(c >> 4) if d in (0, 2) else c & 15 for c in exits(turned(lv.rooms[n & 15], n)) if side_of(c) == (d + 2) % 4]
            if p: return [p[0] << 4, 0x90 | p[0], p[0] << 4 | 9, p[0]][d]
        return 0x55
    try:
        sqs = [x << 4 | y for y in range(16) for x in range(16) if lv.exists(x, y) or x << 4 | y in fixed]; g.dungeon(code, sqs[0], entry(sqs[0])); g.cmd('wait 1')
        for n, sq in enumerate(sqs[1:]):
            c = entry(sq); g.lines.append(f'# {sq:02x}: ' + (f'template {fixed[sq]:02x}' if sq in fixed else 'corridor'))
            g.cmd(f'poke room_map_x = {sq >> 4}', f'poke room_map_y = {sq & 15}', f'poke room_entry_cell = {c >> 4 | (c & 15) << 8:#x}', 'poke room_state_flags = 0x80', 'call dismiss_all_monsters', 'wait 1', 'call enter_room', 'wait 1', 'call draw_room_floor', 'wait 1')
            g.cmd(f'expect current_room_id {"==" if sq in fixed else "&"} {fixed[sq] if sq in fixed else 0x8000:#x}')
            if n % 25 == 7: g.cmd('call draw_floor_items', 'wait 1', f'shot room_{sq:02x}')
        g.save()
    finally: g.close()

def walk(code, rooms=6):
    lv = Level(code); fixed = {x for x, t in lv.placed}; g = Gen(f'dun_walk_{code:02x}', f'the party walks through level {code:02x} from room to room'); seen = set(); k = bad = 0
    starts = [(x, c) for x, t in lv.placed for c in exits(turned(lv.rooms[t & 15], t))]; starts.sort(key=lambda a: a[1] & 15 == 0); used = set()
    def ways():
        """open ways to other rooms of the level, new ones first, fixed rooms and corridors by turns"""
        t = g.tiles(); sq = g.get('room_map_x') << 4 | g.get('room_map_y'); w = [(c, neighbour(sq, side_of(c))) for c in g.reach() if t[index(c)] < 3]
        return sorted(((n in seen, (n in fixed) == bool(k % 2), c, n) for c, n in w if 0 <= n < 0x100 and (sq & 15 or side_of(c))))
    try:
        for sq, c in starts:
            if k >= rooms or bad >= 4 or len(used) >= 9: break
            if sq in used: continue
            used.add(sq); mark = len(g.lines); g.dungeon(code, sq, c); seen.add(sq); g.until(lambda: not g.get('heroes[3].cell') & 0x8080, 14)
            while k < rooms and bad < 4:
                w = ways()
                if not w: g.lines.append('# no open way on'); break
                _, _, c, n = w[0]
                if not g.leave(c, 40): bad += 1; seen.add(n); g.lines.append('# not reached: something is in the way'); continue
                k += 1; seen.add(n); g.cmd(f'expect room_map_x == {g.get("room_map_x")}', f'expect room_map_y == {g.get("room_map_y")}'); g.until(lambda: False, 10)
                if k == 3: g.cmd('shot walk')
        g.cmd('shot end'); print(f'  dun_walk_{code:02x}: {k} rooms, {bad} failures'); g.save()
    finally: g.close()

def stairs(d):
    g = Gen(f'dun_stairs_{d}', f'all stairs of dungeon {d}, there and back'); n = 0
    try:
        for code in [c for c in LEVELS if c >> 4 == d]:
            lv = Level(code); g.seen(code)
        if d == 5: i = next(i for i, t in enumerate(TRIGGERS) if tuple(t[:3]) == (0x51, 8, 0x51)); g.cmd(f'poke room_triggers[{i}].opcode = 0xff        # teleporter in front of the stairs; the plate on cell 59 switches it off')
        for code in [c for c in LEVELS if c >> 4 == d]:
            lv = Level(code)
            for sq, t in lv.placed:
                r = turned(lv.rooms[t & 15], t)
                for c in [c for c in exits(r) if r[index(c)] in (3, 4)]:
                    sd = side_of(c); to = (code & 15) + signed((XOR[d] ^ DELTA[sd]) & 255); y = (sq & 15) + (-1, 0, 1, 0)[sd]
                    if y < 0: continue                      # the way out, see dun_leave
                    g.lines += ['', f'# level {code & 15} room {sq:02x}: stairs {SIDES[sd]} to level {to}']; g.dungeon(code, sq, c, False); g.until(lambda: g.cell() not in (None, c), 8); g.until(lambda: g.get('heroes[0].action') & 0x80, 6)
                    if g.leave(c, 20): g.cmd(f'expect dungeon_level == {to}', f'expect room_map_x == {(sq >> 4) + (0, 1, 0, -1)[sd]}', f'expect room_map_y == {y}'); n += 1
                    else: print(f'  stairs {code:02x} {sq:02x} {c:02x} not used'); g.lines.append('# not possible'); continue
                    e = g.get('room_entry_cell'); e = (e & 15) << 4 | e >> 8; g.until(lambda: g.cell() not in (None, e), 8); g.until(lambda: g.get('heroes[0].action') & 0x80, 6)
                    if n % 5 == 1: g.cmd(f'shot level_{to}')
                    if g.leave(e, 20): g.cmd(f'expect dungeon_level == {code & 15}', f'expect room_map_y == {sq & 15}')
                    else: print(f'  stairs {code:02x} {sq:02x}: no way back'); g.lines.append('# no way back')
        print(f'  dun_stairs_{d}: {n}'); g.save()
    finally: g.close()

@scenario
def dun_leave():
    g = Gen('dun_leave', 'the ways out of the dungeons to the town, all heroes healed there')
    try:
        for code in LEVELS:
            lv = Level(code)
            for sq, t in lv.placed:
                if sq & 15: continue
                r = turned(lv.rooms[t & 15], t); c = next((c for c in exits(r) if side_of(c) == 0), None)
                if c is None: continue
                g.lines += ['', f'# level {code:02x} room {sq:02x}']; g.seen(code); g.dungeon(code, sq, c, False); g.until(lambda: g.cell() not in (None, c), 8); g.cmd('poke heroes[0].hp = 3', 'poke heroes[2].hp = 1')
                if g.leave(c, 25): g.cmd('expect screen_mode_flags !& 0x80', f'expect heroes[0].hp == {g.get("heroes[0].hp_max")}', 'wait 4', f'shot from_{code:02x}_{sq:02x}')
                else: print('  no way out', hex(code), hex(sq))
        g.save()
    finally: g.close()

def beside(c, gfx): return (neighbour(c, 1), 3) if gfx & 0x80 else (neighbour(c, 2), 0)
@scenario
def dun_plaques():
    g = Gen('dun_plaques', 'every inscription is read'); n = 0
    try:
        for d in range(7):
            t = unpack(open(f'{L.ROOT}/game/SPIT/M8{d}.PAC', 'rb').read())[32:]; i = 0
            while not t[i] & 0x80:
                lvl, room, cell, text = t[i:i+4]; i += 4; code = d << 4 | lvl; lv = Level(code); sq = next((x for x, q in lv.placed if q == room), None); o = dict(reversed(lv.objects(room)))
                if sq is None or cell not in o: print(f'  plaque {code:02x} {room:x} {cell:02x}: square {sq} object {o.get(cell)}'); continue
                g.lines += ['', f'# level {code:02x} room {room:x} cell {cell:02x} text {text}']; g.seen(code); a, f = beside(cell, o[cell]); g.dungeon(code, sq, a if inside(a) else cell, False); g.alone()
                g.put(0, a, f, **{'order.action_mode': 0}); g.order('look', cell); g.cmd('wait idle'); n += 1
                if n % 6 == 1: g.cmd(f'shot plaque_{code:02x}_{text}')
                g.cmd('key space', 'wait 2', 'expect heroes[0].order == 0')
        print(f'  {n} plaques'); g.save()
    finally: g.close()

def locks(part, parts):
    """one lock for every kind of key, by both hands"""
    g = Gen(f'dun_locks_{part}', 'locked doors: without a key, with a wrong key, with the right one in the weapon hand and in the off hand'); seen = {}
    try:
        for i, l in enumerate(LOCKS):
            if l[0] < 0x80 and l[3] not in seen and l[3] < 0x80:
                lv = Level(l[0]); sq = next((x for x, q in lv.placed if q == l[1]), None); o = dict(reversed(lv.objects(l[1]))).get(l[2], 0)
                if sq is not None and o & 0x7f >= 0x4c: seen[l[3]] = (next(j for j, m in enumerate(LOCKS) if m[:3] == l[:3]), l, sq, o)
        for n, (key, (i, l, sq, o)) in enumerate(sorted(seen.items())):
            if n % parts != part: continue
            code, room, cell, _ = l; item = 0x85 + key; wrong = 0x85 if key else 0x86; g.lines += ['', f'# lock {i}: level {code:02x} room {room:x} cell {cell:02x}, ' + (item_name(item) if key < 0x7f else 'nothing opens it')]; g.seen(code)
            # the door stands on the south (flipped: east) side of its cell; the hero comes from the cell itself or from the other side
            r = Level(code).rooms[room]; far = neighbour(cell, 1 if o & 0x80 else 2); near = cell; ok = lambda c: inside(c) and r[index(c)] > 4
            a, f, to = (near, 1 if o & 0x80 else 2, far) if ok(near) else (far, 3 if o & 0x80 else 0, near); hand = 6 + n % 2
            e = next(c for c in exits(r) + [c for c in range(0xa0) if inside(c) and 5 < r[index(c)] < 0xb0] if abs((c >> 4) - (cell >> 4)) + abs((c & 15) - (cell & 15)) > 2)     # not by this door: it would be open
            g.dungeon(code, sq, e, False); g.alone(); d = next(k for k in range(g.get('door_count') + 1) if g.get(f'room_doors[{k}].cell_xy') == cell); inv = 15
            g.cmd(f'poke heroes[0].inventory[{inv}] = 0', 'poke heroes[0].equipment[6] = 0xff', 'poke heroes[0].equipment[7] = 0xff'); g.put(0, a, f, **{'order.action_mode': 0}); w = to >> 4 | (to & 15) << 8
            def attempt(): g.cmd(f'poke heroes[0].target = {w:#x}', 'poke heroes[0].path_steps_left = 0xff', 'poke heroes[0].order.action_mode = 8'); g.cmd('wait 1'); g.until(lambda: g.get('heroes[0].order.action_mode') == 0 or g.get(f'room_doors[{d}].state') & 15, 8)
            attempt(); g.cmd(f'expect room_doors[{d}].gfx_other & 0x40', f'poke heroes[0].inventory[{inv}] = {wrong:#x}', f'poke heroes[0].equipment[{hand}] = {inv}'); attempt(); g.cmd(f'expect room_doors[{d}].gfx_other & 0x40')
            if n < 4: g.cmd(f'shot locked_{key:x}')
            if key < 0x7f:
                g.cmd(f'poke heroes[0].inventory[{inv}] = {item:#x}'); attempt(); g.until(lambda: not g.get(f'room_doors[{d}].gfx_other') & 0x40, 6)
                g.cmd(f'expect room_doors[{d}].gfx_other !& 0x40', f'expect locked_door_table[{i}].key == 0xff', f'expect heroes[0].inventory[{inv}] == 0', f'expect heroes[0].equipment[{hand}] == 0xff')
                g.until(lambda: g.get(f'room_doors[{d}].state') & 15 == 8 or g.cell() == to, 16); g.cmd(f'shot open_{key:x}' if n < 4 else 'wait 1'); g.order('shut'); g.cmd('wait 8')
        print(f'  dun_locks_{part}: keys', ' '.join(f'{k:x}' for k in sorted(seen))); g.save()
    finally: g.close()

@scenario
def dun_containers():
    g = Gen('dun_containers', 'one container of every kind: looked at, opened, emptied, shut'); done = set()
    try:
        for code in LEVELS:
            lv = Level(code); st = code >> 4
            for sq, t in lv.placed:
                if t > 15: continue
                for cell, gfx in lv.objects(t):
                    fs = 0 if st in (0, 1) else st
                    if gfx & 0x7f not in (8, 0xa, 0xc, 0x18, 0x1a, 0x1c, 0x1e) or gfx in done: continue
                    a, f = beside(cell, gfx); r = lv.rooms[t]
                    if not inside(a) or r[index(a)] < 5 or r[index(a)] >= 0xc0: continue
                    g.lines += ['', f'# level {code:02x} room {t:x} cell {cell:02x} type {gfx:02x}']; g.dungeon(code, sq, a, False); g.alone(); k = next((k for k in range(g.get('fixture_count') + 1 & 0xffff) if g.get(f'room_fixtures[{k}].cell_xy') == cell), None)
                    done.add(gfx); g.cmd('call dismiss_all_monsters', 'wait 1')
                    fl = g.bytes('object_frames', 496)[(gfx & 0x7f)*4 + 2]
                    if not fl & 0x40: g.lines.append('# cannot be opened in this dungeon'); continue
                    g.put(0, a, f, **{'order.action_mode': 0}); g.order('look', cell); g.cmd('wait 3'); g.order('open', cell); g.cmd('wait 3', f'expect room_fixtures[{k}].gfx == {gfx + 1:#x}')
                    if len(done) % 5 == 1: g.cmd(f'shot open_{code:02x}_{cell:02x}')
                    g.order('take', cell); g.cmd('wait 14')
                    if g.bytes('object_frames', 496)[((gfx & 0x7f) + 1)*4 + 2] & 0x20: g.put(0, a, f, **{'order.action_mode': 0}); g.order('shut', cell); g.cmd('wait 3', f'expect room_fixtures[{k}].gfx == {gfx:#x}')
        print('  containers', len(done), sorted(f'{x:02x}' for x in done)); g.save()
    finally: g.close()

@scenario
def dun_items():
    g = Gen('dun_items', 'floor items: piles, counts, gold, a full inventory, things that stay when the party goes and comes back')
    try:
        g.seen(0x10); g.dungeon(0x10, 0x90, 0x50, False); g.until(lambda: g.cell() not in (None, 0x50), 8); g.alone(); g.put(0, 0x55, 2, **{'order.action_mode': 0}); g.cmd('wait 1')
        for item, n in ((0x42, 1), (0x86, 2), (0x5e, 3), (0x42, 2), (0x5d, 1)): g.cmd(f'call floor_add_item cell_xy=0x55 item={item:#x} count={n}', 'wait 1')
        g.cmd('call floor_add_item cell_xy=0x56 item=0x9b count=1', 'wait 1', 'call floor_add_item cell_xy=0x34 item=0x5d count=2', 'wait 1', 'call draw_floor_items', 'wait 1', 'shot pile')
        gold = g.get('heroes[0].gold_lo'); g.order('look'); g.cmd('wait 3'); g.order('take'); g.cmd('wait 25', f'expect heroes[0].gold_lo > {gold}', 'shot taking')
        g.order('take'); g.cmd('wait 30', 'poke heroes[0].inventory = ' + ' '.join(['0x28']*16), 'call floor_add_item cell_xy=0x46 item=0x87 count=1', 'wait 1'); c = g.cell() or 0x55; g.put(0, 0x46, 2)
        g.order('take'); g.cmd('wait 6', 'expect heroes[0].inventory[0] == 0x28', 'shot full', 'poke heroes[0].inventory[3] = 0', 'poke heroes[0].order.action_mode = 0'); g.order('take'); g.cmd('wait 6', 'expect heroes[0].inventory[3] == 0x87')
        g.lines.append('# by the inventory: pick up, drop, leave'); g.cmd('click dungeon_hot_areas[2]', 'wait idle', 'click inventory_hot_areas[0] 10 10', 'wait idle', 'click inventory_hot_areas[2]', 'wait idle', 'shot inventory', 'click inventory_hot_areas[4]', 'wait 6')
        g.lines.append('# away and back'); q = g.bytes('floor_items_db', 80); print('  leaves', g.leave_any((1, 2, 3))); e = g.get('room_entry_cell'); e = (e & 15) << 4 | e >> 8
        g.until(lambda: g.cell() not in (None, e), 10); print('  back', g.leave(e, 40)); g.cmd('wait 6', 'expect floor_items_size > 0', 'shot back')
        g.save()
    finally: g.close()

@scenario
def dun_items_limit():
    g = Gen('dun_items_limit', 'floor items: the store is full, the oldest rooms without quest items are thrown away')
    try:
        g.seen(0); g.dungeon(0, 0x80, 0x50, False); g.cmd('wait 6'); b = bytearray()
        for k in range(60):                                    # 60 rooms of 64 bytes, every fourth one holds a key
            r = bytearray((k, 1, 64, 0))
            for j in range(15): r += bytes((0x11 + j, 0, 0x86 if k % 4 == 0 and j == 7 else 0x42 + j, 1))
            b += r
        last = len(b); b += bytes((0x80, 0, 4, 0)); g.cmd('poke floor_items_db = ' + ' '.join(map(str, b)), f'poke floor_items_size = {last}')
        for k in range(75): g.cmd(f'call floor_add_item cell_xy={(k // 12 + 1)*16 + k % 8 + 1:#x} item={0x20 + k:#x} count=1', 'wait 1')
        g.cmd(f'expect floor_items_size < {last}'); g.save()
    finally: g.close()

@scenario
def dun_orders():
    g = Gen('dun_orders', 'every order for every hero, with keys and with the mouse; pause, rally, quick items')
    try:
        g.seen(0); g.dungeon(0, 0x80, 0x50); g.until(lambda: not g.get('heroes[3].cell') & 0x8080, 20); g.cmd('wait 6')
        for h in range(4):
            g.lines += ['', f'# hero {h}']; g.cmd(f'key f{h+1}', 'wait 1', f'expect selected_hero == {h}')
            if DEBUG: print(h, [(hex(g.get(f'heroes[{k}].cell')), hex(g.get(f'heroes[{k}].action'))) for k in range(4)])
            for k in range(5, 10): g.cmd(f'key f{k}', 'wait 2')
            g.cmd(f'shot hero{h}')
            for a in range(4, 6 if h == 3 else 7): g.cmd(f'click dungeon_hot_areas[{a}]', 'wait 2')
            g.cmd(f'click dungeon_hot_areas[{8 + (h+1) % 4}]', 'wait 1', f'expect selected_hero == {(h+1) % 4}', f'click dungeon_hot_areas[{8 + h}]', 'wait 1', f'expect selected_hero == {h}')
            for a in range(12, 17): g.cmd(f'click dungeon_hot_areas[{a}]', 'wait 2')
            if h in (0, 2): g.cmd('key f10', 'wait 2', f'expect heroes[{h}].flags & {0x20 if h == 0 else 4}', 'key space', 'wait 2', 'click dungeon_hot_areas[17]', 'wait 2', 'key f10', 'wait 2')
            elif h == 1: g.cmd('poke songs_known = 0xff', 'poke heroes[1].inventory[14] = 0xaa', 'poke heroes[1].equipment[8] = 14', 'key f10', 'wait idle', 'shot songs', 'key 3', 'wait 3', f'expect active_song & 2', 'key f10', 'wait idle', 'key 3', 'wait 3', 'expect active_song == 0xff', 'key f10', 'wait idle', 'click 160 60', 'wait 3')
            else: g.cmd('key f10', 'wait idle', 'shot spells', 'key esc', 'wait 3', 'key 1', 'wait 2')
        g.lines += ['', '# pause, rally, retreat']; g.cmd('key f1', 'wait 1', 'key kpminus', 'wait idle', 'key kpminus', 'wait idle', 'key a', 'wait 2', 'key enter', 'wait 8', 'click dungeon_hot_areas[7]', 'wait 8', 'click dungeon_hot_areas[3]', 'wait 3', 'expect room_state_flags & 0x10', 'shot retreat', 'wait 25'); g.save()
    finally: g.close()

@scenario
def dun_map():
    g = Gen('dun_map', 'the map of every level: nothing seen, everything seen')
    try:
        for n, code in enumerate(LEVELS):
            lv = Level(code); sq, t = next((x, t) for x, t in lv.placed if t < 16 and exits(lv.rooms[t])); g.lines += ['', f'# level {code:02x}']; g.dungeon(code, sq, exits(lv.rooms[t])[0], False); g.cmd('wait 3')
            if n % 4 == 0: g.cmd('click dungeon_hot_areas[1]', 'wait 4', 'key space', 'wait 2')
            g.cmd('poke visited_rooms = ' + ' '.join(['0xffff']*16), 'click dungeon_hot_areas[1]', 'wait 4', f'shot map_{code:02x}', 'click 160 100', 'wait 2')
        g.save()
    finally: g.close()

@scenario
def dun_disk():
    g = Gen('dun_disk', 'disk menu inside a dungeon: save, walk away, load')
    try:
        g.dungeon(0x10, 0x90, 0x50, False); g.cmd('wait 12', 'click dungeon_hot_areas[2]', 'wait idle', 'click inventory_hot_areas[3]', 'wait idle', 'shot menu', 'key f10', 'wait idle', 'key 4', 'wait idle', 'key y', 'wait idle', 'key space', 'wait idle', 'click inventory_hot_areas[4]', 'wait 5')
        c = g.cell(); m = g.here(); print('  leaves', g.leave_any((1, 2, 3))); g.cmd('wait 8', 'click dungeon_hot_areas[2]', 'wait idle', 'click inventory_hot_areas[3]', 'wait idle', 'key f1', 'wait idle', 'key 4', 'wait idle', 'key y', 'wait idle', 'key space', 'wait idle')
        g.cmd(f'expect room_map_x == {m[1]}', f'expect room_map_y == {m[2]}', 'shot loaded', 'click inventory_hot_areas[4]', 'wait 10', 'shot dungeon'); g.save()
    finally: g.close()

@scenario
def dun_flight():
    g = Gen('dun_flight', 'the party flees from room to room with monsters behind it')
    try:
        for code, sq, cell in ((0x11, 0x77, 0x05), (0x21, 0x54, 0x40)):
            g.dungeon(code, sq, cell); g.until(lambda: not g.get('heroes[3].cell') & 0x8080, 14); print('  flight', g.leave_any(tile=5))
            for k in range(2): g.cmd('wait 12', 'key esc'); a = g.here(); print('  back', g.until(lambda: g.here() != a, 45))
            g.cmd('wait 12', 'shot flight')
        g.save()
    finally: g.close()

def start(g, code, sq, cell, at, facing, note):
    """fresh room without monsters, hero 0 on a cell of our choice, the others stay where they are"""
    g.lines += ['', '# ' + note]; g.seen(code); g.dungeon(code, sq, cell, False); g.alone(); g.put(0, at, facing, **{'order.action_mode': 0})
def do(g, bits, target, wait=1):
    """order bits, target cell: as after a key and a click"""
    g.cmd(f'poke heroes[0].target = {target >> 4 | (target & 15) << 8:#x}', 'poke heroes[0].path_steps_left = 0xff', f'poke heroes[0].order.action_mode = {bits:#x}', f'wait {wait}')

@scenario
def dun_doors():
    g = Gen('dun_doors', 'doors: on the cell of the door in all directions, turned round while they move, locked doors of corridors, a monster in front of a locked door')
    try:
        for flip in (0, 0x80):
            code, sq, c, t = next((code, sq, c, t) for code in LEVELS for sq, t in Level(code).placed if t < 16 for c, x in Level(code).objects(t) if x & 0x80 == flip and x & 0x7f in (2, 3) and side_of(c) is None
                                  and Level(code).rooms[t][index(c)] > 4 and Level(code).rooms[t][index(neighbour(c, 1 if flip else 2))] > 4)
            e = exits(Level(code).rooms[t])[0]; start(g, code, sq, e, c, 0, f'level {code:02x} room {t:x}, door on cell {c:02x}'); d = next(k for k in range(g.get('door_count') + 1) if g.get(f'room_doors[{k}].cell_xy') == c)
            for f in range(4): g.put(0, c, f); do(g, 8, c, 3); n = g.get(f'room_doors[{d}].state') & 15; print('  door', hex(flip), f, n); g.cmd(f'expect room_doors[{d}].state {"&" if n else "!&"} 0xf'); g.until(lambda: g.get(f'room_doors[{d}].state') & 15 == 8, 9); do(g, 16, c, 3); do(g, 8, c, 3); do(g, 16, c, 12)
            g.cmd(f'shot door_{flip:x}')
        def find(kinds, flip, ok):
            """code, square, template, cell of an object; its room is on the map as it is"""
            for code in LEVELS:
                for sq, t in Level(code).placed:
                    r = Level(code).rooms[t & 15]
                    for c, x in Level(code).objects(t & 15):
                        if t < 16 and exits(r) and x & 0x80 == flip and x & 0x7f in kinds and r[index(c)] > 4 and ok(r, c): return code, sq, t, c
        for flip in (0, 0x80):
            q = find((1,), flip, lambda r, c: True)
            if q is None: print('  no archway', hex(flip)); continue
            code, sq, t, c = q; start(g, code, sq, exits(Level(code).rooms[t])[0], c, 0, f'level {code:02x} room {t:x}: archway on cell {c:02x}, nothing to open or shut'); do(g, 8, c, 2); do(g, 16, c, 2); g.cmd('expect heroes[0].order.action_mode == 0')
        code, sq, t, c = find((2, 3), 0x80, lambda r, c: inside(c + 1) and r[index(c + 1)] > 4)
        start(g, code, sq, exits(Level(code).rooms[t])[0], c + 1, 0, f'level {code:02x} room {t:x}: door on cell {c:02x} ahead, but it closes another side; somebody stands there'); g.put(1, c, 2, delay=0xf0); do(g, 8, c, 4); do(g, 16, c, 4); print('  wrong side', hex(g.cell()), g.get('heroes[0].order.action_mode'))
        code, sq, t, c = find((0x4c, 0x4d, 0x4e), 0, lambda r, c: True); e = max(exits(Level(code).rooms[t]), key=lambda e: abs((e >> 4) - (c >> 4)) + abs((e & 15) - (c & 15)))
        start(g, code, sq, e, c, 2, f'level {code:02x} room {t:x}: shut at a locked door'); do(g, 16, c, 3); d = next(k for k in range(g.get('door_count') + 1) if g.get(f'room_doors[{k}].cell_xy') == c); g.cmd(f'expect room_doors[{d}].gfx_other & 0x40', 'expect heroes[0].order.action_mode == 0')
        code, sq, i = 0, 0x81, 7; start(g, code, sq, 0x55, 0x51, 0, 'locked door between a corridor and a fixed room, seen from the corridor'); d = next(k for k in range(g.get('door_count') + 1) if g.get(f'room_doors[{k}].gfx_other') & 0x40)
        c = g.get(f'room_doors[{d}].cell_xy'); g.cmd('shot corridor'); print('  corridor door', hex(c)); do(g, 8, c, 3); g.cmd('poke heroes[0].inventory[15] = 0x8b', 'poke heroes[0].equipment[7] = 15'); do(g, 8, c, 3)
        g.cmd(f'expect room_doors[{d}].gfx_other !& 0x40', f'expect locked_door_table[{i}].key == 0xff', 'expect heroes[0].inventory[15] == 0')
        g.lines.append('# the neighbour room is not known: nothing opens it'); g.cmd(f'poke locked_door_table[{i}].key = 6', f'poke room_doors[{d}].gfx = 0x4c', f'poke room_doors[{d}].gfx_other = 0x4c', f'poke room_doors[{d}].state = 0', 'poke random_room_door_locks = 0xff 0xff 0xff 0xff'); g.put(0, 0x51, 0); do(g, 8, c, 3); g.cmd(f'expect room_doors[{d}].gfx_other & 0x40')
        g.lines += ['', '# a monster enters by an exit with a locked door: it turns back, the second time it goes']; g.cmd('call click_exit_inventory', 'wait 1', 'poke visited_rooms = ' + ' '.join(['0']*16), 'poke level_room_bitmaps+0x20 = ' + ' '.join(['0']*32))
        m = 0xffff
        for c0, sq, dc, ex in ((0, 0x74, 0x78, 0x79), (0, 0xb4, 0x48, 0x49), (1, 0xd1, 0x58, 0x59), (0, 0x80, 0x58, 0x59)):
            for q in exits(Level(c0).rooms[next(t for x, t in Level(c0).placed if x == sq)]):
                if q == ex or m != 0xffff: continue
                g.cmd(f'poke level_room_bitmaps+{Level(c0).store + 32:#x} = ' + ' '.join(['0']*32)); g.dungeon(c0, sq, q); g.alone(); m = g.get('monster_actors[0]'); xx, inn = ex, index(ex)
            if m != 0xffff: break
        if m == 0xffff: print('  no monster')
        else:
            a = f'heroes+{m - off("heroes")}'; g.lines.append(f'# monster 0 is the record at {m:x}')
            def b(k, *v): g.cmd(f'poke heroes+{m - off("heroes") + k} = ' + ' '.join(hex(x) for x in v))
            o = g.bytes(f'heroes+{m - off("heroes")}', 2)
            if not (o[0] | o[1]) & 0x80: g.cmd(f'poke occupancy_map[{o[1]*10 + o[0]}] = 0')
            for n in range(2):
              if g.get('monster_actors[0]') != 0xffff: b(0, xx >> 4, xx & 15, xx >> 4, 5, 0xff, 0); b(6, 0, 0, 0, 0, 3, 0, 0); g.cmd(f'poke occupancy_map[{inn}] = 0xf4', 'wait 3', 'shot turns_back', 'wait 10')
            g.cmd('wait 6'); print('  monster', hex(g.get('monster_actors[0]')))
        g.save()
    finally: g.close()

@scenario
def dun_rare():
    g = Gen('dun_rare', 'rare cases: teleport click, quest items and dead heroes in the inventory, things ahead on the far half of furniture, the last gold, attack without a weapon')
    try:
        start(g, 0, 0x80, 0x50, 0x55, 0, 'click with an armed teleport')
        for c, m in ((0x26, 0), (0x62, 0x80), (0x55, 0)):
            if g.occ(c): c = next(x for x in range(0x22, 0x88) if inside(x) and g.occ(x) == 0)
            g.cmd('poke heroes[0].flags = 8', f'poke heroes[0].misc_flags = {m:#x}', click_cell(c)); g.until(lambda: g.cell() == c, 4); g.cmd(f'expect heroes[0].cell == {c >> 4 | (c & 15) << 8:#x}', 'wait 2')
        g.cmd('poke heroes[0].flags = 8', click_cell(0x50), 'wait 3', 'poke heroes[0].flags = 0')
        start(g, 0, 0x80, 0x50, 0x55, 0, 'inventory: drop and give'); slot = lambda k: f'click inventory_hot_areas[0] {12 + 24*(k % 8)} {10 + 24*(k // 8)}'
        g.cmd('poke heroes[0].inventory = 0x42 0x86 0x95 0x5a 0x99 0x28 0 0 0 0 0 0 0 0 0 0', 'poke heroes[0].equipment[4] = 5', 'poke heroes[0].equipment[6] = 0', 'poke heroes[0].selected_slot = 6', 'click dungeon_hot_areas[2]', 'wait idle')
        for k in (1, 2, 3, 4, 5): g.cmd(slot(k), 'wait idle', 'click inventory_hot_areas[2]', 'wait idle')
        g.cmd('shot dropped', 'expect heroes[0].inventory[1] == 0', 'expect heroes[0].inventory[5] == 0x28')
        for k in (0, 5): g.cmd(slot(k), 'wait idle', 'click inventory_hot_areas[6]', 'wait idle')
        g.cmd('expect heroes[0].equipment[6] == 0xff', 'expect heroes[0].selected_slot == 0xff', 'click inventory_hot_areas[4]', 'wait 5')
        fl = g.bytes('object_frames', 496); two = [k for k in range(124) if fl[k*4+2] & 0x10]; print('  two cells:', [hex(k) for k in two]); done = set(); n = 0
        for code in (0, 1, 0x10, 0x11, 0x12, 0x13):
            for sq, t in Level(code).placed:
                if t > 15 or len(done) == 2 or n >= 8: continue
                for c, x in Level(code).objects(t):
                    f = x & 0x80
                    if x & 0x7f not in two or f in done or n >= 8 or not exits(Level(code).rooms[t]): continue
                    n += 1; mark = len(g.lines); start(g, code, sq, exits(Level(code).rooms[t])[0], exits(Level(code).rooms[t])[0], 0, f'level {code:02x} room {t:x}: furniture of two cells at {c:02x}'); o = g.occ(c); pair = [n for n in range(0xa0) if inside(n) and g.occ(n) == o]
                    if len(pair) != 2 or not 0x80 <= o < 0xa0: continue
                    near = min(pair); far = max(pair); a = [(neighbour(near, d), (d + 2) & 3) for d in range(4) if inside(neighbour(near, d)) and g.occ(neighbour(near, d)) == 0]
                    if not a: continue
                    done.add(f); g.put(0, *a[0]); g.cmd('call floor_record_find_item item_from=0 item_to=0' if 0 else 'wait 1', f'call floor_add_item cell_xy={far:#x} item=0x43 count=1', 'wait 1'); do(g, 4, a[0][0], 3); do(g, 2, a[0][0], 6); g.cmd('shot far_half'); print('  far half', code, [hex(q) for q in pair], hex(g.get('last_item_taken')))
        start(g, 0, 0x80, 0x50, 0x55, 0, 'the last gold of a pile: on to other gold'); g.cmd('call floor_add_item cell_xy=0x55 item=0x5d count=1', 'wait 1', 'call floor_add_item cell_xy=0x46 item=0x5d count=1', 'wait 1'); do(g, 2, 0x55, 30); g.cmd('shot gold')
        g.lines += ['', '# looks and takes at the border, at a friend, with a full baggage']; e = next(c for c in range(0x11, 0x99) if inside(c) and g.occ(c) == 0 and side_of(c) is not None) if any(inside(c) and g.occ(c) == 0 and side_of(c) is not None for c in range(0x11, 0x99)) else None
        if e is not None: g.put(0, e, side_of(e)); do(g, 6, e, 6)
        g.put(0, 0x55, 0); g.put(1, 0x54, 2, delay=0xf0); do(g, 4, 0x55, 3)
        g.lines += ['', '# attack with a key in the hand, in a rage; gathering and class ability in an exit']; g.cmd('poke heroes[0].inventory[0] = 0x86', 'poke heroes[0].equipment[6] = 0', 'poke heroes[0].flags = 0x21'); do(g, 0xa0, 0x55, 3); g.cmd('expect heroes[0].order.action_mode !& 0x80')
        x = next(c for c in exits(g.tiles()) if g.occ(c) == 0xb0); g.put(0, x, 0); g.cmd('key enter', 'wait 2', 'key f10', 'wait 2', 'key esc', 'wait 2', 'key f2', 'wait 2', 'expect selected_hero == 0'); g.save()
    finally: g.close()

def boss(d, code, sq, cell, stand, wait=20):
    """the trigger 14h lies on the way out of the room before"""
    g = Gen(f'dun_boss_{d}', f'the boss of dungeon {d}: the trigger in the exit of the room before, fight, death of the boss')
    try:
        g.dungeon(code, sq, stand); g.until(lambda: g.cell() is not None and g.cell() != stand, 10); g.cmd('call dismiss_all_monsters', 'wait 1')
        if d == 6:
            key = next(l[3] for l in LOCKS if l[0] == code and l[1] == 0xb and l[2] == cell) + 0x85; g.lines.append(f'# the last door: {item_name(key)}')
            g.cmd(f'poke heroes[0].inventory[15] = {key:#x}', 'poke heroes[0].equipment[7] = 15'); g.order('open', cell); g.until(lambda: not g.locked(cell), 40); g.cmd('poke heroes[0].order.action_mode = 0')
        if not g.leave(cell, 45): print('  boss: exit not reached', hex(g.cell() or 0))
        n = 3 if d == 6 else 1; g.cmd('expect room_state_flags !& 8', 'expect monster_actors[0] != 0xffff', 'expect monster_actors[1] ' + ('!=' if n == 3 else '==') + ' 0xffff', 'expect monster_actors[3] == 0xffff', f'wait {wait}', 'shot boss', 'key enter', 'wait 60', 'shot fight')
        print('  boss hp', g.get('current_room_id')); g.save()
    finally: g.close()
for d, a in ((2, (0x24, 0x36, 0x60, 0x65)), (5, (0x50, 0x85, 0x59, 0x57)), (6, (0x62, 0x88, 0x05, 0x15))): SCENARIOS[f'dun_boss_{d}'] = lambda d=d, a=a: boss(d, *a)
for c in LEVELS: SCENARIOS[f'dun_rooms_{c:02x}'] = lambda c=c: rooms(c); SCENARIOS[f'dun_walk_{c:02x}'] = lambda c=c: walk(c)
for d in (0, 1, 2, 4, 5, 6): SCENARIOS[f'dun_stairs_{d}'] = lambda d=d: stairs(d)
for p in range(2): SCENARIOS[f'dun_locks_{p}'] = lambda p=p: locks(p, 2)

if __name__ == '__main__':
    import traceback
    for n, f in SCENARIOS.items():
        if len(sys.argv) < 2 or any(n.startswith(a) for a in sys.argv[1:]):
            try: f()
            except Exception as e: print(f'FAILED {n}: {e!r} at', [t for t in traceback.format_exc().split('\n') if 'gen_dun.py' in t][-1].split('line')[1], flush=True)
