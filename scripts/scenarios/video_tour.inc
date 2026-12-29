# part of the video_ scenarios: map, town, inventory, mixing, dungeon with map, mixing bowl, messages; the pointer over all parts of the screen
wait 4
move 20 175
wait 4
move 151 120
wait 4
shot map
key v
wait idle
move 160 100
wait 3
key space
wait 3
town 1
until screen_mode_flags & 0x40 max 60
wait 4
move 21 160
wait 3
shot town
click town_regions[2]
wait 3
click town_regions[12]
wait 6
move 41 183
wait 3
click mixing_regions[0] 0x28 8
wait 3
shot mixing
key numlock
wait idle
key n
wait 3
click mixing_regions[2]
wait 6
click town_regions[6]
until screen_mode_flags == 0 max 30
wait 3
move 100 172
dungeon 0
wait 16
move 101 183
wait 6
key f7
wait 4
shot dungeon
move 31 3
wait 3
click dungeon_hot_areas[1]
wait 6
shot level_map
key space
wait 5
key f4
wait 2
poke heroes[3].selected_slot = 8
click dungeon_hot_areas[6]
wait 8
shot bowl
click mixing_regions[2]
wait 8
shot back
click dungeon_hot_areas[2]
wait idle
move 300 184
wait idle
shot inventory
