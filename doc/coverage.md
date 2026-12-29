# What the scenarios do not reach

Measured on the original with `lockstep.py suite --cover`, listed with `lockstep.py cover --missing`: 4942 of 4963 blocks (99.6 %), 20616 of 20650 instructions (99.8 %), 556 of 559 functions, 275 scenarios.
Of the 21 blocks left, 20 can not be reached by any data (first table; 9 of them are the three functions that nothing calls) and one, 004b, ends in a hang of the original (below).
"Reached" means executed once, not every combination of values. Some states are set by `poke` or `call`, above all in the `*_seldom`, `*_rare`, `mon_`, `hero_`, `item_`, `spell_`, `scene_` and `trig_` scenarios.
Whether every monster, item, spell, room and script was tried: "Content of the game" at the end.

## Cannot be reached: follows from the code

| Block | Function | Reason |
|---|---|---|
| 6983, 6d5b, 6d62 | print_number_left_aligned and its two helpers | no call, jump or pointer in the whole program; the last one is called by the second only. `check.py` compares 6983 and 6d62 directly, 56 of 56 calls equal |
| 2c10 | monster_cast_spell | delay >= 10; the only caller runs with delay 0 |
| 4367 | roll_attack_damage | weapon number behind the Mystic weapons; the attack order (341f) is dropped unless the thing in the weapon hand has category weapon, and these end before 5dh |
| 443f, 44a0 | calc_attack_and_defence, calc_attack_score | negative sum; only unsigned bytes are added, the one subtracted value is contained ten times in the sum |
| 4c89 | place_monster_group | field battle past its first room; the caller has already returned (4dec) |
| 8e6d | mix_click_store_spell | frees the old spell of the slot; the slot is the first free one |
| 950e | enter_town | load_file never returns with carry |
| acd1 | town_run_command, tavern | Escape; tested before (acaf) |
| 31ac | update_actor | occupancy code b2-bf. Everything that writes occupancy_map stores 0, 80-8f, b0, b1, c0 or f0-fb |
| 45ca | apply_damage | a monster hurt by another one that is not enthralled. Monster number as attacker comes only from melee_attack, and its only caller lets a monster strike a monster only with that flag; spells of monsters carry 7fh |
| 70b2 | blit4_masked | BH set; BH is cleared at 7085 and comes back unchanged |

## Reached only with made-up data

The game has no trigger, map or page that leads here, so `trig_rare`, `town_rare` and `mon_rare` write the records themselves; the rebuild does the same as the original.

| Block | Function | Case |
|---|---|---|
| 3b7f 3b95 3bd2 3be4 3bee 3c01 | fire_cell_trigger | a door of another level, already open, without lock, not shown in this room |
| 3c78 3c89 3cff 3d07 | fire_cell_trigger | full template, a thing in another room or not shown |
| 3de8 3f75 3f97 3fbe 4062 417c | fire_cell_trigger, locate_level_map_bit | platform back at home, level without a map, square without a room, somebody on the floor that vanishes |
| 3893, 5cc4 | do_shut, find_adjoining_door_record | locked door without record in the template of its room or of the neighbour |
| 98ba, a3d2, bcb4 | load_dungeon_level, handle_guild_subpage, update_unshrine | no such level, no such page, corner not on the map |
| 459d | apply_damage | Disrupt has killed the monster and Damage follows in the same spell (original bug: the low byte of the damage is taken for the number of the one hit). Real spells can do this |

## Reached, but no scenario

004b in entry: no memory for the speaker driver (`set sound 3`, `set fail alloc skip 1`). Only the BIOS byte becomes 4, the program keeps sound type 3, loads the driver R42 all the same and hangs. The rebuild hangs too, at the same address (3A20:674F) after the same DOS calls. A bug of the original, kept; a hang can not be a scenario that ends CLEAN.

## The small programs

| Program | Blocks | Instructions | Functions | Scenarios |
|---|---|---|---|---|
| SELECT | 508 of 516 | 98.3 % | 64 of 64 | 29 |
| LEGPIC | 214 of 219 | 98.3 % | 22 of 22 | 48 |
| INTRO | 51 of 51 | 100 % | 5 of 5 (`machine_fingerprint_crc` lies in another segment and is not measured) | 43 |
| LBOOT | not measured, `--cover` does not work for it | | | 19 |

