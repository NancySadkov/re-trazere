#!/usr/bin/env python3
"""Plays the ORIGINAL LEGGO in the test machine with random input from many start situations and stores, for every function,
the complete state at some of its calls -> build/cases/*.pkl (inputs for scripts/check.py).
usage: capture.py [runs] [workers] [seconds per run]"""
import sys, os, json, random, time, pickle, zlib, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from machine import *
import multiprocessing as mp
OUT = ROOT + '/build/cases'; PG = 4096; TOP = 0x80000; VID = (0xa0000, 0xc0000)
ABI = json.load(open(ROOT + '/src/leggo/abi.json')); F = {int(k, 16): v['name'] for k, v in ABI['funcs'].items()}; SY = ABI['symbols']
at = lambda n: SY[n][0]*16 + SY[n][1]
KEEP = 5                                    # calls kept per function and run

def base_image():
    """memory right after loading, the reference for the stored page differences"""
    m = Machine().load_original(); return bytes(m.uc.mem_read(0, 0x100000))

def situation(m, rng):
    """random but legal changes of the party before play goes on: levels, items, money, spells"""
    def b(n, v, k=0): m.uc.mem_write(at(n)+k, bytes([v & 255]))
    h = at('heroes')
    if rng.random() < .8:
        for i in range(4):
            p = h + i*0x80; lv = rng.randrange(0, 12); hp = rng.choice([3, 30, 90, 250])
            fl = {'inventory': 0x26, 'level': 0x41, 'hp': 0x22, 'gold_lo': 0x42}
            for s in range(16):
                if rng.random() < .5: m.uc.mem_write(p + fl['inventory'] + s, bytes([rng.randrange(1, 0xb0)]))
            m.uc.mem_write(p + fl['level'], bytes([lv])); m.uc.mem_write(p + fl['hp'], struct.pack('<HH', hp, hp + rng.randrange(50)))
            m.uc.mem_write(p + fl['gold_lo'], struct.pack('<H', rng.choice([0, 50, 3000, 60000])))
    if rng.random() < .7: m.uc.mem_write(at('reagent_stock'), struct.pack('<8H', *[rng.choice([0, 1, 7, 99, 900]) for _ in range(8)]))

