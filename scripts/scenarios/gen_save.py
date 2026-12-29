#!/usr/bin/env python3
"""Writes save_*.txt: saving, loading and the disk menu. The saves that the original writes here are kept in saves/. The files that both
programs write are compared byte for byte, so a save of the rebuild is one of the original.   lockstep.py suite save_ runs them all."""
import os
HERE = os.path.dirname(os.path.abspath(__file__))
IDLE = 'wait idle'
def ks(*k): return [x for q in k for x in ('key ' + q, IDLE)]
def write_slot(n): return ks('numlock', 'f10', str(n), 'enter', 'enter')
def load_slot(n): return ks('numlock', 'f1', str(n), 'enter', 'enter')
INV_TOWN = ['click town_regions[4]', IDLE]; INV_DUNGEON = ['click dungeon_hot_areas[2]', IDLE]; EXIT = ['click inventory_hot_areas[4]', 'wait 6']
TOWN = ['until screen_mode_flags & 0x40 max 60', 'wait 6']
KEEP = []
BOSSES = (2, 4, 0x36, 0x62), (5, 0, 0x85, 0x57), (6, 2, 0x88, 0x15)        # dungeon, level, room, cell: beside the cell that calls the boss
def out(name, text, *lines):
    l = [f'# {text}', '# written by gen_save.py']
    for x in lines: l += [x] if isinstance(x, str) else x
    open(f'{HERE}/save_{name}.txt', 'w', newline='\n').write('\n'.join(l) + '\n')
def keep(n, name): KEEP.append(name); return f'savefile LEGEND{n:02d}.SAV {name}'

out('1_slots', 'All ten slots: save with different values, overwrite one, load all again', 'wait 3', 'town 1', TOWN, INV_TOWN,
    [x for n in range(10) for x in [f'poke heroes[0].hp = {20+n}'] + write_slot(n)],
    'poke heroes[0].hp = 40', write_slot(3), 'shot saved',
    [x for n in (0, 9, 3, 1, 2, 4, 5, 6, 7, 8) for x in load_slot(n) + [f'expect heroes[0].hp == {40 if n == 3 else 20+n}']], 'shot loaded', EXIT, 'shot town', [f'savefile LEGEND{n:02d}.SAV' for n in range(10)])
out('2_menu', 'Disk menu: cancel at every step, wrong keys, missing file, file that is no saved game, quit question', 'file LEGEND05.SAV load.txt', 'wait 3', 'town 1', TOWN, INV_TOWN, 'poke heroes[0].hp = 33',
    ks('numlock', 'esc'), ks('numlock', 'space', 'space'), ks('numlock', 'f1', 'esc', 'space'), ks('numlock', 'f1', 'a', 'space'), ks('numlock', 'f1', '2', 'esc', 'space'),
    ks('numlock', 'f10', 'q', 'space'), ks('numlock', 'f10', '2', 'esc', 'space'), 'shot cancelled', load_slot(7), 'shot missing', load_slot(5), 'shot no_save_file', 'expect heroes[0].hp == 33', 'expect current_site == 1',
    'click inventory_hot_areas[3]', IDLE, 'shot by_icon', ks('f5'), 'shot quit_question', ks('n', 'esc', 'space'), 'shot after', EXIT, 'click inventory_hot_areas[4]', 'wait 5')
out('3_quit', 'Quit from the disk menu', 'wait 3', 'town 1', TOWN, INV_TOWN, 'key numlock', IDLE, 'key f5', IDLE, 'key y', 'wait exit')
out('4_dungeons', 'Save inside every dungeon and before every boss, from the inventory', 'wait 3', [x for d in range(7) for x in [f'dungeon {d}', 'wait 25'] + INV_DUNGEON + write_slot(d) + EXIT + ['wait 4']],
    [x for i, (d, l, r, c) in enumerate(BOSSES) for x in [f'dungeon {d} {l} {r:#x} {c:#x}', 'wait 10'] + INV_DUNGEON + write_slot(7+i) + EXIT + ['wait 4']],
    [keep(d, f'dungeon_{d}') for d in range(7)], [keep(7+i, f'before_boss_{b[0]}') for i, b in enumerate(BOSSES)])
out('5_load_dungeons', 'Load the saves of all dungeons through the disk menu, play on in each', [f'file LEGEND{d:02d}.SAV dungeon_{d}.sav' for d in range(7)], 'wait 3', 'town 1', TOWN, INV_TOWN,
    [x for d in range(7) for x in load_slot(d) + [f'expect dungeon_index == {d}'] + EXIT + [f'shot d{d}', 'key enter', 'wait 15'] + (INV_DUNGEON if d < 6 else [])])
out('6_states', 'Saves of a new game, with armies on the way, with a dead hero', 'wait 3', 'town 1', TOWN, INV_TOWN, write_slot(0), keep(0, 'new_game'), EXIT, 'click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 3', 'poke game_hour = 23', 'poke game_minute = 50', 'poke site_garrison[0] = 0x80ff', 'poke site_garrison[8] = 0x8100', 'until game_hour == 1 max 60', 'wait 40',
    'town 1', TOWN, INV_TOWN, write_slot(1), EXIT, 'poke heroes[1].cell = 0x8080', 'poke heroes[1].hp = 0', 'poke heroes[0].inventory[14] = 0x9a', 'poke dead_heroes_mask = 2', INV_TOWN, 'shot dead', write_slot(2), keep(1, 'armies'), keep(2, 'dead_hero'))
out('7_spells', 'Save with a prepared spell', [l for l in open(HERE + '/mixing.txt').read().split('shot stored')[0].split('\n') if l and l[0] != '#'], 'click mixing_regions[2]', 'wait 10', 'shot out', INV_TOWN, write_slot(1), 'shot saved', keep(1, 'spells'))
for i, (n, t) in enumerate((('armies', 'armies on the way'), ('dead_hero', 'a dead hero'), ('spells', 'prepared spells')), 8):
    out(f'{i:x}_load_{n}', f'Start with the save with {t}, play on, save again', f'set load {n}', IDLE, 'shot inventory', EXIT, 'wait 10', 'shot town', 'click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 60', 'shot map', 'town 2', TOWN, INV_TOWN, write_slot(4), 'savefile LEGEND04.SAV')
out('b_load_bosses', 'Load the saves before the bosses, play on', [f'file LEGEND{i:02d}.SAV before_boss_{b[0]}.sav' for i, b in enumerate(BOSSES)], 'wait 3', 'town 1', TOWN, INV_TOWN,
    [x for i, b in enumerate(BOSSES) for x in load_slot(i) + [f'expect dungeon_level == {b[1]}'] + EXIT + [f'shot b{b[0]}', 'key enter', 'wait 15'] + (INV_DUNGEON if i < 2 else [])])
out('c_load_new_game', 'Start with the save of a new game', 'set load new_game', IDLE, EXIT, 'wait 10', 'click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 20')
