#!/usr/bin/env python3
"""Which things of the game do the scenarios really use?  Runs the original only and writes down what happens in it.
  content.py run [SCENARIO..] [--jobs 3]     adds to build/content.json (all LEGGO scenarios without names)
  content.py report [-v]                     every list of the game's own data against what was seen; -v: by which scenario first
The lists come from the game files (triggers, plaques, rooms, scene scripts, items, spells, pictures), not from the scenarios."""
import argparse, glob, json, os, struct, sys, threading, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, HERE + '/scenarios']
import lockstep as L, slots
from gen_live import TRIGGERS, LEVELS, Level, unpack, DS, off, word
OUT = L.ROOT + '/build/content.json'
# places in the original where a register holds what we want: address -> name (all in segment 1000)
AT = {0x3b0f: 'trigger', 0xb464: 'scene', 0xb4ee: 'anim', 0xb592: 'anim_end', 0x7e65: 'effect', 0x83bd: 'use', 0x976a: 'town', 0x1e33: 'song', 0x3655: 'plaque', 0x3458: 'command', 0x2c0a: 'cast', 0x458a: 'hit', 0x467e: 'kill', 0x540d: 'square', 0x5413: 'room', 0x429c: 'strike'}
DUNGEON = ('Guild cellar', 'Fagranc', 'Dark Tower', 'Sewer', 'MoonHenge', 'UnShrine', 'The King')
SITES = 'Leercote Zorendorf Delmortis Creyndor Martindale Hightower Smathost Treihadwyl Goriah Pongbarn Hills_End Ebs_Pass Grogurst Balenhalm Titanshal Boot_Hill Daks_Pond Brodfird The_King Fagranc MoonHenge Dark_Tower Ancient UnShrine'.split()
SCENES = 'King Ancient Fagranc Dark_Tower MoonHenge UnShrine Keep Town Village Guild Blacksmith Apothecary Temple Tavern Artificer Enemy_banner King_audience'.split()
CLASSES = ('Berserker', 'Runemaster', 'Troubadour', 'Assassin')
EFFECTS = 'damage healing dispell speed paralyze antimage thrall make_weapon teleport regeneration disrupt vivify'.split()

class Seen:
    """what one scenario did"""
    def __init__(s): s.d = {}; s.scene = None
    def add(s, kind, *k): s.d.setdefault(kind, set()).add(' '.join(str(x) for x in k))

old_event = L.Live.event
def event(s, x):
    r = old_event(s, x)
    if x[1] == L.SITE:
        n = s.opt['at'][x[2]-1]
        if n[0] == '@': s.hits.append((n[1:], *x[3]))
    return r
old_step = L.Session.step
def step(s, count=1, mask=None):
    side = s.sides[0]; side.hits = []
    try: return old_step(s, count, mask)
    finally:
        try: look(s, side)
        except AttributeError: pass

