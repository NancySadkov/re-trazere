"""Scenarios *_seldom: ways through the program that the other scenarios do not take, found with `lockstep.py cover --missing`; see doc/coverage.md."""
from gen_common import *
def slot(s, n): return s.add(f'click inventory_hot_areas[0] {10 + 24*(n & 7)} {10 + 24*(n >> 3)}', 'wait idle')
def icon(s, n): return s.add(f'click inventory_hot_areas[{n}]', 'wait idle')
def bare(s, h): return s.poke(f'heroes[{h}].equipment', *[0xff]*9).poke(f'heroes[{h}].held_index', 0xff).poke(f'heroes[{h}].selected_slot', 0xff)
def keys(s, *k):
    for x in k: s.key(x).wait(3)
    return s
def enter(s, n): return s.add(f'town {n}', 'until current_scene != 0xff max 60', 'wait 5')
def leave(s): return s.add('click town_regions[6]', 'wait 5', 'click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 3')

def step(v): v = v or 0xff; return ((v ^ v >> 3) & 1) << 7 | v >> 1       # seeded_random_byte
def minstrel(site, base):
    """session_random_seed with which the minstrel is at this site; base = month + day/2"""
    for seed in range(256):
        v = seed + base & 255
        for _ in range((seed + base & 255) + 1): v = step(v)
        if v & 0x1f in (site, site + 18): return seed

