#!/usr/bin/env python3
"""Writes story_NN_*.txt: the whole game from the first audience to the victory, see doc/walkthrough.md. Every part starts with the save
file that the part before has left in saves/, so the parts must run in their order once (lockstep.py suite story_ --jobs 1).
Shortened by pokes: the way of the party on the map (town), the way through a dungeon (entry: the real entry of the dungeon is moved to
the deciding room) and the monsters there (heroes cannot be hurt). Talking, taking, giving, stepping and saving are real."""
import os
HERE = os.path.dirname(os.path.abspath(__file__))
DUNGEON = dict(cellar=0, fagranc=1, tower=2, sewer=3, moonhenge=4, unshrine=5, castle=6)

class Part:
    def __init__(s, n, name, text):
        s.n = n; s.name = f'story_{n:02d}_{name}'; s.l = [f'# {text}', '# written by gen_story.py'] + ([f'set load story_{n:02d}'] if n > 1 else []) + (['wait idle', 'click inventory_hot_areas[4]', 'wait 10', 'click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 3'] if n > 1 else ['wait 3'])
    def add(s, *a): s.l += a; return s
    def keys(s, *k):
        for x in k: s.add('key ' + x, 'wait 3')
        return s
    def type(s, text):
        q = ['space' if c == ' ' else c for c in text]
        for i in range(0, len(q), 6): s.add('key ' + ' '.join(q[i:i+6]), 'wait 3')
        return s.add('key enter')
    def town(s, n): return s.add(f'town {n}', 'until current_scene != 0xff max 60', 'wait 5')
    def leave_town(s): return s.add('click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 3')
    def entry(s, d, level, square, cell):
        """the way into dungeon d leads to this room; the game itself starts the dungeon"""
        for i, v in enumerate((level, square, cell)): s.add(f'poke dungeon_entry_table+{DUNGEON[d]*4+i} = {v:#x}')
        return s
    def arrive(s, d):
        s.add('until screen_mode_flags & 0x80 max 60', 'wait 2', f'expect dungeon_index == {DUNGEON[d]}')
        for i in range(4): s.add(f'poke heroes[{i}].misc_flags = MISC_INVULNERABLE')
        return s
    def stand(s, cell):
        """the leader stands on the cell and has arrived there"""
        w = cell >> 4 | (cell & 15) << 8
        for h in (1, 2, 3): s.add(f'poke heroes[{h}].delay = 0xf0')
        return s.add('poke selected_hero = 0', f'poke heroes[0].cell = {w:#x}', f'poke heroes[0].target = {w:#x}', 'poke heroes[0].action = 0xff', 'poke heroes[0].path_steps_left = 0xff', 'poke heroes[0].facing = 0',
                     'poke heroes[0].sprite_frame = 0', f'poke occupancy_map[{(cell & 15)*10 + (cell >> 4)}] = 0xf0', 'poke heroes[0].delay = 1')
    def click(s, cell): x, y = cell >> 4, cell & 15; return s.add(f'click {160 + 16*(x - y)} {15 + 8*(x + y)}')
    def stage(s, a): return s.add(f'expect quest_stage == {a}')
    def take(s, cell, item):
        return s.stand(cell).add('wait 2', 'key f6', 'wait 2').click(cell).add(f'until last_item_taken == {item} max 40', 'wait 4', f'shot takes_{item[5:].lower()}')
    def out(s):
        for i in range(4): s.add(f'poke heroes[{i}].misc_flags = 0')
        return s.add('call leave_dungeon', 'wait 10', 'click town_regions[6]', 'wait 8', 'click town_regions[6]', 'until screen_mode_flags == 0 max 20', 'wait 3')
    def save(s):
        n = s.n + 1; s.town(7)
        s.add('click town_regions[4]', 'wait idle', 'key numlock', 'wait idle', 'key f10', 'wait idle', f'key {n % 10}', 'wait idle', 'key enter', 'wait idle', 'key enter', 'wait idle', f'savefile LEGEND{n % 10:02d}.SAV ' + getattr(s, 'keep', f'story_{n:02d}'))
        return s
    def write(s): open(f'{HERE}/{s.name}.txt', 'w', newline='\n').write('\n'.join(s.l) + '\n')

P = []
def part(name, text): p = Part(len(P) + 1, name, text); P.append(p); return p

