"""Scenarios hero_*: abilities of the four classes, extremes of the attributes, being hit, luck, death of the whole party; spell_mix_*: the mixing screen."""
from gen_common import *

def abilities():
    s = Scenario('hero_rage', 'Berserker: rage on and off, blows with and without it, experience'); s.dungeon(every=2)
    for on in (1, 0):
        s.floor().heroes(((4, 6), (1, 8), (8, 8), (7, 8)), hp=200, hp_max=200).monsters(dict(x=4, y=5, hp=250), dict(x=5, y=5, hp=250, delay=4)).room(); s.key('f1')
        if on: s.wait(1).key('space').wait(2).expect('heroes[0].flags', '&', 0x21).shot('rage')
        s.click(4, 5).wait(30)
    s.key('space').wait(3).key('space').wait(3).shot('calm').save()

    s = Scenario('hero_songs', 'Troubadour: all 8 songs by key and click, the same again, silence without instrument, unknown songs, the keys 9 and 0, healing song'); s.dungeon(every=2)
    s.floor().heroes(hp=20, hp_max=250).monsters().room(); s.poke('songs_known', 0xff).poke('heroes[1].level', 7).poke('heroes[1].inventory[9]', 0xa9).poke('heroes[1].equipment[8]', 9).key('f2').wait(2)
    for n in range(10):
        s.poke('room_state_flags', 0).key('space').wait('idle')
        if n == 0: s.shot('list')
        if n < 8 and n & 1: s.add(f'click 100 {0x40 + 8*n + 4}')
        else: s.key('1234567890'[n])
        s.wait(3)
        if n < 8: s.expect('active_song', '==', 7*8+n)
        if n in (0, 5): s.wait(34)
        s.key('f1').wait(1).key('f2').wait(1)
    s.key('space').wait('idle').key('6').wait(2).key('space').wait('idle').key('6').wait(2).expect('active_song', '==', 0xff)
    s.poke('songs_known', 2).key('space').wait('idle').shot('one_song').key('1').wait(2).expect('active_song', '==', 0xff)
    s.poke('heroes[1].equipment[8]', 0xff).key('space').wait('idle').key('2').wait(2).expect('active_song', '==', 0xff)
    s.key('space').wait('idle').key('esc').wait(3).save()

    s = Scenario('hero_hide', 'Assassin: hides, is not seen, stabs from behind with a dagger, shows himself; the Runemaster without spells'); s.dungeon(every=2)
    for hide in (1, 0):
        for f in range(4):
            s.floor().heroes(((1, 8), (8, 8), (4, 5), (7, 8)), hp=200, hp_max=200).monsters(dict(x=4, y=4, hp=250, facing=f), dict(x=5, y=2, delay=3)).room(); s.poke('heroes[2].inventory[4]', 0x50).poke('heroes[2].equipment[6]', 4).key('f3')
            if hide: s.wait(1).key('space').wait(1).expect('heroes[2].flags', '&', PHANTOM)
            s.click(4, 4).wait(9)
        s.shot(f'hidden{hide}')
    s.poke('prepared_spells', *[0xffff]*10).key('f4').wait(2).key('space').wait('idle').shot('no_spells').key('1').wait(3).key('space').wait('idle').key('esc').wait(3)
    s.spell(0, 'damage').spell(9, 'missile', 'speed').key('space').wait('idle').shot('spells').key('0').wait(3).shot('aiming').click(2, 2).wait(6).key('space').wait('idle').add('click 100 70').wait(4).save()