def worker(a):
    run, seconds = a; rng = random.Random(run); BASEIMG = base_image()
    video = rng.choice([8, 8, 8, 8, 6, 7, 2, 0]); m = Machine().load_original(select_block(), video=video, locator=rng.choice([1, 1, 1, 0]), sound=rng.choice([4, 4, 0, 1, 2, 3]))
    cases = collections.defaultdict(list); count = collections.Counter(); t0 = time.time(); state = {'on': True}; nextk = {}
    def grab(uc, a, sz, d):
        f = a - 0x10000; count[f] += 1; c = count[f]
        if m.in_isr() and f not in (0x4c5, 0x255e, 0x507, 0x69a, 0x73b): return
        if len(cases[f]) >= KEEP or c < nextk.get(f, 1): return
        nextk[f] = c * 4 + rng.randrange(3)
        mem = bytes(uc.mem_read(0, TOP)); vid = bytes(uc.mem_read(VID[0], VID[1]-VID[0]))
        pages = {i: mem[i:i+PG] for i in range(0, TOP, PG) if mem[i:i+PG] != BASEIMG[i:i+PG]}
        pages.update({VID[0]+i: vid[i:i+PG] for i in range(0, len(vid), PG) if vid[i:i+PG] != bytes(PG)})
        cases[f].append((m.regs(), zlib.compress(pickle.dumps(pages), 1), video, dict(m.saved)))
    hooks = {f: m.uc.hook_add(UC_HOOK_CODE, grab, None, 0x10000+f, 0x10000+f) for f in F}
    keys = [0x10, 0x11, 0x14, 0x16, 0x17, 0x1e, 0x20, 0x21, 0x22, 0x0e, 0x1c, 0x1c, 0x01, 0x1c, 0x39, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x3b, 0x44, 0x15, 0x31, 0x45, 0x2f, 0x1e, 0x20, 0x12, 0x13, 0x26, 0x18, 0x19, 0x1f, 0x3c, 0x3d, 0x3e, 0x40, 0x41]
    D = [(1,1,0,'tilesets_guild_cellar'),(7,1,1,'tilesets_fagranc'),(4,2,2,'tilesets_dark_tower'),(0,4,3,'tilesets_sewer'),(1,5,4,'tilesets_moonhenge'),(1,8,5,'tilesets_unshrine'),(2,9,6,'tilesets_king')]
    ov = {'n': 0, 'next': 4}
    def rd(n, k=0, z=2): return int.from_bytes(m.uc.mem_read(at(n)+k, z), 'little')
    def wr(n, v, k=0, z=2): m.uc.mem_write(at(n)+k, (v & (1 << 8*z)-1).to_bytes(z, 'little'))
    def spells():
        for slot in range(10):
            if rng.random() < .6 and rd('prepared_spells', slot*2) == 0xffff:
                node = rd('spell_node_heap_top')
                if node > 0x4b00: return
                wr('spell_node_heap_top', node + 16)
                shape = rng.choice([[0], [1], [2], [1, 2], [3], [2, 3], [0, 1], [1, 0], [0, 2], [2, 0]]); r = []
                for x in shape: r += [x] + [rng.randrange(4, 16) for _ in range(rng.randrange(1, 4))]
                m.uc.mem_write(DS*16 + node, bytes((r + [255]*16)[:16])); wr('prepared_spells', node, slot*2); wr('prepared_spell_charges', 20, slot, 1)
    def overland(uc, a, sz, d):
        ov['n'] += 1
        if ov['n'] < ov['next']: return
        if rng.random() < .4: wr('game_hour', rng.choice([23, 6, 23]), 0, 1); wr('game_minute', 56, 0, 1); wr('evil_level', rng.randrange(8), 0, 1); wr('weekday', rng.randrange(7), 0, 1); wr('day_of_month', rng.randrange(29), 0, 1)
        k = rng.random()
        if k < .1: wr('evil_level', rng.randrange(3, 9), 0, 1); call(0xbee5, 0xb88e, DS=DS, ES=DS)
        elif k < .15:
            mob = at('army_mobs') - DS*16 + 0x20*rng.randrange(4); call(0xbc04, 0xb88e, DX=rng.randrange(1, 128), BX=rng.randrange(1, 200), DI=mob, DS=DS, ES=DS)
        elif k < .2: call(0xb9b6, 0xb88e, SI=SY['menu_line_commands'][1] if rng.random() < .1 else at('heroes') - DS*16, DS=DS, ES=DS)
        elif k < .22: wr('unshrine_phase', rng.choice([0, 3, 0xff07, 0xffff]))
        ov['n'] = 0; ov['next'] = rng.randrange(2, 12); k = rng.random()
        if k < .45:
            last, bonus, dg, tiles = rng.choice(D); lv = rng.randrange(last+1); o = rd('level_map_offsets', (dg*8+lv)*2)
            if o & 0x8000: return
            o = (o >> 8 | o << 8) & 0xffff; e = dg*4
            rooms = [rd('level_room_bitmaps', o + 128 + i*2) for i in range(64)]; rooms = [r & 255 for r in rooms if r != 0xffff and r != 0]
            if rooms and rng.random() < .8:
                r = rng.choice(rooms); wr('dungeon_entry_table', lv, e, 1); wr('dungeon_entry_table', (r << 4 | r >> 4) & 255, e+1, 1); wr('dungeon_entry_table', rng.choice([0x05, 0x50, 0x59, 0x95, 0x45, 0x54]), e+2, 1)
            spells(); m.set('CX', last); m.set('DX', bonus); m.set('BX', dg); m.set('SI', SY[tiles][1]); m.set('IP', 0x9805); m.halt(None)
        elif k < .65:
            spells(); wr('monster_reserve', rng.randrange(2, 0x7f)); wr('monster_level', rng.randrange(1, 14), 0, 1); m.set('IP', 0x9a28); m.halt(None)
        elif k < .9:
            p = at('party_mob'); cell = m.uc.mem_read(at('site_node') + rng.randrange(23), 1)[0]
            m.uc.mem_write(p + 8, bytes([cell >> 4, cell & 15, 0xff, 0xff])); m.uc.mem_write(p + 0x17, b'\x01')
            if rng.random() < .3: i = rng.randrange(18); wr('site_garrison', rd('site_garrison', i*2) ^ 0x8000, i*2)
    def call(ip, back, **r):
        for k, v in r.items(): m.set(k, v)
        m.push(back); m.set('IP', ip); m.halt(None)
    def dungeon(uc, a, sz, d):
        """start of a dungeon frame: now and then something that needs a long walk"""
        k = rng.random(); hero = SY['heroes'][1] + 0x80*rng.randrange(4)
        if k > .12: return
        room = rd('current_room_id')
        if k < .06 and rd('dungeon_index') < 7:
            i = rng.randrange(200); lv = rd('dungeon_index') << 4 | rd('dungeon_level'); cell = rng.randrange(1, 9) << 4 | rng.randrange(1, 9)
            wr('current_room_id', room & 0x7f0f); wr('room_triggers', lv, i*8, 1); wr('room_triggers', room & 15, i*8+1, 1); wr('room_triggers', cell, i*8+2, 1)
            wr('room_triggers', rd('room_triggers', i*8+3, 1) & 0x7f, i*8+3, 1)
            call(0x3af1, 0x13c7, BX=cell, DI=hero, CX=rng.choice([0, 0x0502, 0x0a01]), DS=DS, ES=DS)
        elif k < .07: call(0x4ef6, 0x13c7, DS=DS, ES=DS)
        elif k < .071: call(0x3a9d, 0x13c7, SI=SY['room_doors'][1] + 8*rng.randrange(3), DS=DS, ES=DS)
        elif k < .072: call(0x39fa, 0x13c7, SI=SY['room_doors'][1], DI=hero, DS=DS, ES=DS)
        elif k < .0725: call(0x150b, 0x13c7, DS=DS, ES=DS)
        elif k < .073: call(0x1ce7, 0x13c7, DS=DS, ES=DS)
        elif k < .0735: call(0x4dbf, 0x13c7, DI=SY['monsters'][1] if 'monsters' in SY else hero, DS=DS, ES=DS)
        elif k < .0737: call(0x9875, 0x13c7, BX=rng.randrange(4), DS=DS, ES=DS)
        elif k < .1:
            power = rng.choice([0x1ede, 0x1ee7, 0x3492, 0x34ea, 0x3612, 0x3742, 0x3746, 0x2206, 0x83a6]); it = rng.randrange(1, 0xb0)
            m.uc.mem_write(DS*16 + hero + 0x26, bytes([it, rng.randrange(1, 0xb0)])); m.uc.mem_write(DS*16 + hero + 0x36 + 6, b'\0\1')
            if power == 0x83a6: call(0x845e - 0, 0x13c7, DS=DS, ES=DS) if False else None
            else: call(power, 0x13c7, DI=hero, DS=DS, ES=DS)
        elif k < .11:                                                      # an item power used by a hero
            call(rng.choice([0x8475, 0x847a, 0x847f, 0x8496, 0x8499, 0x849a, 0x84a0, 0x84a1, 0x84a2]), 0x13c7, DI=hero, AX=0, BX=rng.randrange(4), DS=DS, ES=DS)
    def town(uc, a, sz, d):
        if rng.random() < .1: wr('quest_stage', rng.randrange(12) | rng.choice([0, 0x80, 0x4000, 0x8000]))
        if rng.random() < .03: wr('game_hour', 23, 0, 1)
        k = rng.random()
        if k < .12:                                                        # a random page with a random sub state and command
            scene = rng.choice([0, 1, 1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 9, 9, 10, 11, 12, 13, 14, 15]); wr('current_scene', scene); wr('runes_known', rng.randrange(0x10000))
            wr('menu_state', rng.choice([0xffff, 0x100, 0x180, 0x200, 0x280, 0x300, rng.randrange(0x400), rng.randrange(0x100)]))
            call(0x975b, 0x951f, AX=rng.randrange(15), DS=DS, ES=DS)
        elif k < .23:                                                      # riddles, text input and shop pages directly
            qa = rng.choice([(0x8f8d, 0x907d), (0x8fdb, 0x9089), (0x902a, 0x9094), (0x8e7a, 0x8eb7), (0x8e06, 0x8e1c)]); j = rng.randrange(7)
            if j < 3: call(0x9bf3, 0x951f, SI=qa[0], DI=qa[1], DS=DS, ES=DS)
            elif j < 5:
                w = bytes(m.uc.mem_read(DS*16 + qa[1], 14)).split(b'\0')[0]; t = b'a ' + w.title() + b' it' if rng.random() < .6 else b'nothing at all'
                m.uc.mem_write(DS*16 + 0xa6db, (t + bytes(20))[:20]); call(0x9c41, 0x951f, SI=0xa6db, DI=qa[1], DS=DS, ES=DS)
            elif j == 5: call(rng.choice([0xb352, 0xb37e]), 0x951f, AX=rng.randrange(1, 40), CX=rng.randrange(16), DS=DS, ES=DS)
            else: call(0x9758, 0x951f, AX=rng.randrange(1, 60), DS=DS, ES=DS)
        elif k < .25: call(rng.choice([0x6983, 0x6d5b, 0x6d62]), 0x951f, AX=rng.choice([0, 7, 42, 999, 0x3030, 0x3039, 0x3130]), CX=rng.choice([0, 0x80]), DI=rng.randrange(0, 7000, 2), DS=DS, ES=DS)
        elif k < .26: call(0xbc2e, 0x951f, AX=rng.randrange(31), DS=DS, ES=DS)
        elif k < .28:
            m.kbd = rng.choice([1, 0x4d, 0x4b, 0x50, 0x48, 0xcd, 0xcb, 0x2a, 0xe0, 0x1d, 0x9d]); m.push(0x202); m.push(0x1000); call(0x611, 0x951f)
    m.uc.hook_add(UC_HOOK_CODE, overland, None, 0x1b8e9, 0x1b8e9)
    m.uc.hook_add(UC_HOOK_CODE, dungeon, None, 0x113c7, 0x113c7); m.uc.hook_add(UC_HOOK_CODE, town, None, 0x1951f, 0x1951f)
    def click(m):
        """often a hot area of the current screen, sometimes anywhere"""
        ip = m.get('IP'); t = None
        if rng.random() < .85: t = 'dungeon_hot_areas' if 0x13a0 <= ip < 0x1466 else 'inventory_hot_areas' if 0x197b <= ip < 0x19da else 'spell_list_regions' if 0x90c9 <= ip < 0x9178 else 'mixing_regions' if 0x8d2a <= ip < 0x8dc1 else 'town_regions' if 0x9500 <= ip < 0x95f9 else None
        if t == 'town_regions' and rng.random() < .6: m.mouse[:2] = [rng.randrange(8, 200), rng.randrange(56, 104)]; return
        if t == 'dungeon_hot_areas' and rng.random() < .4: t = None
        if t:
            n = SY[t][3]//8; r = m.uc.mem_read(at(t) + 8*rng.randrange(n), 8); x0, x1, y0, y1 = struct.unpack('<4H', bytes(r))
            d = dict(zip(('x0','x1','y0','y1'), struct.unpack('<4H', bytes(r)))); d = {k: min(v, 400) for k, v in d.items()}
            x = rng.randrange(min(d['x0'], d['x1']), max(d['x0'], d['x1'])+1); y = rng.randrange(min(d['y0'], d['y1']), max(d['y0'], d['y1'])+1)
        else: x, y = rng.randrange(320), rng.randrange(200)
        m.mouse[0], m.mouse[1] = min(x, 319), min(y, 199)
    def script(m, tick):
        for f in [f for f in hooks if len(cases[f]) >= KEEP]: m.uc.hook_del(hooks.pop(f))      # speed
        if tick % 7 == 0:
            if rng.random() < .75: click(m); m.mouse[2] = rng.choice([1, 1, 1, 1, 2])
            else: m.kbd = rng.choice(keys); m.wr(0x1000, 0x670, m.kbd, 1)
        elif tick % 7 == 3: m.mouse[2] = 0
        if tick % 200 == 150 and 0x1997 <= m.get('IP') < 0x19d9: m.wr(0x1000, 0x672, 0x80, 1); e = m.uc.mem_read(at('inventory_hot_areas') + 32, 8); v = struct.unpack('<4H', bytes(e)); m.mouse[:] = [v[0]+2, v[2]+2, 1]
        if tick % 400 == 90: situation(m, rng)
        if tick % 60 == 0 and time.time() - t0 > seconds:
            m.push(0x951f); m.set('DS', DS); m.set('IP', rng.choice([0x443, 0x33e])); m.halt(('limit',)) if not ov.get('end') else m.halt(('time',)); ov['end'] = 1
    m.script = script
    why = None; end = t0 + seconds + 25
    for part in range(40):
        try: why = m.run(5_000_000)
        except UcError as e: why = ("error", str(e))
        if why[0] in ('time', 'exit', 'badmem', 'error', 'int', 'dos', 'trap') or time.time() > end: break
    os.makedirs(OUT, exist_ok=True); pickle.dump(dict(cases), open(f'{OUT}/r{run:04d}.pkl', 'wb'))
    return run, video, tuple(str(x) for x in why), sum(1 for v in cases.values() if v), dict(count), m.regs()['IP'], m.ticks

