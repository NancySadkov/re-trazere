#!/usr/bin/env python3
"""Writes trig_LL.txt for every dungeon level LL: each record of room_triggers is fired in its own room by a hero on the cell, a push or
a spell, and its effect is expected.     python scripts/scenarios/gen_trig.py [LEVEL..]
What a record should do is worked out here from the tables (predict), not taken from the program."""
from gen_live import *
FREE, LEVERS = 0, range(0x38, 0x4c)
SPELL_BUFFER = 'figure_pointers'                   # 8 bytes that nothing uses
WALK_FAILS = set(); REPORT = []                     # records whose neighbour cells are no way in: found by a first pass

class Gen(Live):
    def __init__(s, code):
        super().__init__(f'trig_{code:02x}', f'cell triggers of level {code:02x} (dungeon and level): every record fired in its room. Written by gen_trig.py', ['set at fire_cell_trigger'])
        s.code = code; s.lv = Level(code); s.done = []; b = f'level_room_bitmaps+{s.lv.store + 32:#x}'
        s.cmd('wait 3', f'poke {b} = ' + ' '.join(['0xff']*32) + '        # all rooms visited before: no monsters')
    # ---- state
    def restore(s, spent=()):
        """records and locks as at the start of a game; those of `spent` out of the way"""
        a = s.bytes('room_triggers', 294*8); d = s.bytes('direction_variables', 16)
        for i, t in enumerate(TRIGGERS):
            w = bytearray(t)
            if i in spent: w[3] |= 0x80
            for k in range(3, 8):
                if a[i*8+k] != w[k]: s.cmd(f'poke room_triggers[{i}]+{k} = {w[k]:#x}' if 0 else f'poke room_triggers+{i*8+k} = {w[k]:#x}')
        a = s.bytes('locked_door_table', 271*4)
        for i, t in enumerate(LOCKS):
            if a[i*4+3] != t[3]: s.cmd(f'poke locked_door_table[{i}].key = {t[3]:#x}')
        if any(d): s.cmd('poke direction_variables = ' + ' '.join(['0']*16))
    def occ(s, c): return s.get(f'occupancy_map[{index(c)}]')
    def fired(s): return sum(1 for e in s.ses.st[0].events if e[0] == L.SITE and e[1] == 'fire_cell_trigger')
    def tile_occ(s, t): return s.get(f'occupancy_map[0]') if 0 else (0xc0 if s.bytes('tile_property_table', 512)[2*t] & 0x80 else 0xb0 if t < 5 else 0xb1 if 0xa0 <= t < 0xb0 else 0)
    # ---- what a record does
    def predict(s, i, cell, hero):
        """list of expects after record i fires, from the state now; hero stands on the cell (None: nobody)"""
        t = s.bytes('room_triggers', 294*8)[i*8:i*8+8]; lv, room, _, op, *a = t; op &= 0x3f; here = room; E = []; n = 0
        tm = lambda r, c: s.get(f'room_templates[{r}].tiles[{index(c)}]')
        def objs(r, c):
            for k in range(14):
                if s.get(f'room_templates[{r}].objects[{k}].cell_xy') == c: return k
        def live(kind, c):
            for k in range(s.get('fixture_count' if kind == 'room_fixtures' else 'door_count') + 1 & 0xffff):
                if s.get(f'{kind}[{k}].cell_xy') == c: return k
        def tile(r, c, v):
            r &= 15
            if r == here and s.occ(c) >= 0xf0: return [f'expect room_templates[{r}].tiles[{index(c)}] == {tm(r, c):#x}      # somebody stands there: no change']
            return [f'expect room_templates[{r}].tiles[{index(c)}] == {0xc0 if 0xc0 <= v < 0xcb else v:#x}'] + ([f'expect room_tiles[{index(c)}] == {v:#x}'] if r == here else [])
        def jump(src, dst, h):
            return [f'expect heroes[{h}].cell == {dst >> 4 | (dst & 15) << 8:#x}'] if s.occ(dst) == FREE else None
        if op in (0, 1):
            k = next((k for k, l in enumerate(LOCKS) if tuple(l[:3]) == tuple(a[:3])), None); g = objs(a[1] & 15, a[2])
            if k is None: return ['# no such lock in the table: nothing happens']
            E.append(f'expect locked_door_table[{k}].key == {0xff if op == 0 else a[3]:#x}')
            if g is not None: E.append(f'expect room_templates[{a[1] & 15}].objects[{g}].gfx {"!&" if op == 0 else "&"} 0x40')
            if a[0] == lv:
                k = live('room_doors', a[2])
                if k is not None: E.append(f'expect room_doors[{k}].gfx_other {"!&" if op == 0 else "&"} 0x40')
        elif op == 2:
            k = objs(a[0] & 15, a[1])
            if k is None: return ['# no such fixture: nothing happens']
            E.append(f'expect room_templates[{a[0] & 15}].objects[{k}].gfx == 0')
            if a[0] == here:
                k = live('room_fixtures', a[1])
                if k is not None: E += [f'expect room_fixtures[{k}].gfx == 0', f'expect occupancy_map[{index(a[1])}] == 0']
        elif op == 3:
            k = objs(a[0] & 15, a[1]); n = s.get('fixture_count') + 1 & 0xffff
            if k is None: k = next((k for k in range(14) if s.get(f'room_templates[{a[0] & 15}].objects[{k}]') == 0), None)
            if k is None: return ['# the template is full: nothing happens']
            E.append(f'expect room_templates[{a[0] & 15}].objects[{k}] == {a[2] << 8 | a[1]:#x}')
            if a[0] == here:
                k = live('room_fixtures', a[1]); k = n if k is None else k; E.append(f'expect room_fixtures[{k}].gfx == {a[2]:#x}')
                if s.occ(a[1]) < 0xf0: E.append(f'expect occupancy_map[{index(a[1])}] == {0x80 + k:#x}')
        elif op == 4:
            k = objs(a[0] & 15, a[1])
            if k is None: return ['# no such fixture: nothing happens']
            E.append(f'expect room_templates[{a[0] & 15}].objects[{k}].gfx == {s.get(f"room_templates[{a[0] & 15}].objects[{k}].gfx") ^ 0x80:#x}')
        elif op == 5: E = tile(a[0], a[1], a[2])
        elif op == 6: E = tile(a[0], a[1], a[2]) + tile(a[0], a[1] + (-1, 16, 1, -16)[a[0] >> 4 & 3], a[3])
        elif op == 7:
            c, v, d = a[0], a[1] & 15, s.get(f'direction_variables[{a[1] & 15}]')
            if not a[1] & 0x80: d = a[2]
            if tm(here, c) == 0xc0: c, d = a[3], a[2]
            to = c + (-1, 16, 1, -16)[d & 3]
            if s.occ(c) != FREE or tm(here, to) != 0xc0: E = [f'expect room_triggers[{i}].args[0] == {c:#x}      # the way is blocked']
            else: E = [f'expect room_triggers[{i}].args[0] == {to:#x}', f'expect room_templates[{here}].tiles[{index(to)}] == {tm(here, c):#x}', f'expect room_templates[{here}].tiles[{index(c)}] == 0xc0', f'expect occupancy_map[{index(to)}] == 0']
        elif op == 8:
            v = s.get(f'direction_variables[{a[0] & 15}]'); v = v+1 if a[1] == 0 else v-1 if a[1] == 1 else a[2]; v &= 255; E = [f'expect direction_variables[{a[0] & 15}] == {v}']
            if a[3] not in (0, 0xff): E += tile(here, a[3], DS[off('txt_experience_gold_line') + 0x2b + (v & 3)])
        elif op == 9: E = jump(a[0], a[1], s.at_source)
        elif op == 0xa:
            for d in a:
                if d == 0xff: E = None; break
                E = jump(cell, d, hero)
                if E: break
        elif op in (0xb, 0xc):
            b = Level(a[0]).store + (a[1] & 15)*2; m = 0x8000 >> (a[1] >> 4); o, m = (0, m >> 8) if m > 255 else (1, m); no = '!&' if op == 0xb else '&'
            E = [f'expect level_room_bitmaps+{b+o:#x} {no} {m:#x}'] + ([f'expect empty_squares+{(a[1] & 15)*2 + o} {no} {m:#x}'] if a[0] == lv else [])
        elif op == 0xd: E = [f'expect level_room_map[{(a[0] & 15)*16 + (a[0] >> 4)}] == {a[1] << 8:#x}']
        elif op == 0xe:
            m = 0x8000 >> (a[0] >> 4); o, m = (0, m >> 8) if m > 255 else (1, m); E = [f'expect level_room_map[{(a[0] & 15)*16 + (a[0] >> 4)}] == 0xffff', f'expect empty_squares+{(a[0] & 15)*2 + o} {"&" if a[1] else "!&"} {m:#x}']
        elif op == 0xf:
            v = f'level_room_map[{(a[0] & 15)*16 + (a[0] >> 4)}]'; q = s.get(v); r = q >> 8
            E = [f'expect {v} == {q if q & 0x80 else ((r & 31 | DS[off("room_rotation_table") + (r >> 5) + (8 if a[1] else 0)]) << 8 | q & 255):#x}']
        elif op == 0x10: E = [f'expect quest_stage == {a[0]+1}']
        elif op == 0x11: E = [f'expect spell_power == {a[3]}' if a[3]*3 < 0 else 'expect spell_caster == 0xff', 'SPELL']
        elif op == 0x12:
            k = next((k for k in range(294) if tuple(s.bytes('room_triggers', 294*8)[k*8:k*8+3]) == tuple(a[:3]) and not s.get(f'room_triggers[{k}].opcode') & 0x80), None)
            if k is None: return ['# no such record: nothing happens']
            E = [f'expect room_triggers[{k}].opcode == {a[3]:#x}']; s.woken = k if a[3] < 0x80 else None
        elif op == 0x14: E = ['expect room_state_flags & 8']
        elif op == 0x15:
            c = []
            for x in a:
                if x in (0, 255): break
                c.append(x)
            if any(s.occ(x) >= 0xf0 for x in c): E = [f'expect room_templates[{here}].tiles[{index(x)}] == {tm(here, x):#x}      # somebody stands there: no change' for x in c]
            else:
                st = {}
                for x in c: v = st.get(x, tm(here, x)); st[x] = 0xcb if v == 0xc0 else 0xc0
                E = [f'expect room_templates[{here}].tiles[{index(x)}] == {v:#x}' for x, v in st.items()] + [f'expect occupancy_map[{index(x)}] == {0 if v == 0xcb else 0xc0:#x}' for x, v in st.items()]
        elif op in (0x16, 0x17, 0x18): E = ['expect spell_caster == 0xff', 'SPELL']
        elif op == 0x19: E = ['expect reinforcements_enabled == 0xff', 'expect monster_reserve == 0xffff']
        elif op == 0x3f: E = ['# asleep: nothing happens']
        return E
    # ---- firing
    def put(s, h, c, facing=0, delay=0, action=0xffff, **more):
        """hero h stands on cell c"""
        o = s.get(f'heroes[{h}].cell')
        if not o & 0x8080 and o != (c >> 4 | (c & 15) << 8) and s.get(f'occupancy_map[{(o >> 8)*10 + (o & 15)}]') == 0xf0 + h: s.cmd(f'poke occupancy_map[{(o >> 8)*10 + (o & 15)}] = {s.tile_occ(s.get(f"room_tiles[{(o >> 8)*10 + (o & 15)}]")):#x}')
        w = c >> 4 | (c & 15) << 8
        s.cmd(f'poke heroes[{h}].cell = {w:#x}', f'poke heroes[{h}].target = {w:#x}', f'poke heroes[{h}].action = 0xff', f'poke heroes[{h}].path_steps_left = 0xff', f'poke heroes[{h}].delay = {delay}',
              f'poke heroes[{h}].facing = {facing}', f'poke heroes[{h}].sprite_frame = {facing}', f'poke occupancy_map[{index(c)}] = {0xf0 + h:#x}')
        for k, v in more.items(): s.cmd(f'poke heroes[{h}].{k} = {v:#x}')
    def enter(s, room, cell):
        sq = next((x for x, t in s.lv.placed if t == room), None); b = f'level_room_bitmaps+{s.lv.store + 128:#x}'; x, t = s.lv.placed[0] if s.lv.placed else (0x55, 0xff)
        if sq is None and getattr(s, 'swapped', None) != room: s.cmd(f'poke {b} = {x:#x} {room:#x}        # room {room:x} is nowhere on the map: put it on a square'); s.swapped = room
        elif sq == x and getattr(s, 'swapped', None) is not None: s.cmd(f'poke {b} = {x:#x} {t:#x}'); s.swapped = None
        s.entries = getattr(s, 'entries', 0) + 1
        if s.entries % 4 == 0: s.cmd('call click_exit_inventory        # empties the stack: every entry by a call leaves something there', 'wait 1')
        if s.get('selected_hero'): s.cmd('poke selected_hero = 0')
        s.cmd(f'dungeon {s.code >> 4} {s.code & 15} {x if sq is None else sq:#x} {cell:#x}', 'wait 1')
        assert s.get('current_room_id') == room, (room, hex(s.get('current_room_id')))
        for h in (1, 2, 3): s.cmd(f'poke heroes[{h}].delay = 0xf0')
    def how(s, room, cell):
        """(way, cell to stand on) for a trigger"""
        r = s.lv.rooms[room]; t = r[index(cell)]; o = dict(reversed(s.lv.objects(room))); g = o.get(cell)
        if g is not None and g & 0x7f in LEVERS: return 'push', neighbour(cell, 1 if g & 0x80 else 2)
        if 0xb4 <= t < 0xc0: return 'spell', cell
        busy = {c for c, g in o.items()} | {c + d for c, g in o.items() for d in (-1, -16)} | {x[2] for x in TRIGGERS if x[0] == s.code and x[1] == room}
        if cell not in o and s.tile_occ(t) in (0, 0xb1):
            for d in (2, 1, 0, 3):
                n = neighbour(cell, d)
                if inside(n) and n not in busy and s.tile_occ(r[index(n)]) == 0 and r[index(n)] > 4: return 'walk', n
        return 'stand', cell
    def spend(s, i, way=None):
        """fires record i"""
        lv, room, cell, op, *a = s.bytes('room_triggers', 294*8)[i*8:i*8+8]; room &= 15; w, stand = s.how(room, cell); w = way or w; stand = cell if w == 'stand' else stand
        s.lines += ['', f'# record {i}: room {room:x} cell {cell:02x} type {op:02x} args {a[0]:02x} {a[1]:02x} {a[2]:02x} {a[3]:02x}: {w}']
        if op & 0x3f == 0x10: s.cmd(f'poke quest_stage = {a[0]}')
        if op & 0x3f == 0x19: s.cmd('poke reinforcements_enabled = 0')
        s.enter(room, stand); h = 3 if w == 'spell' else 0
        s.at_source = h if a[0] in (cell, stand) else 1
        if op & 0x3f == 9 and s.at_source == 1: s.put(1, a[0], delay=0xf0)
        if w == 'push':
            g = dict(reversed(s.lv.objects(room)))[cell]; s.put(0, stand, 3 if g & 0x80 else 0, **{'order.action_mode': 1})
        elif w == 'stand': s.put(0, cell, delay=1)
        elif w == 'walk': s.cmd(click_cell(cell))
        else:
            o = s.get('heroes[0].cell'); q = (o >> 8)*10 + (o & 15); s.cmd('poke heroes[0].cell = 0x8080', 'poke heroes[0].delay = 0xff', f'poke occupancy_map[{q}] = 0')
            s.put(3, cell); s.cmd('poke selected_hero = 3', f'poke {SPELL_BUFFER} = {0xff00 | s.lv.rooms[room][index(cell)] - 0xb0:#x}', f'poke prepared_spells[0] = {off(SPELL_BUFFER):#x}', 'poke prepared_spell_charges[0] = 9', 'key 1')
        s.woken = None
        for k in range(12):
            E = s.predict(i, cell, h); s.cmd('wait 1')
            if s.fired(): break
        else: E = None
        n = k+1
        if n > 1: s.drop(n); s.lines.append(f'wait {n}')
        ok = E is not None
        try:
            for e in E or ():
                if e == 'SPELL':
                    v = [x for x in ('missile_count', 'continuous_spell_count', 'effect_flash_count') if s.get(x) != 0xffff]; ok &= bool(v); [s.cmd(f'expect {x} != 0xffff') for x in v[:1]]
                elif e[0] == '#': s.lines.append(e)
                elif s.fired() > 1 and '.cell ==' in e: s.cmd(f'expect heroes[{s.at_source}].cell != {a[0] >> 4 | (a[0] & 15) << 8:#x}      # and another trigger fires where it arrives')
                else: s.cmd(e)
        except L.Fault as x: ok = False; s.lines.pop(); s.lines.append(f'# {x}'); print(f'  {s.name} record {i} {w}:', x)
        if not ok: print(f'  {s.name}: record {i} ({room:x} {cell:02x} type {op:02x}) not as predicted by {w}: {E} fired {s.fired()}')
        s.last = (w, op & 0x3f, E); s.cmd('wait 3'); return ok
    def unused(s, base):
        """the two opcodes that no record of the game has, put into record `base`"""
        x, _ = s.lv.placed[0]; y, _ = s.lv.placed[1]
        for op, args in ((0xc, (s.code, x)), (0xc, (s.code ^ 1, 0x11)), (0xe, (y, 0)), (0xe, (y, 1))):
            s.restore(); a = args + (0, 0); s.cmd(f'poke room_triggers+{base*8 + 3} = {op} ' + ' '.join(map(str, a))); print(f'  type {op:x}', s.spend(base, 'stand'))
    def nothing(s, base):
        """known types with arguments that find nothing to do: the end of the search loops"""
        room = TRIGGERS[base][1] & 15; far = next(c for c in range(0x11, 0x99) if inside(c) and s.lv.rooms[room][index(c)] == 0 and c not in dict(s.lv.objects(room)))
        s.lines += ['', '# known types whose arguments find nothing to do']
        for op, *a in ((0, s.code, room, far, 0), (1, s.code, room, far, 3), (1, 0x51, 0xf, far, 3), (2, room, far, 0, 0), (4, room, far, 0, 0), (9, far, 0x55, far, 0x55), (0xa, far, far, far, far), (0x12, 0x77, 0, 0, 1), (7, far, 0, 1, far), (0xb, 0x11, 0x77, 0, 0), (0x15, far, 0, 0, 0)):
            s.restore(); s.cmd(f'poke room_triggers+{base*8 + 3} = {op} ' + ' '.join(map(hex, a))); c = TRIGGERS[base][2]; s.enter(room, c); s.put(0, c, delay=1); s.cmd('wait 2')
    def all(s):
        for i, t in enumerate(TRIGGERS):
            if t[0] != s.code or t[3] & 0x3f == 0x13: continue
            before = [k for k in range(i) if TRIGGERS[k][:3] == t[:3]]
            if s.lv.placed == []: pass
            s.restore(before); ok = s.spend(i, 'stand' if i in WALK_FAILS else None)
            if not ok and s.last[0] == 'walk': WALK_FAILS.add(i); s.restore(before); ok = s.spend(i, 'stand')
            REPORT.append((i, s.last[0], s.last[1], ok, s.last[2]))
            if s.woken is not None and s.woken >= 0 and s.woken != i:
                k = s.woken; ok = s.spend(k); REPORT.append((k, s.last[0], s.last[1], ok, s.last[2]))

if __name__ == '__main__':
    if sys.argv[1:] == ['unused']:
        g = Gen(0x10); g.name = 'trig_unused'; g.lines[0] = '# the trigger types 0ch and 0eh, which the game has but no record uses. Written by gen_trig.py'
        i = next(i for i, t in enumerate(TRIGGERS) if t[0] == 0x10 and t[3] == 0xa)
        try: g.unused(i); g.nothing(i); g.save()
        finally: g.close()
        sys.exit()
    for code in [int(x, 16) for x in sys.argv[1:]] or LEVELS:
        for again in (1, 0):
            g = Gen(code); n = len(WALK_FAILS); m = len(REPORT)
            try: g.all()
            finally: g.close()
            if len(WALK_FAILS) == n: break
            del REPORT[m:]
        g.save()
    print('ways: ' + ', '.join(f'{w} {sum(r[1] == w for r in REPORT)}' for w in ('walk', 'stand', 'push', 'spell')))
    good = {r[0] for r in REPORT if r[3]}; print(f'{len(good)} records as predicted, types ' + ' '.join(f'{x:02x}' for x in sorted({r[2] for r in REPORT if r[3]})))
