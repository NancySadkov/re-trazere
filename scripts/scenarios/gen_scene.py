#!/usr/bin/env python3
"""Writes scene_NN.txt: every animation script of picture PACS/ANN.PAC that can start at all is started and played to its end."""
from gen_live import *
import content
ENTER = {0: (18, ()), 0x10: (18, ()), 1: (22, ()), 2: (19, ()), 3: (21, ()), 4: (20, ()), 5: (23, ()), 6: (5, ()), 7: (7, ()), 8: (0, ()), 9: (7, ('4',)),
         0xa: (3, (0xa,)), 0xb: (3, (0xb,)), 0xc: (1, (0xc,)), 0xd: (1, (0xd,)), 0xe: (3, (0xe,)), 0xf: (None, ())}
def scene(n, door='1'):
    s = Live(f'scene_{n:02x}', f'picture A{n:02X}.PAC, {content.SCENES[n]}: every animation that can start, to its end. Written by gen_scene.py'); site, keys = ENTER[n]; s.cmd('wait 3')
    if n == 0x10: s.cmd('poke quest_stage = 1', 'poke heroes[2].inventory[15] = ITEM_PERMIT')
    if site is None:
        s.cmd('click 201 87', 'wait 4', 'poke army_mobs[0].strength = 2', 'poke army_mobs[0].x = @party_mob.x', 'poke army_mobs[0].y = @party_mob.y', 'until screen_mode_flags & 0x41 max 30', 'wait 5')
    else:
        s.cmd(f'town {site}', 'until current_scene != 0xff max 60', 'wait 5')
        for k in keys:
            if isinstance(k, int): s.cmd(f'key {door}', 'wait 3')
            else: s.cmd(f'key {k}', 'wait 3')
    if n == 0x10: s.cmd('key 2', 'wait 3', 'key esc', 'wait 3', 'click town_regions[8]', 'wait 3', 'click town_regions[11] 40 4', 'wait 3', 'click town_regions[11] 40 28', 'wait 3')          # as in town_king
    if s.get('current_scene') != n & 15 and door < '4': s.close(); return scene(n, chr(ord(door)+1))      # another shop of the town
    if s.get('current_scene') != n & 15: raise SystemExit(f'scene {n:x}: arrived at {s.get("current_scene"):x}')
    # Several times, because a start is ignored while another animation excludes it; `content.py` shows that each one ran
    for i in sorted(content.scene_scripts(n)):
        for turn in range(1 if f'{n:02x} {i:02x}' in content.LOOPS else 4 if n != 8 else 12): s.cmd(f'call start_scene_anim animation={i}', 'wait 6')
    s.cmd('wait 4', 'shot end'); s.save(); s.close()
if __name__ == '__main__':
    for n in [int(x, 16) for x in sys.argv[1:]] or range(17): scene(n)