def hits():
    s = Scenario('hero_hits', 'heroes hit by monsters and spells: luck saves, armour, guard, invulnerable, death of three with their things on the floor'); s.add('set sound 4'); s.dungeon(every=2)
    for luck, cheat in ((6, 0), (1, 0), (0, 0), (6, 0xff)):
        s.note(f'luck {luck}'); s.floor().heroes(((3, 5), (5, 5), (3, 7), (7, 8)), hp=(20, 9, 5, 60), luck=luck, luck_max=luck, misc_flags=cheat).monsters(*[dict(x=x, y=y, delay=1+i, level=12, prey=i % 4, facing=2) for i, (x, y) in enumerate(((3, 4), (5, 4), (2, 7), (4, 5), (4, 7)))]).room(); s.wait(36).shot(f'luck{luck}_{cheat}')
    s.save()
    s = Scenario('hero_party_dies', 'the whole party dies: messages, countdown, disk menu'); s.dungeon(every=2)
    s.floor().heroes(((3, 5), (5, 5), (3, 7), (6, 7)), hp=1, luck=0, luck_max=0).monsters(*[dict(x=x, y=y, delay=1, level=40, prey=i % 4) for i, (x, y) in enumerate(((3, 4), (5, 4), (3, 6), (6, 6), (4, 5), (2, 5), (2, 7), (5, 7)))]).room()
    s.add('until dead_heroes_mask == 0xf max 300').shot('dead').wait(15).add('wait idle').shot('slain').add('click 100 100').wait('idle').shot('menu').save()

def extremes():
    s = Scenario('hero_extremes', 'attributes 0, 1, 127, 128 and 255, level 0-255, health 0-65535: effective values, blows, spells, panels'); s.add('set sound 4'); s.dungeon(every=2)
    for n, v in enumerate((0, 1, 127, 128, 255)):
        b = {k+'_base': v for k in ('armour', 'strength', 'intelligence', 'speed', 'dexterity', 'constitution')}
        for lv in (0, 255):
            s.note(f'attributes {v}, level {lv}'); s.floor().heroes(((3, 5), (5, 5), (4, 6), (4, 7)), hp=(1, 300, 0x7fff, 0xffff), hp_max=(0xffff, 300, 0x7fff, 0xffff), luck_max=v, luck=v, level=lv, **b).monsters(dict(x=3, y=4, hp=0xfff0, level=255, delay=2), dict(x=5, y=4, hp=0xfff0, level=0, delay=2, prey=1), dict(x=4, y=5, delay=2)).room()
            s.add('call recompute_party_stats').spell(0, 'surround', 'damage', 'healing', 'disrupt').poke('selected_hero', 3).key('1').wait(4).key('enter').wait(16).add('click dungeon_hot_areas[2]').wait('idle').add('click inventory_hot_areas[5]').wait('idle')
            s.shot(f'v{v}_{lv}').add('click inventory_hot_areas[4]').wait(3)
    s.save()

def commands():
    s = Scenario('hero_commands', 'switching with F1-F4 and by click, gather, rally, order bits on and off, walking around each other, pause, map'); s.dungeon(every=2)
    s.floor({(4, 4): 0xc0}).heroes().monsters(dict(x=8, y=1)).room()
    for k in ('f1', 'f2', 'f3', 'f4', 'f5', 'f6', 'f7', 'f8', 'f9', 'f5', 'f9'): s.key(k).wait(2)
    for h in range(4): s.add(f'click dungeon_hot_areas[{8+h}]').wait(1).click(2+h, 2).wait(12)
    s.shot('walked').add('click dungeon_hot_areas[7]').wait(12).key('enter').wait(8).key('f1').wait(1).click(4, 1).wait(16)
    for n in range(12, 18): s.add(f'click dungeon_hot_areas[{n}]').wait(2)
    s.add('click dungeon_hot_areas[1]').wait(3).shot('map').key('enter').wait(4).save()

# ------------------------------------------------------------------ mixing
MASKS = data('rune_reagent_masks')
def mixer(name, text, every=1):
    s = Scenario(name, text).add('wait 3', 'town 1', 'until screen_mode_flags & 0x40 max 60', 'wait 8', 'click town_regions[2]', 'wait 3', 'click town_regions[12]', 'wait 6').poke('runes_known', 0xffff).poke('reagent_stock', *[99]*8)
    return s.add(f'every {every}') if every > 1 else s
def area(s, n, dx=8, dy=8, w=1): return s.add(f'click mixing_regions[{n}] {dx} {dy}').wait(w)
def select(s, r): return area(s, 0, 16*r+8) if r < 4 else area(s, 1, (r >> 2)*16-8, 16*(r & 3)+8)
def mix(s, *runes):
    for x in runes:
        r = rune(x); s.note(RUNES[r]); select(s, r)
        for b in range(8):
            if MASKS[r] >> b & 1: area(s, 6, 32*b+12)
        area(s, 10, w=2)
    return s