p = part('guild_permit', 'New game: the guild of Treihadwyl tells of the King; the permit lies in its cellar, level 2')
p.town(7).keys('4').add('shot guild', 'expect quest_stage == QUEST_SEE_KING').entry('cellar', 1, 0xf1, 0x52).add('key 4').arrive('cellar').take(0x52, 'ITEM_PERMIT').out().save()
p = part('king_key', 'The King takes the permit and gives the Ornate Key and gold')
p.town(18).add('expect menu_state >= 0x100').keys('1').add('shot key', 'expect quest_stage == QUEST_FAGRANC_LEVEL_2').leave_town()
p.save()
p = part('fagranc_2', 'The key opens the gate of Fagranc; the message on level 3 of the city')
p.town(19).entry('fagranc', 2, 0xb3, 0x51).keys('1').add('wait 10', 'shot gate').keys('space').add('key 1').arrive('fagranc').stand(0x41).add('wait 10', 'shot message').stage('QUEST_SEE_ANCIENT').out().save()
p = part('ancient_asks', 'The Ancient asks for his staff')
p.town(22).add('shot ask', 'expect quest_stage == QUEST_DARK_TOWER').leave_town().save()
p = part('dark_tower', 'The Dark Tower: name of the wizard, Kilijan himself, the staff')
p.town(21).entry('tower', 4, 0x36, 0x61).keys('1').type('kilijan').arrive('tower').click(0x60).add('until room_map_y == 5 max 40', 'wait 6', 'shot kilijan', 'wait 60', 'shot fight')
p.take(0x61, 'ITEM_ANCIENT_STAFF').stand(0x82).add('wait 10').stage('QUEST_FAGRANC_LEVEL_4').out().save()
p = part('staff_fagranc_4', 'The staff goes back to the Ancient for 2000 gold; Fagranc level 5')
p.town(22).add('shot thanks', 'expect heroes[0].gold_lo >= 2000').leave_town().town(19).entry('fagranc', 4, 0xe5, 0x51).add('key 1').arrive('fagranc').stand(0x41).add('wait 10').stage('QUEST_SEWER').out().save()
p = part('sewer', 'Balenhalm: the Ratmen, their sewer, the Serpent Crystal')
p.town(13).add('shot ratmen').keys('space').entry('sewer', 0, 0x38, 0x55).add('key 5').arrive('sewer').take(0x54, 'ITEM_SERPENT_CRYSTAL').stand(0x57).add('wait 10').stage('QUEST_DELIVER_CRYSTAL').out().save()
p = part('serpent_moonhenge', 'The Serpent Crystal saves a keep; MoonHenge and the Moon Crystal')
p.town(5).keys('3').add('shot miracle', 'expect quest_stage == QUEST_MOONHENGE').keys('space').leave_town().town(20).entry('moonhenge', 0, 0xc2, 0x47).keys('1').type('zendites').arrive('moonhenge').take(0x46, 'ITEM_MOON_CRYSTAL').stand(0x86).add('wait 10').stage('QUEST_FAGRANC_LEVEL_6').out().save()
p = part('moon_fagranc_6', 'The Moon Crystal goes to a keep; Fagranc level 7')
p.town(2).keys('3').add('shot miracle').keys('space').leave_town().town(19).entry('fagranc', 6, 0xd9, 0x41).add('key 1').arrive('fagranc').stand(0x51).add('wait 10').stage('QUEST_UNSHRINE').out().save()
p = part('unshrine', 'The UnShrine appears on Beamday: three riddles, its lord, the Dragon Crystal')
p.add('poke weekday = 5', 'poke game_hour = 23', 'poke game_minute = 56', 'wait 12', 'expect unshrine_node != 0', 'shot appears')
p.town(23).keys('1').type('tetrahagael').add('wait 3').type('skalet rha').add('wait 3').entry('unshrine', 0, 0x85, 0x58).type('a mystic one').arrive('unshrine').click(0x59).add('until dungeon_level == 1 max 40', 'wait 6', 'shot lord', 'wait 60', 'shot fight')
p.stand(0x59).add('wait 4').take(0x59, 'ITEM_DRAGON_CRYSTAL').stand(0x50).add('wait 10').stage('QUEST_FAGRANC_LEVEL_7').out().save()
p = part('dragon_fagranc_7', 'The Dragon Crystal goes to a keep; the last level of Fagranc and the Chaos Crystal')
p.town(11).keys('3').add('shot miracle').keys('space').leave_town().town(19).entry('fagranc', 7, 0x66, 0x47).add('key 1').arrive('fagranc').take(0x42, 'ITEM_CHAOS_CRYSTAL').stand(0x48).add('wait 10').stage('QUEST_DELIVER_CHAOS_CRYSTAL').out().save()
p = part('chaos_king', 'The Chaos Crystal goes to a keep; the King is mad: his guards, the first level of the castle')
p.town(15).keys('3').add('shot miracle', 'expect quest_stage == QUEST_KILL_KING').keys('space').leave_town().town(18).add('shot mad').keys('1').add('shot fool').keys('1').add('shot guards').add('key space').arrive('castle').add('wait 12', 'shot castle').out().add('wait 3', 'print current_site screen_mode_flags').save()
p = part('victory', 'The last fight in the castle, the victory text and picture, then only load or quit: the game saved before is loaded')
p.add('file LEGEND03.SAV story_03.sav').town(18).entry('castle', 2, 0x88, 0x15).keys('1', '1').add('key space').arrive('castle').take(0x27, 'ITEM_CRYSTAL_KEY').add('expect heroes[0].inventory[14] == ITEM_CRYSTAL_KEY', 'poke heroes[0].equipment[7] = 14', 'key f8', 'wait 2').click(0x05).add('wait 40', 'shot door').click(0x05).add('until room_map_x == 7 max 40', 'expect room_state_flags !& ROOM_BOSS_REQUESTED', 'wait 6', 'shot king', 'wait 60', 'shot fight')
p.stand(0x51).add('wait 2', 'poke heroes[0].inventory[13] = ITEM_ORNATE_KEY        # lies on level 1', 'poke heroes[0].equipment[7] = 13', 'key f8', 'wait 2').click(0x50).add('wait 40', 'shot last_door').click(0x50).add('until room_map_y == 7 max 60', 'wait 6', 'shot last_room')
p.stand(0x43).add('wait idle', 'shot victory', 'key space', 'wait idle', 'shot picture', 'key space', 'wait idle', 'shot menu', 'key f10', 'wait idle', 'shot no_save', 'key f1', 'wait idle', 'key 3', 'wait idle', 'key enter', 'wait idle', 'key enter', 'wait idle', 'shot loaded', 'expect quest_stage == QUEST_FAGRANC_LEVEL_2')
if __name__ == '__main__':
    for p in P: p.write()