def look(s, side):
    q = s.seen; g = s.get; b = s.st[0].blocks['image']
    raw = lambda name, n, o=0: b[(L.SYM[name][0]-0x1000)*16 + L.SYM[name][1] + o:][:n]
    lv = g('dungeon_index') << 4 | g('dungeon_level'); mode = g('screen_mode_flags')
    blow = []; before = s.monsters; w = None
    for n, ax, bx, cx, dx in side.hits:
        if n == 'trigger': q.add('trigger', f'{dx & 255:02x} {dx >> 8:02x} {bx & 255:02x}')
        elif n == 'scene': s.scene = bx & 255; q.add('scene', f'{s.scene:02x}')
        elif n in ('anim', 'anim_end') and getattr(s, 'scene', None) is not None: q.add(n, f'{s.scene:02x} {ax if n == "anim" else cx:02x}')
        elif n == 'effect': q.add('effect', bx & 255, 'none' if dx & 255 >= 12 else 'monster' if dx & 255 >= 4 else CLASSES[g(f'heroes[{dx & 3}].hero_class')])
        elif n == 'use': q.add('use', bx >> 3)
        elif n == 'town': q.add('town', f'{bx & 15:x} {g("menu_state") & 0xffff:04x} {ax & 255:x}')
        elif n == 'song': q.add('song', ax & 7)
        elif n == 'plaque': q.add('plaque', f'{g("dungeon_index")} {dx & 255:x} {dx >> 8:02x} {cx & 255:02x}')
        elif n == 'command': q.add('command', cx & 255)
        elif n == 'cast': q.add('cast', 1)
        elif n == 'square': q.add('square', f'{lv:02x} {bx >> 1 & 15:x}{bx >> 5 & 15:x}')
        elif n == 'room': q.add('room', f'{lv:02x} {bx & 15:x} {"random" if bx & 0x8000 else "fixed"}')
        elif n == 'strike':
            h = dx >> 8; w = None
            if h < 4: e = g(f'heroes[{h}].equipment[6]'); w = g(f'heroes[{h}].inventory[{e}]') if e < 16 else 0; q.add('weapon', w)
            elif h < 12:
                o = before.get(h-4) or s.monsters.get(h-4)
                if o: q.add('monster_strikes', o[0])
        elif n in ('hit', 'kill'):
            if n == 'hit' and w is not None: q.add('weapon_wounds', w); w = None
        if n in ('hit', 'kill'): blow.append((n, (bx & 255) - 4 if n == 'hit' else (bx >> 1) - 4))
    if mode & 0x40 or s.scene_loaded():
        q.add('site', g('current_site')); q.add('site_scene', g('current_site'), g('current_scene')); q.add('site_quest', g('current_site'), g('quest_stage') & 0x7f)
    acts = raw('monster_actors', 16); files = raw('monster_sprite_files', 4)
    if any(struct.unpack('<8H', acts)[i] != 0xffff for i in range(8)):
        ds = (L.SYM['monster_actors'][0]-0x1000)*16; now = {}
        for i, p in enumerate(struct.unpack('<8H', acts)):
            if p == 0xffff: continue
            m = b[ds+p:ds+p+16]; st = b[ds+(m[14] | m[15] << 8):][:16]
            if len(m) < 16 or st[6] > 3: continue
            f = files[st[6]]; hp = st[0] | st[1] << 8; now[i] = (f, hp); q.add('monster', f)
            for k in range(8):
                if m[13] >> k & 1: q.add('monster_flag', k)
        s.monsters = now
    else: s.monsters = {}
    for n, i in blow:
        o = before.get(i) or s.monsters.get(i)
        if o: q.add('monster_hurt' if n == 'hit' else 'monster_killed', o[0])
    if g('field_battle_flag') & 0x80: q.add('battle_files', ' '.join(f'{x:02x}' for x in files))
    for h in range(4):
        c = g(f'heroes[{h}].hero_class')
        if c > 3: continue
        inv = [g(f'heroes[{h}].inventory[{i}]') for i in range(16)]
        for i in inv:
            if i: q.add('carried', i)
        for k in range(9):
            e = g(f'heroes[{h}].equipment[{k}]')
            if e < 16 and inv[e]: q.add('equipped', inv[e]); q.add('equipped_by', c, inv[e])
        a = g(f'heroes[{h}].action')
        if a != 0xff: q.add('hero_action', CLASSES[c], a & 15)
        for k in range(16):
            if g(f'heroes[{h}].order') >> k & 1: q.add('hero_order', CLASSES[c], k)
    q.add('quest', g('quest_stage') & 0x7f); q.add('songs_known', g('songs_known'))

def scene_loaded(s): return False
L.Live.event = event; L.Session.step = step; L.Session.scene_loaded = scene_loaded
old_init = L.Session.__init__
def init(s, *a, **k): old_init(s, *a, **k); s.seen = Seen(); s.monsters = {}; s.scene = None; LAST[threading.get_ident()] = s.seen
L.Session.__init__ = init; LAST = {}

