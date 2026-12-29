"""Scenarios mon_*: all 26 monster picture files with all 40 frames, fights with every type, monster spells, upgrades, reinforcements, bosses, death and loot."""
import sys
from gen_common import *
FILES = [[(4*g+k) % 26 for k in range(4)] for g in range(7)]
def load(s, g): return s.poke('monster_sprite_files', *FILES[g]).add('call load_monster_sprites')

def pictures():
    for part, groups in enumerate((range(0, 4), range(4, 7))):
        s = Scenario(f'mon_pictures{part+1}', 'files SPIT/Mnn: ' + ' '.join(f'{x:02d}' for g in groups for x in FILES[g]) + ': all frames 0-39 in all states (hidden, teleport, turned back, frozen)'); s.dungeon(every=2)
        for g in groups:
            load(s, g)
            for f in range(0, 40, 2):
                m = [dict(x=1+2*(i & 3), y=2+2*(i >> 2), rank=i & 3, colour=8*FILES[g][i & 3] + (f//2+i) % 8, frame=f+(i >> 2), facing=(f+i) & 3, flags=(0, PHANTOM, TELEPORT, THRALL)[(f//2+i) & 3] if f % 8 == 0 else 0) for i in range(8)]
                s.floor().heroes(((8, 8), (7, 8), (6, 8), (5, 8))).monsters(*m)
                if f % 16 == 0: s.poke(s.mon(1, 'entered_room'), 0)
                s.room().wait(1)
                if f == 20: s.shot(f'files{FILES[g][0]:02d}')
        s.save()

def fights():
    for part, groups in enumerate((range(0, 4), range(4, 7))):
        s = Scenario(f'mon_fight{part+1}', 'monsters of all types fight the party on their own: walkers, casters, erratic, hidden, teleporting, enthralled and paralysed ones'); s.add('set sound 4'); s.dungeon(every=4)
        for n, g in enumerate(groups):
            load(s, g); s.note(f'files {FILES[g]}'); m = []
            for i in range(8):
                fl = (0, HASTE, CASTER, TELEPORT, PHANTOM, ERRATIC, THRALL, CASTER | ANTIMAGE)[(i+n) & 7]
                m.append(dict(x=1+i, y=1 + (i & 1), rank=i & 3, colour=8*FILES[g][i & 3]+i, flags=fl, delay=1+i, hp=40+20*i, level=1+3*n, vulnerable=i & 1, item=(0xff, 0x45, 0x5d, 0x73)[i & 3]))
            s.poke('quest_stage', 2*n); s.floor().heroes(hp=250, hp_max=250).monsters(*m).room(); s.key('enter').wait(28)
            if n & 1: s.shot(f'files{FILES[g][0]:02d}')
            s.spell(0, 'surround', 'paralyze').key('1').wait(24).key('space').wait(8)
        s.save()

def spells():
    s = Scenario('mon_spells', 'monster_cast_spell in all quest stages: attacks, buffs for others, Dispell on continuous spells, combo spells'); s.add('set sound 4'); s.dungeon(every=2); load(s, 0)
    for k in range(26):
        st = (0, 1, 2, 3, 6, 7, 6, 7)[k & 7]; s.note(f'quest stage {st}'); s.poke('quest_stage', st)
        s.floor().heroes(hp=250, hp_max=250).monsters(dict(x=2, y=2, delay=1, flags=CASTER, level=1+k % 9), dict(x=6, y=2, delay=1, flags=CASTER | HASTE, rank=1, colour=0x8a), dict(x=7, y=4, rank=2, flags=ERRATIC), dict(x=3, y=1, delay=1, flags=CASTER | THRALL, rank=3)).room()
        if k % 3 == 2: s.spell(0, 'surround', 'continuous', 'damage').key('1')
        s.wait(9)
    s.shot('last').save()

def upgrades():
    s = Scenario('mon_upgrades', 'monster_upgrade_handlers: health, level, speed; then reinforcements out of a large reserve through the exits, with abilities'); s.dungeon(every=2)
    s.floor().monsters(dict(x=4, y=2, hp=10, level=1, speed=10)).heroes(hp=250, hp_max=250).room()
    for i in range(24): s.add(f'call upgrade_monster_stat points=9 monster={POOL:#x}', 'wait 1')
    s.expect(s.mon(0, 'level'), '>', 1).expect(s.mon(0, 'speed'), '>', 10).add('call set_monster_rank_sprite ' + f'monster={POOL:#x}').wait(1)
    s.poke('reinforcements_enabled', 1).poke('monster_reserve', 120).wait(150).expect('monster_actors[1]', '!=', 0xffff).shot('reserve')
    s.note('the sleeping reserve wakes: frame counter 0'); s.floor().monsters().room().poke('monster_reserve', 0x80f0)
    for i in range(12): s.poke('frame_counter', 0xff).wait(3)
    s.save()

def bosses():
    s = Scenario('mon_bosses', 'create_boss_encounter in dungeon 2, 5 and the others; only mystic weapons hurt them; what they leave'); s.add('set sound 4'); s.dungeon(every=3)
    for n, d in enumerate((2, 5, 4)):
        s.note(f'dungeon {d}'); s.poke('dungeon_index', d); s.floor().heroes(((2, 7), (4, 7), (6, 7), (7, 8)), hp=250, hp_max=250).monsters().room()
        s.add('call create_boss_encounter').wait(3).expect('monster_actors[0]', '==', POOL + 256).expect(s.mon(8, 'type_flags'), '==', 0).shot(f'boss{n}')
        s.spell(0, 'missile', 'damage', 'damage', 'disrupt').key('1').wait(1).click(4, 4).wait(9)
        for w in (0x45, 0x5a):
            s.poke('heroes[0].inventory[3]', w).poke('heroes[0].equipment[6]', 3).poke('heroes[0].delay', 0).poke('occupancy_map', *s.occ).poke('occupancy_map[34]', 0xf4).poke('node_pool[256]', 4, 3).poke('heroes[0].cell', 0x0404).poke('selected_hero', 0).click(4, 3).wait(12)
        s.poke('node_pool[272]', 1, 0).key('enter').wait(20).shot(f'dead{n}')
    s.poke('dungeon_index', 0).save()

def death():
    s = Scenario('mon_death', 'every hero kills monsters of every rank with a blow and a spell: experience, floor items, the message line; paralysed ones share the experience'); s.add('set sound 4'); s.dungeon(every=2); load(s, 2)
    for k in range(24):
        h = k & 3; cells = [(1, 8), (8, 8), (8, 6), (7, 8)]; cells[h] = (4, 5)
        s.floor().heroes(cells).monsters(dict(x=4, y=4, hp=1, level=1+k, rank=k >> 2 & 3, colour=8*FILES[2][k >> 2 & 3]+k % 8, item=(0xff, 0x5d, 0x44, 0x89, 0x1e, 0x73, 0x5e, 0xa5)[k & 7])).room(); s.poke(s.mon(0, 'paralysing_hero'), (k+1) & 3 if k & 1 else 0xff)
        s.poke('selected_hero', h)
        if k % 6 == 5: s.poke('selected_hero', 3).poke('heroes[3].cell', 0x504).spell(0, 'forward', 'damage').key('1').wait(4)
        else: s.poke(f'heroes[{h}].attack_bonus', 200).strike(h).wait(8)
        s.poke(f'heroes[{h}].experience_lo', 0xfff0)
    s.shot('floor').save()

def groups():
    s = Scenario('mon_groups', 'populate_room_monsters for different rooms, levels and quest stages: size of the group, places, abilities, upgrades, loot'); s.dungeon(every=2)
    for k in range(20):
        s.floor().heroes(((1, 7), (2, 7), (1, 8), (2, 8)), hp=250, hp_max=250).monsters().room()
        s.poke('current_room_id', 0x0123).poke('room_state_flags', 8 if k == 19 else 0).poke('room_map_x', k % 8).poke('room_map_y', k // 3).poke('dungeon_level', k % 4).poke('quest_stage', k % 8).poke('room_entry_cell', 0x0701)
        for h in range(4): s.poke(f'heroes[{h}].level', 1 + 4*k)
        s.add('call populate_room_monsters').wait(5)
        if k in (6, 19): s.shot(f'room{k}')
    s.save()

def every():
    for part, lot in enumerate((range(0, 13), range(13, 26))):
        s = Scenario(f'mon_every{part+1}', f'each picture file {lot[0]:02x}-{lot[-1]:02x} as an enemy: strikes a hero, is wounded by a blow and by a spell, is killed by a blow, another one by a spell'); s.add('set sound 4'); s.dungeon(every=2); last = -1
        for f in lot:
            g = f // 4
            if g != last: load(s, g); last = g
            k = f - 4*g; d = dict(rank=k, colour=8*f + 2, level=3); s.note(f'file {f:02x}: strikes')
            s.poke('quest_stage', f // 2); s.floor().heroes(((4, 5), (8, 8), (8, 7), (7, 8)), hp=250, hp_max=250, delay=(200, 200, 200, 200)).monsters(dict(d, x=4, y=4, hp=200, delay=0, level=9), dict(d, x=1, y=1, hp=3), dict(d, x=2, y=2, hp=90)).room()
            s.wait(30).note('wounded and killed by the sword'); s.floor().heroes(((4, 5), (8, 8), (8, 7), (7, 8)), hp=250, hp_max=250, luck=30).monsters(dict(d, x=4, y=4, hp=200)).room(); s.poke('selected_hero', 0).poke('heroes[0].dexterity', 60).poke('heroes[0].strength', 40)
            s.poke('heroes[0].inventory[3]', 0x45).poke('heroes[0].equipment[6]', 3).poke('heroes[0].attack_bonus', 200)
            for n in range(12): s.strike(0).wait(5)
            if f == 4:          # colour group 4: only a Mystic weapon wounds
                s.expect(s.mon(0, 'hp'), '==', 200).note('with a Mystic weapon').poke('heroes[0].inventory[3]', 0x59)
                for n in range(12): s.strike(0).wait(5)
            s.expect(s.mon(0, 'hp'), '<', 200); s.poke(s.mon(0, 'hp'), 1)
            for n in range(12): s.strike(0).wait(5)
            s.expect('monster_actors[0]', '==', 0xffff)
            s.note('wounded and killed by spells'); s.floor().heroes(((8, 8), (8, 7), (7, 8), (5, 5)), hp=250, hp_max=250, intelligence=40, constitution=60).monsters(dict(d, x=5, y=4, hp=250), dict(d, x=4, y=5, hp=1)).room()
            s.spell(0, 'surround', 'damage').poke('selected_hero', 3).key('1').wait(6); s.expect(s.mon(0, 'hp'), '<', 250).expect('monster_actors[1]', '==', 0xffff)
            if f % 6 == 5: s.shot(f'file{f:02x}')
        s.save()

if __name__ == '__main__':
    F = dict(pictures=pictures, fights=fights, spells=spells, upgrades=upgrades, bosses=bosses, death=death, groups=groups, every=every)
    for n in sys.argv[1:] or F: F[n]()
