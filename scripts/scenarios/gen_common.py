"""Common parts of the scenario generators gen_*.py: tables of the original program and the "arena", a flat dungeon room in which heroes and
monsters are placed by poke. Every generator writes its scenarios beside itself: python scripts/scenarios/gen_spells.py"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(HERE))
from lockstep import original, SYM, TYPES
IMG = original().img
BERSERKER, TROUBADOUR, ASSASSIN, RUNEMASTER = range(4)         # hero numbers; the classes are 0, 2, 3, 1
HASTE, CASTER, PHANTOM, TELEPORT, ANTIMAGE, ERRATIC, THRALL, FOLLOWER = 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80
FROZEN = 0xff

# ------------------------------------------------------------------ tables of the original
def data(name, off=0, n=None):
    sg, o, t, z = SYM[name]; a = (sg-0x1000)*16 + o + off; return IMG[a:a + (z if n is None else n)]
def word(b, i=0): return b[i] | b[i+1] << 8
def word_list(name):
    b = data(name); r = []; i = 0
    while i < len(b): r.append(b[i+1:i+1+b[i]].decode('latin1')); i += 1 + b[i]
    return r
WORDS = word_list('word_list'); ITEM_WORDS = word_list('item_word_list')
RUNES = ['forward', 'surround', 'missile', 'continuous', 'damage', 'healing', 'dispell', 'speed', 'paralyze', 'antimage', 'thrall', 'make_weapon', 'teleport', 'regeneration', 'disrupt', 'vivify']
ITEMS = [dict(zip(('icon', 'colour', 'word1', 'word2', 'flags', 'param', 'quick_icon', 'quick_colour'), data('item_types', 8*i, 8))) for i in range(179)]
def item_name(i): return ' '.join(''.join(c for c in ITEM_WORDS[w] if ' ' <= c < '\x7f').strip() for w in (ITEMS[i]['word1'], ITEMS[i]['word2']) if w < len(ITEM_WORDS))
def item_category(i):
    t = data('item_category_thresholds'); return next((c for c in range(8, 0, -1) if i >= t[c]), 0)
def item_spell(n):
    """rune numbers of built-in spell n"""
    a = (0x34bf-0x1000)*16 + word(data('item_spell_ptrs', 2*n, 2)); r = []
    while not IMG[a] & 0x80: r.append(IMG[a]); a += 1
    return r
def rune(x): return RUNES.index(x) if isinstance(x, str) else x

# ------------------------------------------------------------------ writing a scenario
POOL = SYM['node_pool'][1]; MON = 0; SPELLS = 60                # node_pool: nodes 0-15 monsters and their stats, 60-69 prepared spells
CLASS = (0, 2, 3, 1)
class Scenario:
    def __init__(s, name, text): s.name = name; s.l = [f'# {text}', f'# written by {os.path.basename(sys.argv[0])}']
    def add(s, *lines): s.l += lines; return s
    def note(s, text): return s.add('# ' + text)
    def poke(s, var, *v): return s.add(f'poke {var} = ' + ' '.join(hex(x) if isinstance(x, int) and x > 9 else str(x) for x in v))
    def expect(s, var, op, v): return s.add(f'expect {var} {op} {v:#x}' if isinstance(v, int) else f'expect {var} {op} {v}')
    def wait(s, n): return s.add(f'wait {n}')
    def shot(s, n): return s.add(f'shot {n}')
    def key(s, *k): return s.add('key ' + ' '.join(k))
    def save(s):
        with open(f'{HERE}/{s.name}.txt', 'w', encoding='utf8', newline='\n') as f: f.write('\n'.join(s.l) + '\n')
        print(f'{s.name}: {len(s.l)} lines'); return s
    # ---- the arena
    def dungeon(s, n=0, every=1):
        """start in dungeon n; the room becomes flat and empty"""
        s.add('wait 3', f'dungeon {n}', 'wait 22', 'until heroes[3].cell.x < 0x80 max 20')
        s.poke('monster_reserve', 0x8000); s.poke('reinforcements_enabled', 0); s.poke('fixture_count', 0xffff); s.poke('door_count', 0xffff)
        s.poke('trigger_cell_map', *[0]*100); s.poke('inscription_offsets[0]', 0)
        return s.add(f'every {every}') if every > 1 else s
    def battle(s, army=0, every=1, strength=2):
        """a battle in the open field against army slot 0-7 (its pictures)"""
        s.add('wait 3', 'click 201 87', 'wait 4'); s.poke(f'army_mobs[{army}].strength', strength)
        s.add(f'poke army_mobs[{army}].x = @party_mob.x', f'poke army_mobs[{army}].y = @party_mob.y', 'until screen_mode_flags & 0x41 max 30', 'wait 5', 'key 2', 'wait 12', 'expect field_battle_flag == 0x80')
        s.poke('monster_reserve', 0x8000)
        return s.add(f'every {every}') if every > 1 else s
    def floor(s, special={}):
        """floor of the arena: 8 x 8 cells of tile 18h with the exits of the room; special: {(x, y): tile}"""
        t = [0]*100; o = [0xc0]*100
        for y in range(1, 9):
            for x in range(1, 9): t[y*10+x] = 0x18; o[y*10+x] = 0
        for (x, y) in ((5, 0), (0, 4), (9, 4), (5, 9)): t[y*10+x] = 1; o[y*10+x] = 0xb0
        for (x, y), v in special.items(): t[y*10+x] = v; o[y*10+x] = 0xc0 if v == 0 or v >= 0xc0 else 0xb1 if 0xa0 <= v < 0xb0 else 0
        s.tiles = t; s.occ = o; return s
    def heroes(s, cells=((2, 7), (4, 7), (6, 7), (4, 5)), **f):
        """full health, no effects; f: field=value for all heroes, field=(4 values) for each"""
        d = dict(hp=60, hp_max=60, luck=6, luck_max=6, flags=0, facing=0, delay=0, sprite_frame=0, action=0xff, path_steps_left=0xff, held_index=0xff); d.update(f)
        for i, c in enumerate(cells):
            if c is None: s.poke(f'heroes[{i}].cell', 0x8080); continue
            x, y = c; s.poke(f'heroes[{i}].cell', x | y << 8); s.poke(f'heroes[{i}].target', 0xffff); s.poke(f'heroes[{i}].order', 0); s.occ[y*10+x] = 0xf0 + i
            for k, v in d.items(): s.poke(f'heroes[{i}].{k}', v[i] if isinstance(v, (tuple, list)) else v)
        return s
    def monsters(s, *l):
        """l: dicts x y hp level flags delay rank colour vulnerable item facing. Writes all 8 slots, forgets all spells"""
        n = [0xff]*256; p = []
        for i, m in enumerate(l):
            g = lambda k, d: m.get(k, d); a = POOL + i*32; hp = g('hp', 100); hm = g('hp_max', hp); st = a + 16; fc = g('facing', 2)
            n[i*32:i*32+16] = [m['x'], m['y'], 0xff, 0xff, 0xff, g('frame', fc), 0, 0, 0, 0, 0xff, g('delay', FROZEN), fc, g('flags', 0), st & 255, st >> 8]
            n[i*32+16:i*32+32] = [hp & 255, hp >> 8, g('level', 2), g('prey', 0xff), 0xff, g('speed', 14), g('rank', 0), g('colour', 0x60), g('item', 0xff), 0xff, 0x80 if g('vulnerable', 1) else 0, 0xff, hm & 255, hm >> 8, 0xff, 0xff]
            if m['x'] < 10: s.occ[m['y']*10+m['x']] = 0xf4 + i
            p.append(a)
        s.poke('monster_actors', *(p + [0xffff]*(8-len(p)))); s.poke('node_pool', *n)
        for k in ('missile_spell_nodes', 'continuous_spell_nodes'): s.poke(k, *[0xffff]*16)
        for k in ('missile_count', 'continuous_spell_count', 'effect_flash_count', 'spell_node_free_list'): s.poke(k, 0xffff)
        return s.poke('spell_node_heap_top', POOL + 256)
    def room(s):
        """writes the floor and who stands on it; before the first frame of a test"""
        s.poke('room_tiles', *s.tiles); return s.poke('occupancy_map', *s.occ)
    def redraw(s): return s.add('call draw_room_floor')
    def spell(s, slot, *runes, charges=50):
        r = [rune(x) for x in runes]; a = SPELLS + slot; s.poke(f'node_pool[{a*16}]', *(r + [0xff]*(16-len(r)))); s.poke(f'prepared_spells[{slot}]', POOL + a*16); return s.poke(f'prepared_spell_charges[{slot}]', charges)
    def click(s, x, y):
        """a click on a cell of the room"""
        return s.add(f'click {160 + 16*(x-y)} {14 + 8*(x+y)}')
    def strike(s, h):
        """hero h attacks the nearest monster with what he has in his hand (bit 7 of the orders, as the rally button sets it); a click beside a monster alone is no attack"""
        return s.poke('selected_hero', h).add(f'poke heroes[{h}].target = @heroes[{h}].cell').poke(f'heroes[{h}].delay', 0).poke(f'heroes[{h}].path_steps_left', 0xff).poke(f'heroes[{h}].order', 0x80)
    def mon(s, i, field):
        """variable name of a field of monster i"""
        for t, o in (('Monster', 0), ('MonsterStats', 16)):
            for off, nm, ty in TYPES.fields[t]:
                if nm == field and field != 'stats': return f'node_pool+{i*32+o+off}'
        raise KeyError(field)