def run(names, jobs, out):
    # a gate that logs the registers at its sites
    t = open(L.SCN + '/lsgate.asm', 'rb').read().replace(b'\r\n', b'\n'); old = b'\nae_1:   JMP event\n'; assert t.count(old) == 1
    os.makedirs(L.TMP + '/content', exist_ok=True); f = L.TMP + '/content/gate.asm'
    open(f, 'wb').write(t.replace(old, b'\nae_1:   MOV CX,f_ax\n        MOV DX,f_bx\n        MOV SI,f_cx\n        MOV DI,f_dx\n        JMP event\n')); os.environ['LSGATE_ASM'] = f
    p = L.original()
    for a, n in AT.items(): p.func['@' + n] = (0, a)
    ns = argparse.Namespace(at=['@' + n for n in AT.values()], present=False, cycles=None, cycles_b=None, video=None, keep=False, verify=False, fresh=True, cover=False, driver_b=None, keep_going=False)
    L.gate(); todo = [L.find_scenario(n) for n in names] or sorted(glob.glob(L.SCN + '/*.txt')); lock = threading.Lock(); bad = []; total = len(todo); t0 = time.time()
    data = json.load(open(out)) if os.path.exists(out) else {}
    def work():
        while True:
            with lock:
                if not todo: return
                n = todo.pop(0)
            k = os.path.splitext(os.path.basename(n))[0]
            try: ok, t = L.play(n, [p], f'{L.TMP}/content/{k}', ns)
            except Exception as e: ok, t = False, f'ERROR {k}: {e!r}'
            with lock:
                print(t.split('\n')[0] if ok else t[:600], flush=True)
                if ok: data[k] = {a: sorted(b) for a, b in LAST[threading.get_ident()].d.items()}; json.dump(data, open(out + '.new', 'w')); os.replace(out + '.new', out)
                else: bad.append(k)
    th = [threading.Thread(target=work) for _ in range(jobs)]; [t.start() for t in th]; [t.join() for t in th]
    print(f'{total-len(bad)} of {total} recorded, {time.time()-t0:.0f} s', *bad); return 1 if bad else 0

# ------------------------------------------------------------------ what there is
LOOPS = set()
def scene_scripts(n):
    """{animation: why it can start} of file A0n.PAC; numbers are big-endian"""
    d = unpack(open(f'{L.ROOT}/game/PACS/A{n:02X}.PAC', 'rb').read()); be = lambda o: d[o] << 8 | d[o+1]
    chance, scripts, initial = be(4), be(6), be(12); o = initial
    why = {i: f'chance {d[chance+i]}' for i in range(32) if d[chance+i] < 255}      # starts when a random byte is above it: 255 never
    while not d[o] & 0x80: why.setdefault(be(o), 'initial'); o += 2
    todo = list(why)
    while todo:
        i = todo.pop(); o = scripts + be(scripts + 2*i)
        for _ in range(400):
            c = d[o]; o += 1
            if c == 0xff: break
            if c & 0x80:
                c &= 0x1f
                if c == i: LOOPS.add(f'{n:02x} {i:02x}'); break          # starts again: never ends
                if c not in why: why[c] = f'by script {i:x}'; todo.append(c)
    return why