def town():
    s = Scenario('town_seldom', 'towns: keys without a page, goods a smith does not take, sale of worn things, stock with random state 0, name of one letter, 65536 points short, rumours').add('wait 3')
    enter(s, 3); keys(s, '5', '6', '1')
    spells = [i for i in range(1, 0x9d) if ITEMS[i]['flags'] & 0xe0 >= 0x20 and item_category(i) not in (1, 7, 8)]
    for it in [0x9d, 0xa9, 0x5e] + [i for i in range(1, 0x9d) if item_category(i) == 1][:2] + spells[::max(1, len(spells)//8)]:
        s.note(f'to the smith: {it:02x} {item_name(it)}').poke('heroes[0].inventory[3]', it).poke('heroes[0].held_index', 3); keys(s, '2', 'n')
    for worn, quick in ((0xff, 0xff), (3, 0xff), (3, 6)):
        bare(s, 0).poke('heroes[0].inventory[3]', 0x44).poke('heroes[0].equipment[6]', worn).poke('heroes[0].selected_slot', quick).poke('heroes[0].held_index', 3); keys(s, '2', 'y').expect('heroes[0].inventory[3]', '==', 0)
    shop = lambda *k: (keys(s, *k), s.add('click town_regions[6]').wait(3))
    s.add('click town_regions[6]').wait(3).note('stock: the sum of place, day and month is 0')
    for d, m in ((20, 10), (26, 7), (18, 11), (24, 7), (16, 11), (14, 12), (12, 12), (16, 9)): s.poke('day_of_month', d).poke('game_month', m); shop('1', '1', 'esc'); shop('3', '1', 'esc', '3', '4')
    s.note('prices behind the end of the story').poke('quest_stage', 15); shop('1', '1'); s.shot('town'); keys(s, '3', '1').shot('stock'); s.poke('quest_stage', 0); leave(s)
    s.note('a village: shops that it does not have'); enter(s, 0)
    for k in '1234': shop(k)
    s.shot('village'); s.add('click town_regions[6]', 'until screen_mode_flags == 0 max 20').wait(3)
    s.note('Guild: other keys, 65536 points short, first name of one letter'); enter(s, 7); s.key('4').wait(3).add('click town_regions[2]').wait(3); keys(s, '5', '6')
    s.poke('heroes[3].level', 6).poke('heroes[3].experience_lo', 275712 & 0xffff).poke('heroes[3].experience_hi', 275712 >> 16); keys(s, '1').shot('missing'); keys(s, 'esc', '2', 'z', 'enter')
    keys(s, *'abcdefghijklmnop').shot('long_name'); keys(s, 'enter'); s.shot('renamed'); keys(s, 'esc'); leave(s)
    s.note('Tavern: rumours'); enter(s, 1); keys(s, '1')
    for q in range(8): s.poke('quest_stage', 1 + q % 3).poke('session_random_seed', 17*q + 1 if q else 0xff); keys(s, '1', 'y', 'space')
    s.shot('rumour'); s.poke('quest_stage', 0).poke('day_of_month', 2).poke('game_month', 3).poke('session_random_seed', minstrel(1, 4)); keys(s, '2').shot('songs'); keys(s, 'esc').note('Temple: a key beside the prayers'); s.add('click town_regions[6]').wait(3); keys(s, '2', '2', '5', 'esc'); leave(s)
    s.note('MoonHenge: other keys'); enter(s, 20); keys(s, '2', '3').shot('moonhenge').save()

def items():
    s = Scenario('item_seldom', 'inventory: exchange with a worn thing, dropping in town, a dead hero, more than 999 of a reagent').add('wait 3')
    enter(s, 1); s.add('click town_regions[4]').wait('idle'); s.poke('heroes[0].inventory', 0x43, 0x86, 0x44, 0x5f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0); bare(s, 0).poke('heroes[0].equipment[6]', 0); icon(s, 5)
    slot(s, 2); slot(s, 0); s.expect('heroes[0].equipment[6]', '==', 2).expect('heroes[0].inventory[0]', '==', 0x44)
    s.poke('reagent_stock', *[998]*8); s.poke('heroes[0].held_index', 0xff); icon(s, 8); s.poke('heroes[3].inventory', 0x5f, 0x60, *[0]*14); bare(s, 3); slot(s, 0); icon(s, 1); slot(s, 1); icon(s, 1); s.expect('heroes[3].inventory[0]', '==', 0).shot('reagents'); icon(s, 5); s.poke('heroes[0].held_index', 0xff)
    slot(s, 1); icon(s, 2); s.expect('heroes[0].inventory[1]', '==', 0x86).poke('heroes[0].held_index', 0xff); slot(s, 0); icon(s, 2); s.expect('heroes[0].inventory[0]', '==', 0).shot('dropped')
    s.poke('heroes[0].inventory[4]', 0x45).poke('heroes[0].cell', 0x8080); slot(s, 4); icon(s, 2); s.expect('heroes[0].inventory[4]', '==', 0x45).save()

def spell_list():
    s = Scenario('spell_seldom', 'list of spells: buttons without a selected line, an empty line, the panel itself, a click outside with a selected line').add('wait 3')
    enter(s, 1); s.add('click town_regions[2]').wait(3).add('click town_regions[12]').wait(6).poke('runes_known', 0xffff).poke('reagent_stock', *[99]*8)
    s.poke('spell_node_heap_top', POOL + 0x140); s.spell(0, 'missile', 'damage', charges=5); s.spell(3, 'surround', 'healing', charges=2)
    s.add('click mixing_regions[5] 8 8').wait(3)
    row = lambda n: s.add(f'click 100 {60 + 8*n}').wait(2)
    but = lambda n: s.add(f'click spell_list_regions[{n}] 8 8').wait(2)
    out = lambda: s.add('click 10 100').wait(3)
    opened = lambda: s.add('click mixing_regions[5] 8 8').wait(3)
    s.add('click 60 40').wait(2); but(2); but(2); but(2); but(2); but(4); s.shot('list'); but(3); opened(); row(5); s.expect('spell_slot_rev', '==', 4); but(4); but(2); but(3)
    opened(); row(0); out(); s.shot('chosen'); opened(); row(6); out(); s.shot('empty')
    for n, (r, dy) in enumerate(((0, 40), (1, 8), (1, 24))): s.add(f'click mixing_regions[{r}] 8 {dy}').wait(1).add('click mixing_regions[6] 44 8').wait(1)
    s.add('click mixing_regions[10] 8 8').wait(2).add('click mixing_regions[3] 8 8').wait(3).save()

def overland():
    s = Scenario('map_seldom', 'map: the party reaches a town that has fallen, patrol and garrison destroy each other, the last men of a town fall, a full army takes more men, patrols to full garrisons, the encounter left by the exit button, vanguard met').add('wait 3')
    for i, (st, g, node) in enumerate(((12, 0x8001, 0x0e07), (14, 0x8002, 0x0f01), (13, 0x8001, None))):
        if node: s.poke(f'site_garrison[{st}]', g).poke(f'patrol_mobs[{i}].strength', 1).poke(f'patrol_mobs[{i}].grid', node).poke(f'patrol_mobs[{i}].steps_left', 0xff).poke(f'patrol_mobs[{i}].wait_timer', 2)
    for i, (st, node) in enumerate(((0, 0x0204), (2, 0x040b))): s.poke(f'site_garrison[{st}]', i + 1).poke(f'army_mobs[{i}].strength', 1).poke(f'army_mobs[{i}].grid', node).poke(f'army_mobs[{i}].steps_left', 0xff).poke(f'army_mobs[{i}].wait_timer', 2)
    s.wait(8).expect('site_garrison[12]', '==', 0).expect('site_garrison[0]', '<', 0x8000).shot('nobody_left')
    s.note('an army on its way goes through a lost town with many men').poke('site_garrison[3]', 0x8000 + 600)
    s.poke('army_mobs[2].grid', 0x070e).poke('army_mobs[2].dest', 0x0a06).poke('army_mobs[2].x', 100, 100, 100, 100).poke('army_mobs[2].route', 0, 0, 0).poke('army_mobs[2].steps_left', 5).poke('army_mobs[2].speed', 8).poke('army_mobs[2].wait_timer', 0xff).poke('army_mobs[2].strength', 100)
    s.wait(6).add('print army_mobs[2].strength site_garrison[3]')
    s.note('keeps send men to sites that have more than they need').poke('site_garrison', *[900]*18).poke('site_aid_requested', *[1]*18).poke('patrol_mobs[0].strength', 0xff)
    for i in range(8): s.poke(f'patrol_mobs[{i}].strength', 0xff)
    s.wait(70).expect('patrol_mobs[0].strength', '==', 1).shot('patrols')
    s.note('the town has fallen before the party arrives').poke('site_garrison[2]', 0x8020).poke('party_mob.grid', 0x040b).poke('party_mob.wait_timer', 1).wait(5).expect('screen_mode_flags', '==', 0)
    s.poke('site_garrison[2]', 50)
    s.note('Enemy banner: the exit button; hiding with other random numbers')
    for i in range(1):
        s.poke('current_scene', 0xff).add('click 199 90').wait(3).poke('army_mobs[4].strength', 40).add('poke army_mobs[4].x = @party_mob.x', 'poke army_mobs[4].y = @party_mob.y', 'until current_scene == 15 max 30').wait(5).poke('rng_state', 0x35*i + 0x5a).key('1').wait(3).shot(f'hide{i}').key('space').wait(14)
        s.add('print screen_mode_flags field_battle_flag monster_reserve')
    s.save()

def king_load():
    s = Scenario('map_king_load', 'the kingdom has fallen, the disk menu does not end before a saved game is loaded; the game goes on with it').add('file LEGEND03.SAV story_03.sav').add('wait 3').poke('king_garrison', 0x8010).poke('game_over_countdown', 3)
    s.wait('idle').shot('fallen').key('space').wait('idle').key('f1').wait('idle').key('3').wait('idle').key('enter').wait('idle').key('enter').wait('idle').shot('loaded').expect('king_garrison', '<', 0x8000).add('click inventory_hot_areas[4]').wait(10).shot('goes_on').save()

def exit_button():
    s = Scenario('map_encounter_exit', 'Enemy banner: the exit button starts the battle').add('wait 3').poke('current_scene', 0xff).add('click 199 90').wait(5).poke('army_mobs[4].strength', 40).add('poke army_mobs[4].x = @party_mob.x', 'poke army_mobs[4].y = @party_mob.y', 'until current_scene == 15 max 30')
    s.wait(5).add('click town_regions[6]', 'until field_battle_flag != 0 max 40').wait(20).expect('screen_mode_flags', '&', 0x80).shot('battle').save()

def battle_leave():
    s = Scenario('battle_corpses', 'after a battle the dead without a carrier: free slot of the leader, of another hero, the last thing of the leader is lost, only keys, a corpse already carried')
    full = [0x43]*16; quest = [0x86]*16; K = CLASS
    for n, (inv0, inv1, inv3) in enumerate((([0x43] + [0]*15, [0]*16, [0]*16), (full, [0x43]*15 + [0], full), (full, full, full), (quest, [0x86]*15 + [0x43], full), (quest, quest, quest), ([0xa9]*16, full, full), (quest[:15] + [0x9b], full, full))):
        s.battle(n, strength=1); s.poke('heroes[0].inventory', *inv0).poke('heroes[1].inventory', *inv1).poke('heroes[3].inventory', *inv3)
        for h in (0, 1, 3): bare(s, h)
        s.poke('heroes[2].inventory', *(quest if n == 4 else full if n else [0]*16)).poke('heroes[2].cell', 0x8080).poke('heroes[2].hp', 0).poke('dead_heroes_mask', 4).poke('monster_actors', *[0xffff]*8).poke('selected_hero', 0).wait(1)
        s.add('click dungeon_hot_areas[1]').wait(8).shot(f'over{n}').key('space', ).wait(10).expect('screen_mode_flags', '==', 0)
        if n == 0: s.expect('heroes[0].inventory[15]', '==', 0x9b)
        if n == 1: s.expect('heroes[1].inventory[15]', '==', 0x9b)
        s.add(f'print dead_heroes_mask heroes[0].inventory[15] heroes[1].inventory[15] heroes[3].inventory[15]')
    s.save()

    s = Scenario('battle_edges', 'battlefield: the map has 14 x 14 fields and goes round, monsters of all ranks follow, fields with large scenery').battle(0)
    for n, (x, y, c, d) in enumerate(((1, 5, (0, 4), 1), (14, 5, (9, 4), 1), (5, 1, (5, 0), 1), (5, 14, (5, 9), 1), (1, 9, (0, 4), 0))):
        cx, cy = c; near = (min(max(cx, 1), 8), min(max(cy, 1), 8)); cells = [near, (4, 4), (4, 6), (6, 6)]
        s.floor().heroes(cells).monsters(dict(x=6, y=2, rank=1), dict(x=7, y=2, rank=0), dict(x=6, y=3, rank=2), dict(x=7, y=3, rank=3), dict(x=3, y=2, rank=1), dict(x=2, y=2, rank=1)).room().poke('selected_hero', 0).poke('room_map_x', x).poke('room_map_y', y)
        s.click(cx, cy).wait(14).shot(f'edge{n}').add('print room_map_x room_map_y monster_reserve')
        s.poke('monster_reserve', 0x8000)
    s.note('the leader steps into the way out and another hero is chosen in this moment')
    for n in range(1, 6):
        s.floor().heroes(((1, 4), (4, 4), (4, 6), (6, 6))).monsters().room().poke('selected_hero', 0).poke('room_map_x', 5).poke('room_map_y', 5); s.click(0, 4).wait(n).key('f2' if n & 1 else '1').wait(12).add('print room_map_x selected_hero')
    for n in range(14):
        s.floor().heroes(((1, 4), (4, 4), (4, 6), (6, 6))).monsters().room().poke('selected_hero', 0).poke('room_map_x', 2 + n % 11).poke('room_map_y', 1 + 5*n % 13); s.click(0, 4).wait(12)
        if n % 5 == 0: s.shot(f'field{n}')
    s.save()

def fights():
    s = Scenario('mon_seldom', 'monsters lose sight of a hidden hero; mystic ones against bare hands and wands; looking at monsters; the sleeping reserve; rooms without exits').add('set sound 4'); s.dungeon(every=2)
    for k in range(4): s.floor().heroes(((1, 8), (8, 8), (4, 7), (7, 8)), hp=250, hp_max=250, flags=(0, 0, PHANTOM, 0)).monsters(*[dict(x=1+i, y=1 + (i & 1), delay=1+i, prey=2, hp=200) for i in range(8)]).room().wait(24)
    s.shot('hidden').note('only Mystic weapons hurt them')
    for w in (0, 0x43, 0x5d, 0x66, 0x73, 0x5a):
        s.floor().heroes(((4, 5), (1, 8), (8, 8), (7, 8)), hp=250, hp_max=250).monsters(dict(x=4, y=4, hp=200, level=1, colour=0x20)).room(); bare(s, 0).poke('heroes[0].inventory[3]', w).poke('selected_hero', 0)
        if w: s.poke('heroes[0].equipment[6]', 3)
        s.key('enter').wait(28 if w < 0x5b else 40)
        if w != 0x5a: s.expect(s.mon(0, 'hp'), '==', 200)
    s.note('looks at a monster, a hero, a closed cell')
    for c in ({(4, 4): 0xf4}, {(4, 4): 0xf1}, {(4, 4): 0xff}):
        s.floor().heroes(((4, 5), (1, 8), (8, 8), (7, 8))).monsters(dict(x=4, y=4)).room().poke('occupancy_map[44]', c[(4, 4)]).poke('selected_hero', 0).key('f7').wait(1); s.click(4, 5).wait(5)
    s.shot('look').note('an enthralled one attacks a monster in the way out; monsters die there with gold and with a sword')
    s.floor().heroes(((4, 8), (1, 8), (8, 8), (7, 8)), hp=250, hp_max=250).monsters(dict(x=5, y=2, flags=THRALL, delay=1, hp=250), dict(x=5, y=0, hp=250)).room().wait(20)
    for it in (0x5d, 0x44): s.floor().heroes(((5, 1), (1, 8), (8, 8), (7, 8)), hp=250, hp_max=250, level=30).monsters(dict(x=5, y=0, hp=1, level=1, item=it)).room().poke('selected_hero', 0).key('enter').wait(20)
    s.floor().heroes(((5, 7), (1, 8), (8, 8), (5, 1)), hp=250, hp_max=250).monsters(dict(x=5, y=0, hp=1, level=1, item=0x5d)).room().poke('selected_hero', 3).spell(0, 'forward', 'damage').key('1').wait(6)
    s.note('monsters that are no thralls kill each other with spells')
    for k in range(8): s.poke('quest_stage', k); s.floor().heroes(((1, 8), (8, 8), (4, 8), (5, 8)), hp=250, hp_max=250).monsters(*[dict(x=3+i % 3, y=2+i//3, delay=1, hp=1, level=9, flags=CASTER if i in (1, 4) else 0) for i in range(8)]).room().wait(24)
    s.poke('quest_stage', 0).note('reserve'); s.poke('reinforcements_enabled', 1)
    s.floor().heroes(hp=250, hp_max=250).monsters().room().poke('room_state_flags', 0).poke('monster_reserve', 0xefff).poke('frame_counter', 0xff).wait(3).add('print monster_reserve')
    for k in range(3): s.poke('monster_reserve', 0x8001).poke('frame_counter', 0xff).wait(3)
    for k in range(16): s.poke('monster_reserve', 0x8200).poke('room_state_flags', 0).poke('frame_counter', 0xff).wait(2)
    s.note('no way in'); s.monsters().poke('monster_reserve', 120)
    for x, y in ((5, 0), (0, 4), (9, 4), (5, 9)): s.tiles[y*10+x] = 0; s.occ[y*10+x] = 0xc0
    s.room().wait(40).expect('monster_actors[0]', '==', 0xffff)
    for k in range(9): s.floor().heroes(((2, 7), (4, 7), (6, 7), (4, 5)), hp=250, hp_max=250).monsters().room().poke('monster_reserve', 220).wait(36)
    s.shot('reserve').save()

def heroes():
    s = Scenario('hero_seldom', 'orders of a dead leader, keys beside the lists, a spell chosen twice or too early, a wand in the weapon hand, Mystic weapons without room, without another weapon and picked up, the last charge of a thing picked up').add('set sound 4'); s.dungeon(every=2)
    arena = lambda **f: s.floor().heroes(((4, 5), (6, 5), (4, 7), (6, 7)), hp=200, hp_max=250, **f).monsters(dict(x=2, y=2)).room()
    arena(); s.poke('selected_hero', 3); s.spell(0, 'missile', 'damage').spell(1, 'forward', 'damage')
    s.key('space').wait('idle').key('esc').wait(3).key('1').wait(1).key('1').wait(1).key('2').wait(1).add('click 176 90').wait(5).shot('twice')
    s.key('1').wait(1).poke('heroes[3].delay', 5).key('2').wait(1).poke('heroes[3].delay', 60).key('1').wait(2)
    for d in (5, 60, 0xff): s.poke('heroes[3].flags', THRALL).poke('heroes[3].delay', d).key('1').wait(2).poke('heroes[3].flags', 0).poke('heroes[3].delay', 0).wait(2)
    for d in (0, 5, 60, 0xff): arena(); s.spell(0, 'missile', 'damage').poke('selected_hero', 3).poke('heroes[3].flags', THRALL if d != 60 else 0).poke('heroes[3].delay', d).key('space').wait(4).key('1').wait(3)
    arena(); s.poke('songs_known', 0xff); bare(s, 1).poke('heroes[1].inventory[9]', 0xa9).poke('heroes[1].equipment[8]', 9).poke('selected_hero', 1).key('space').wait('idle').key('q').wait(3).key('space').wait('idle').key('z').wait(3)
    s.note('clicks beside the room, on places nobody can reach, on a wide thing')
    arena(); s.poke('selected_hero', 0)
    for x, y in ((286, 103), (242, 26), (53, 53), (53, 125)): s.add(f'click {x} {y}').wait(2)
    for inner in (0, 0xf4, 0x80):
        arena()
        for x, y in ((7, 1), (8, 1), (7, 2), (7, 3), (8, 3), (6, 1), (6, 2), (6, 3)): s.occ[y*10+x] = 0xc0
        s.occ[28] = inner; s.occ[38] = 0xc0; s.room().poke('room_fixtures', 0x82, 0x30, 0x30, 0).poke('selected_hero', 0); s.click(8, 2).wait(3)
    arena()
    for x, y in ((7, 1), (8, 1), (7, 2), (7, 3), (8, 3), (6, 1), (6, 2), (6, 3)): s.occ[y*10+x] = 0xc0
    s.room().poke('selected_hero', 0)
    for m in (0, 0xff): s.poke('heroes[0].misc_flags', m).poke('heroes[0].flags', TELEPORT).click(8, 2).wait(3)
    s.poke('heroes[0].misc_flags', 0).note('a door nobody can reach'); arena()
    for x, y in ((4, 1), (6, 1), (4, 2), (5, 2), (6, 2)): s.occ[y*10+x] = 0xc0
    s.room().poke('door_count', 0).poke('room_doors', 0x50, 1, 1, 0)
    for m in (0, 0xff): s.poke('selected_hero', 0).poke('heroes[0].misc_flags', m).key('f8').wait(1); s.click(5, 0).wait(3)
    s.poke('heroes[0].misc_flags', 0).note('order open or shut: a passage without door, a door drawn for the other side, a locked door; a step to a door that shuts')
    for k, gfx, state in (('f8', 1, 0), ('f8', 0x81, 0), ('f8', 4, 0), ('f8', 0x84, 0), ('f9', 0x4e, 0), ('f9', 0xce, 0), ('', 4, 9), ('', 0x84, 9)):
        for x, y, cell in ((5, 1, 0x50), (1, 4, 0x04)):
            ex, ey = cell >> 4, cell & 15; s.floor().heroes(((x, y), (6, 5), (4, 7), (6, 7))).monsters().room().poke('door_count', 0).poke('room_doors', cell, gfx, gfx, state).poke(f'occupancy_map[{ey*10+ex}]', 0xb0).poke('selected_hero', 0)
            s.poke('heroes[0].facing', 0 if ey == 0 else 3)
            if k: s.key(k).wait(1); s.click(ex, ey).wait(8)
            else: s.click(ex, ey).wait(1).poke('room_doors[0].state', state).wait(4)
            s.poke('door_count', 0xffff).poke('heroes[0].target', 0xffff).wait(1)
    s.poke('door_count', 0xffff).note('a wand in the weapon hand')
    for it in (0x66, 0x6c, 0x73): arena(); bare(s, 3).poke('selected_hero', 3).poke('heroes[3].inventory[3]', it).poke('heroes[3].equipment[6]', 3).add('click dungeon_hot_areas[5]').wait(1); s.click(4, 3).wait(6)
    s.note('16 spells of each kind are active')
    for x in ('missile', 'continuous'):
        arena(); s.poke('selected_hero', 3).poke(f'{x}_spell_nodes', *[POOL + 16*(20+i) for i in range(16)]).poke('spell_node_heap_top', POOL + 16*36).spell(0, x, 'damage').key('1').wait(1); s.click(4, 3).wait(4).monsters()
    for runes in (('surround', 'damage', 'missile', 'speed'), ('surround', 'damage', 'continuous', 'speed'), ('forward', 'damage', 'surround', 'speed')):
        arena(); s.poke('selected_hero', 3)
        for x in ('missile', 'continuous'): s.poke(f'{x}_spell_nodes', *[POOL + 16*(20+i) for i in range(16)])
        s.poke('spell_node_heap_top', POOL + 16*36).spell(0, *runes).key('1').wait(3).monsters()
    s.note('killed by a spell without luck'); arena(luck=0, luck_max=0); s.poke('heroes[1].hp', 1).poke('heroes[3].hp', 1).poke('heroes[1].cell', 0x0607).poke('selected_hero', 3).spell(0, 'surround', 'damage', 'damage').key('1').wait(9)
    arena(luck=0, luck_max=0); s.poke('heroes[3].hp', 1).poke('selected_hero', 3).spell(0, 'damage', 'damage').key('1').wait(9)
    s.note('Mystic weapon, all slots full'); arena(); s.poke('heroes[3].inventory', *[1]*16).poke('selected_hero', 3).spell(0, 'make_weapon').key('1').wait(5).expect('heroes[3].inventory[15]', '==', 1)
    s.note('dispelled: nothing else to fight with; the weapon was picked up')
    for held in (0xff, 5):
        arena(); s.poke('heroes[3].inventory', *[0]*16); bare(s, 3).poke('heroes[3].inventory[5]', 0x5c).poke('heroes[3].equipment[6]', 5).poke('heroes[3].held_index', held).poke('selected_hero', 3).spell(0, 'dispell').key('1').wait(5).expect('heroes[3].inventory[5]', '==', 0).expect('heroes[3].held_index', '==', 0xff)
    s.note('last charge'); it = 0x4d; c = item_category(it); arena(); bare(s, 3).poke('selected_hero', 3).poke('heroes[3].inventory[3]', it).poke(f'heroes[3].equipment[{c}]', 3).poke('heroes[3].held_index', 3).poke(f'item_types[{it}].param', 0x40 | ITEMS[it]['param'] & 31)
    for k in range(24): s.poke('heroes[3].delay', 0).add('click dungeon_hot_areas[5]').wait(1)
    s.add('print heroes[3].inventory[3] heroes[3].held_index').note('the leader is dead'); arena(); s.poke('heroes[0].cell', 0x8080).poke('selected_hero', 0).wait(1).add('call cmd_gather_and_attack hero=0x4').wait(2).save()

def rare():
    s = Scenario('mon_rare', 'a spell goes on after its first rune has killed the monster; a monster on its way to a hero who has left the way out').add('set sound 4'); s.dungeon(every=2)
    s.note('Disrupt kills, and Damage follows: the low byte of the damage is taken for the number of the one hit (original bug), so the dead monster stays the target when that byte is below 4')
    ring = [(x, y) for y in (3, 4, 5) for x in (3, 4, 5) if (x, y) != (4, 4)]
    for first in (16, 24, 32, 88, 96, 104, 112, 120):
        s.floor().heroes(((8, 8), (8, 7), (7, 8), (4, 4)), hp=900, hp_max=900, intelligence=60, level=20).monsters(*[dict(x=x, y=y, hp=first + i, vulnerable=1) for i, (x, y) in enumerate(ring)]).room()
        for i in range(8): s.poke(f'node_pool[{i*32+2}]', 1, 1)          # the word behind the figure is read as the hp of a hero then
        s.spell(0, 'surround', 'disrupt', 'damage').poke('selected_hero', 3).key('1').wait(6)
    s.note('the hero in the way out is gone before the monster arrives')
    for frames in (2, 4, 6, 8, 9, 10, 11, 12):
        s.floor().heroes(((5, 0), (1, 8), (8, 8), (7, 8)), hp=250, hp_max=250).monsters(dict(x=5, y=4, delay=1, prey=0, hp=200)).room().wait(frames).poke('heroes[0].cell', 0x0701).poke('heroes[0].target', 0xffff).poke('occupancy_map[5]', 0xb0).poke('occupancy_map[71]', 0xf0).wait(14)
    s.shot('exit').save()

def triggers():
    s = Scenario('trig_rare', 'trigger records that the game does not have: doors, things and map squares that are not there; damaged tables').add('set sound 4'); s.dungeon(); R = 2; C = 0x44
    def objects(*l):
        for k in range(14): o = l[k] if k < len(l) else (0, 0); s.poke(f'room_templates[{R}].objects[{k}].cell_xy', o[0]).poke(f'room_templates[{R}].objects[{k}].gfx', o[1])
    def doors(*l):
        s.poke('door_count', len(l) - 1 & 0xffff)
        for k, d in enumerate(l): s.poke(f'room_doors[{k}].cell_xy', d[0]).poke(f'room_doors[{k}].gfx', d[1]).poke(f'room_doors[{k}].gfx_other', d[1]).poke(f'room_doors[{k}].state', 0)
    def fire(what, op, *a, room=R):
        s.note(what); [s.poke(f'room_triggers+{k}', v) for k, v in enumerate([0, R, C, op, *a, 0, 0, 0, 0][:8])]; return s.add(f'call fire_cell_trigger cell_xy={C:#x} spell_range=0 spell_effect=0 actor=0x4').wait(1)
    s.floor().heroes(((4, 4), (8, 8), (8, 7), (7, 8))).monsters().room().poke('current_room_id', R)
    table = lambda t, *l: [s.poke(f'{t}+{k}', v) for k, v in enumerate(l)]; lock = lambda lv=0, key=6: table('locked_door_table', lv, R, 0x65, key)
    objects((0x65, 0x4d)); doors((0x65, 0x4d)); lock(1); fire('unlocks a door of another level', 0, 1, R, 0x65).expect('locked_door_table[0].key', '==', 0xff).expect('room_doors[0].gfx_other', '==', 0x4d)
    objects((0x65, 0x4d)); doors((0x65, 3)); lock(); fire('unlocks a door that is no longer locked', 0, 0, R, 0x65).expect('room_doors[0].gfx_other', '==', 3)
    objects((0x65, 0x81)); doors((0x65, 0x81)); lock(0, 0xff); fire('locks an archway', 1, 0, R, 0x65, 5).expect('locked_door_table[0].key', '==', 5).expect(f'room_templates[{R}].objects[0].gfx', '==', 0xcd).expect('room_doors[0].gfx_other', '==', 0xcd)
    objects((0x65, 3)); doors((0x65, 3)); lock(1); fire('locks a door of another level', 1, 1, R, 0x65, 5).expect('room_doors[0].gfx_other', '==', 3)
    objects((0x65, 3)); doors((0x35, 3)); lock(); fire('locks a door that this room does not show', 1, 0, R, 0x65, 5).expect('room_doors[0].gfx_other', '==', 3)
    doors(); objects(*[(0x11 + k, 0x20) for k in range(14)]); fire('puts a thing into a full template', 3, R, 0x66, 0x20).expect(f'room_templates[{R}].objects[0].cell_xy', '==', 0x11)
    objects(); fire('puts a thing into another room', 3, 3, 0x66, 0x20); fire('turns a thing in another room', 4, 3, 0x66)
    objects((0x66, 0x20)); s.poke('fixture_count', 0xffff); fire('turns a thing that this room does not show', 4, R, 0x66).expect(f'room_templates[{R}].objects[0].gfx', '==', 0xa0)
    s.poke(f'room_templates[{R}].tiles', *s.tiles).poke(f'room_templates[{R}].tiles[33]', 0xc0).poke(f'room_templates[{R}].tiles[36]', 0xc0); fire('the platform is not where it was: it starts again at home', 7, 0x33, 0x81, 1, 0x53).expect('direction_variables[1]', '==', 1)
    fire('opens a square of a level without a map', 0xb, 0x77, 0x22); fire('closes one', 0xc, 0x77, 0x22)
    s.poke('level_room_map[34]', 0xffff); fire('turns a room that is not on the map', 0xf, 0x22, 0).expect('level_room_map[34]', '==', 0xffff)
    s.floor().heroes(((4, 4), (3, 3), (8, 7), (7, 8))).monsters().room(); fire('floor that comes and goes stays while somebody stands on it', 0x15, 0x33, 0xff)
    fire('there is no such type', 0x3e)
    s.note('a locked door that is missing in the template of its room, and in the one of the neighbour'); objects()
    for room in (R, 0x8000):
        s.floor().heroes(((4, 4), (8, 8), (8, 7), (7, 8)), facing=2).monsters().room(); doors((0x44, 0x4c)); lock(); s.poke('locked_door_table[0].cell_xy', 0x44).poke('current_room_id', room).poke('random_room_door_locks', R, R, R, R)
        s.poke('heroes[0].inventory[15]', 0x8b).poke('heroes[0].equipment[7]', 15).poke('heroes[0].facing', 2).poke('heroes[0].target', 0x504).poke('heroes[0].order', 8).wait(6)
    s.poke('current_room_id', R); doors(); s.note('a level that is not there').poke('dungeon_level', 5).add('call load_dungeon_level').wait(1).poke('dungeon_level', 0).add('call load_dungeon_level').wait(2)
    s.shot('last').save()

def pages():
    s = Scenario('town_rare', 'a page of the guild that no menu opens; the UnShrine on corners of the map that are not in use').add('set sound 4', 'wait 5')
    enter(s, 7); s.key('4').wait(3)
    for page in (0x402, 0x502, 0x302, 0x401): s.poke('menu_state', page).key('1').wait(3)
    s.shot('page'); leave(s)
    for k in range(16): s.poke('unshrine_node', k).poke('unshrine_phase', 3).wait(2)
    s.save()

if __name__ == '__main__':
    F = dict(town=town, items=items, spell_list=spell_list, overland=overland, exit_button=exit_button, king_load=king_load, battle_leave=battle_leave, fights=fights, heroes=heroes, rare=rare, triggers=triggers, pages=pages)
    for f in sys.argv[1:] or F: F[f]()