def mixing():
    s = mixer('spell_mix_all', 'all 16 runes really mixed; the 17th rune of a spell; stored in three slots', 2)
    mix(s, 'surround', *RUNES[4:16]).expect('mix_spell_length', '==', 13); mix(s, 'damage', 'damage', 'damage'); s.expect('mix_spell_length', '==', 16).shot('full'); select(s, 4); mix(s, 'healing'); s.expect('mix_spell_length', '==', 16); area(s, 3, w=4); s.expect('mix_spell_length', '==', 0)
    mix(s, 'missile', 'damage', 'forward', 'surround', 'continuous', 'paralyze'); area(s, 3, w=4); mix(s, 'continuous', 'healing'); area(s, 3, w=4)
    s.expect('prepared_spells[2]', '!=', 0xffff).shot('stored').save()

    s = mixer('spell_mix_wrong', 'wrong, missing and double reagents, taking back, empty stock, unknown runes, refused shape runes, reset, recipe chart, exit', 2)
    select(s, 4); area(s, 10); area(s, 6, 12); area(s, 6, 12); area(s, 10, w=3); s.expect('mix_spell_length', '==', 0)
    mix(s, 'forward', 'missile', 'missile', 'surround', 'forward', 'missile', 'missile', 'surround', 'missile', 'missile', 'continuous', 'forward'); s.shot('shapes'); area(s, 4, w=3); s.expect('mix_spell_length', '==', 0)
    for n in (0, 3, 7, 5): area(s, 6, 32*n+12)
    s.shot('bowl'); area(s, 7); area(s, 7); area(s, 8); area(s, 9); area(s, 9); area(s, 6, 30)
    s.poke('reagent_stock', *[0]*8); area(s, 6, 12); s.poke('reagent_stock', *[1]*8); area(s, 6, 12); area(s, 6, 12); s.poke('runes_known', 0); select(s, 5); select(s, 1); s.poke('runes_known', 0x5555); select(s, 6); select(s, 7)
    s.add('click mixing_regions[11] 5 5').wait('idle').shot('chart').add('click 100 100').wait(3); area(s, 2, w=6); s.shot('exit').save()

    s = mixer('spell_list', 'list of spells: select, swap, recipe, mix another, Limit of 99, Ingredients Low, delete, full list', 1); s.poke('spell_node_heap_top', POOL + 320)
    for i in range(10): s.spell(i, *[RUNES[(i*3+k) % 16] for k in range(1 + i*15//9)], charges=(1, 98, 99, 5, 1, 1, 1, 1, 1, 3)[i])
    row = lambda n, w=2: s.add(f'click 100 {60+8*n}').wait(w); button = lambda n: s.add(f'click spell_list_regions[{n}] 8 8').wait(2)
    area(s, 4); mix(s, 'speed'); area(s, 3, w=3); s.shot('no_slot')
    row(0); row(9); s.expect('prepared_spell_charges[0]', '==', 3); s.expect('prepared_spell_charges[9]', '==', 1).shot('swapped')
    row(1); button(3); s.expect('prepared_spell_charges[1]', '==', 99); s.add('click spell_list_regions[3] 8 8').wait('idle').shot('limit').add('click 20 20').wait(3)
    for n in (0, 9, 4): row(n); s.add('click spell_list_regions[2] 8 8').wait('idle').shot(f'recipe{n}').add('click 20 20').wait(2)
    row(3); button(4); s.expect('prepared_spells[3]', '==', 0xffff); button(4); row(3); button(2); row(3); button(3); area(s, 5, w=3); button(3); area(s, 5, w=3)
    s.poke('reagent_stock', *[0]*8); row(5); s.add('click spell_list_regions[3] 8 8').wait('idle').shot('low').add('click 20 20').wait(3); area(s, 5, w=3); s.add('click 5 5').wait(3); area(s, 3, w=3); area(s, 2, w=5); s.save()

for f in (abilities, hits, extremes, commands, mixing): f()