def lists():
    from gen_common import ITEMS, item_name, item_category, item_spell
    r = {}
    r['trigger'] = {f'{t[0]:02x} {t[1]:02x} {t[2]:02x}': f'type {t[3] & 63:x}' for t in TRIGGERS if t[0] < 0x80}
    r['anim'] = {f'{n:02x} {i:02x}': f'{SCENES[n]}: {w}' for n in range(17) for i, w in scene_scripts(n).items()}
    r['anim_end'] = {k: v for k, v in r['anim'].items() if k not in LOOPS}; r['scene'] = {f'{n:02x}': SCENES[n] for n in range(17)}
    r['effect'] = {f'{i} {w}': EFFECTS[i] for i in range(12) for w in CLASSES + ('monster', 'none')}
    r['carried'] = {str(i): item_name(i) for i in range(1, 179)}; r['equipped'] = {str(i): item_name(i) for i in range(1, 179) if item_category(i) and ITEMS[i]['flags'] & 15 != 15}
    r['equipped_by'] = {f'{c} {i}': f'{CLASSES[c]}: {item_name(i)}' for i in range(1, 179) if item_category(i) for c in range(4) if not ITEMS[i]['flags'] >> c & 1}
    for k in [k for k in r['equipped'] if 0x5e <= int(k) <= 0x65 or int(k) in (0x83, 0x84)]: del r['equipped'][k]          # reagent bags and lucky charms are used up when equipped
    r['equipped_by'] = {k: v for k, v in r['equipped_by'].items() if k.split()[1] in r['equipped']}
    r['use'] = {str(i): item_name(i) for i in range(1, 179) if ITEMS[i]['flags'] & 0x30 >= 0x20 and ITEMS[i]['flags'] & 15 != 15}
    tiles = {}
    for n, name in enumerate(('tilesets_guild_cellar', 'tilesets_fagranc', 'tilesets_dark_tower', 'tilesets_sewer', 'tilesets_moonhenge', 'tilesets_unshrine', 'tilesets_king')):
        for i in range(L.SYM[name][3] if len(L.SYM[name]) > 3 else 4): tiles.setdefault(str(DS[off(name)+i]), f'{DUNGEON[n]} level {i >> 2}')
    r['monster'] = {str(i): tiles.get(str(i), 'not in a dungeon table') for i in range(0x1a)}          # 1a-21 are the heroes
    for k in ('monster_hurt', 'monster_killed', 'monster_strikes'): r[k] = r['monster']
    r['weapon'] = {str(i): item_name(i) for i in [0, *range(0x42, 0x5d)]}; r['weapon_wounds'] = r['weapon']
    r['monster_flag'] = {str(i): n for i, n in enumerate('haste caster phantom teleport antimage erratic enthralled follower'.split())}
    r['room'] = {f'{c:02x} {t & 15:x} fixed': f'{DUNGEON[c >> 4]} level {c & 15}' for c in LEVELS for _, t in Level(c).placed}
    r['square'] = {f'{c:02x} {x:x}{y:x}': f'{DUNGEON[c >> 4]} level {c & 15}' for c in LEVELS for x in range(16) for y in range(16) if Level(c).exists(x, y)}
    r['site'] = {str(i): n for i, n in enumerate(SITES)}; r['quest'] = {str(i): '' for i in range(14)}; r['song'] = {str(i): '' for i in range(8)}
    r['command'] = {str(i): n for i, n in enumerate('push take look open shut class_action'.split())}
    r['hero_order'] = {f'{c} {i}': n for c in CLASSES for i, n in enumerate('push take look open shut class_action off-hand weapon selected_item'.split()) if i != 5 or c in ('Berserker', 'Assassin')}
    pl = {}
    for n in range(7):
        d = unpack(open(f'{L.ROOT}/game/SPIT/M{0x80+n:02X}.PAC', 'rb').read()); o = 0x20
        while not d[o] & 0x80 and o < 0x60: pl[f'{n} {d[o]:x} {d[o+1]:02x} {d[o+2]:02x}'] = f'{DUNGEON[n]} text {d[o+3]}'; o += 4
    r['plaque'] = pl
    return r

def report(out, verbose):
    data = json.load(open(out)); L_ = lists(); short = 0; print(f'{len(data)} scenarios')
    for k, want in L_.items():
        by = {}
        for n in sorted(data):
            for x in data[n].get(k, ()): by.setdefault(x, n)
        miss = [x for x in want if x not in by]; extra = [x for x in by if x not in want]; short += bool(miss)
        print(f'{k:16} {len(want)-len(miss):4} of {len(want):4}' + (f'   (also {len(extra)} others)' if extra else ''))
        for x in miss[:None if verbose else 40]: print(f'      missing {x}: {want[x]}')
        if verbose:
            for x in by: print(f'      {x}: {want.get(x, "-")}  <- {by[x]}')
    return 1 if short else 0

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument('cmd', choices=['run', 'report']); p.add_argument('names', nargs='*'); p.add_argument('--jobs', type=int, default=3); p.add_argument('--out', default=OUT); p.add_argument('-v', action='store_true')
    a = p.parse_args(); sys.exit(run(a.names, a.jobs, a.out) if a.cmd == 'run' else report(a.out, a.v))