def safe(a):
    try: return worker(a)
    except Exception as e:
        import traceback; return a[0], 0, (traceback.format_exc()[-300:],), 0, {}, 0, 0

def merge(limit=90):
    """r*.pkl of the runs -> one file per function"""
    import glob
    per = collections.defaultdict(list)
    for f in sorted(glob.glob(OUT + '/r*.pkl')):
        for k, v in pickle.load(open(f, 'rb')).items(): per[k].append(v)
        os.remove(f)
    for k, runs in per.items():
        p = f'{OUT}/f{k:04x}.pkl'; old = pickle.load(open(p, 'rb')) if os.path.exists(p) else []
        new = [c for i in range(KEEP) for r in runs for c in r[i:i+1]]
        seen = set(); out = []
        for c in old + new:
            h = hash(c[1])
            if h not in seen: seen.add(h); out.append(c)
        
        if out: pickle.dump(out[:limit], open(p + '.t', 'wb')); os.replace(p + '.t', p)
    if not os.path.exists(OUT + '/base.bin'): open(OUT + '/base.bin', 'wb').write(base_image())

if __name__ == '__main__':
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 16; w = int(sys.argv[2]) if len(sys.argv) > 2 else 12; sec = int(sys.argv[3]) if len(sys.argv) > 3 else 60
    if n == 0: merge(); sys.exit()
    first = int(sys.argv[4]) if len(sys.argv) > 4 else 0; tot = collections.Counter()
    with mp.Pool(w, quit_with_parent) as p:
        for run, video, why, k, c, ip, tk in p.imap_unordered(safe, [(i, sec) for i in range(first, first+n)]): print(run, video, why, k, hex(ip), tk, end='; ', flush=True); tot.update(c)
    merge()
    miss = [f'{f:04x}:{F[f]}' for f in sorted(F) if f not in tot]; print(); print('never called', len(miss), ' '.join(miss))