What is left there: SELECT 0467 1251 1257 1287 (forms of packed data; every scenario unpacks the same fixed files, and they do not have them), 0750 (asks again whether SI is
below 7d00h, right after the loop has ended because it is not), 13d7 (a text code that no text has), 1450 and 14a1 (text with background; the switch is set only after the text is drawn). LEGPIC 0410 04ca 04d6 (animation command 4, in neither
script), 065b (text code), 06ae (background colour is always 0).

## SETUP

172 scenarios (`scripts/setup_check.py`), measured with `scripts/setup_cover.py`: 142 of 152 functions, 2418 of 2844 places. Not run: `pkware_implode` with its 6 helpers (no caller; function tests only) and
three empty interrupt handlers. The other places are listed in `build/setup_cover.json` and were not examined one by one. The installation ran with archives made for the test, because the real disks are missing.

## Content of the game

Code coverage does not tell whether every monster or item was tried. `scripts/content.py` therefore takes the lists from the data of the game itself (item table, trigger table, level maps, scene
scripts, monster files) and records on the original what the scenarios really do with them: registers at fixed places of the program and the state after every stop.

    python scripts/content.py run [SCENARIO..]      record (original only), result in build/content.json
    python scripts/content.py report [-v]           each list, what is missing; -v: which scenario did it

| List | Done | What | Mostly in |
|---|---|---|---|
| trigger | 288 of 288 | trigger records of the dungeons, each fired in its room | `trig_LL` |
| scene | 17 of 17 | scene pictures (towns, guild, king, banners) | `town_*, scene_*` |
| anim | 226 of 226 | scene animations that can start (chance not 255), or that another script starts | `scene_NN` |
| anim_end | 204 of 204 | the same, run to the last command (scripts that restart themselves have no end) | `scene_NN` |
| effect | 72 of 72 | spell effects on Berserker, Runemaster, Troubadour, Assassin, monster and empty cell: 12 x 6 | `spell_*` |
| carried | 178 of 178 | things of the item table that a hero has carried | `item_*, dun_*` |
| equipped | 142 of 142 | things that can be equipped (bags, Craven Image and Holy Relic are used up instead) | `item_equip*, item_wear` |
| equipped_by | 383 of 383 | class and thing: every one that a class may equip | `item_class1-3` |
| use | 68 of 68 | things with a power, used | `item_use*` |
| weapon | 28 of 28 | weapons and the bare hand, struck with | `item_weapons*` |
| weapon_wounds | 28 of 28 | the same, a monster wounded | `item_weapons*` |
| monster | 26 of 26 | monster pictures, as an enemy in a room | `mon_*` |
| monster_strikes | 26 of 26 | the same, strikes a hero | `mon_every1-2` |
| monster_hurt | 26 of 26 | the same, is wounded | `mon_every1-2` |
| monster_killed | 26 of 26 | the same, is killed, by sword and by spell | `mon_every1-2` |
| monster_flag | 8 of 8 | kinds of monster behaviour (caster, phantom, teleport, antimage, erratic, follower..) | `mon_fight*, mon_pictures*` |
| room | 327 of 327 | fixed rooms placed on the level maps, with their turn | `dun_rooms_LL` |
| square | 1031 of 1031 | squares of all 23 level maps, rooms and corridors | `dun_rooms_LL, dun_walk_LL` |
| site | 24 of 24 | towns, keeps and special places of the map | `town_sites` |
| quest | 14 of 14 | stages of the story | `story_*` |
| song | 8 of 8 | songs of the Troubadour | `hero_songs` |
| command | 6 of 6 | commands: push, take, look, open, shut, class action | `hero_commands` |
| hero_order | 34 of 34 | class and order (the six commands, off-hand thing, weapon, selected thing) | `item_orders, hero_*` |
| plaque | 42 of 42 | texts on walls and signs | `dun_plaques` |

Every scenario counted here is also run in step with the rebuild and is CLEAN. What this does not mean: not every combination (a monster of every kind against every spell with every item) and not every
random outcome. States are often set by `poke` instead of played; played from the new game to the victory is the chain `story_01` to `story_13`, with a save at each key moment.

A find of this: `scene_05` enters the UnShrine while it is not on the map. The original then puts the party at 0,-3; the rebuild had kept the old position (corrected in `resolve_site_arrivals`).
