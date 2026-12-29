# part of the sound_ scenarios: map, song, dungeon with blows, leaving, loading a game, quitting
dungeon 0
wait 25
call play_music tune=2
wait 3
call play_music tune=9
wait 3
call play_music tune=0xff
wait 3
call play_sound_effect effect=0
wait 3
call play_sound_effect effect=3
wait 3
call play_sound_effect effect=0x10
wait 3
call play_sound_effect effect=0x11
wait 3
shot dungeon
call leave_dungeon
wait 12
expect screen_mode_flags !& 0x80
town 1
until screen_mode_flags & 0x40 max 60
wait 6
click town_regions[4]
wait idle
key numlock
wait idle
key f1
wait idle
key 1
wait idle
key enter
wait idle
key space
wait idle
shot loaded
expect current_site == 1
key numlock
wait idle
key f5
wait idle
key y
wait exit
