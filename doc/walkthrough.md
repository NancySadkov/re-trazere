# Walkthrough

The game from start to end, worked out from `quest_stage`, `room_triggers`, `floor_items` and the texts of the towns.
`scripts/scenarios/story_01_...` to `story_13_...` play it (written by `gen_story.py`, each part starts with the save file of the part before).
Level = number in the tables, from 0; the map in the game shows one more. Room = square of the level map, cell = place in the room, both packed x, y (hex).

| Stage | `quest_stage` | What ends it | Place |
|---|---|---|---|
| 0 | `QUEST_START` | visit the guild | Treihadwyl |
| 1 | `QUEST_SEE_KING` | bring the Permit to The King: Ornate Key and gold | Permit: guild cellar level 1, room f1, cell 52 |
| 2 | `QUEST_FAGRANC_LEVEL_2` | step on a cell; the Ornate Key opens the gate of the city | Fagranc level 2, room b3, cell 41 |
| 3 | `QUEST_SEE_ANCIENT` | the Ancient asks for his staff | The Ancient |
| 4 | `QUEST_DARK_TOWER` | step on a cell. Name at the door: KILIJAN | Dark Tower level 4, room 35, cell 82; Ancient Staff: same room, cell 61 |
| 5 | `QUEST_FAGRANC_LEVEL_4` | step on a cell. The staff brings 2000 gold from the Ancient, but is not needed | Fagranc level 4, room e5, cell 41 |
| 6 | `QUEST_SEWER` | step on a cell. The greeting of the Ratmen opens the sewer (flag 4000h) | Balenhalm, sewer level 0, room 38, cell 57; Serpent Crystal: same room, cell 54 |
| 7 | `QUEST_DELIVER_CRYSTAL` | give a crystal to a keep | Delmortis, Hightower, Eb's Pass or Boot Hill |
| 8 | `QUEST_MOONHENGE` | step on a cell. Word for the stones: ZENDITES | MoonHenge level 0, room c2, cell 86; Moon Crystal: same room, cell 46 |
| 9 | `QUEST_FAGRANC_LEVEL_6` | step on a cell | Fagranc level 6, room d9, cell 51 |
| 0ah | `QUEST_UNSHRINE` | step on a cell. Riddles: TETRAHAGAEL, SKALET RHA, MYSTIC | UnShrine level 1, room 86, cell 50; Dragon Crystal: same room, cell 59 |
| 0bh | `QUEST_FAGRANC_LEVEL_7` | step on a cell | Fagranc level 7, room 66, cell 48; Chaos Crystal: same room, cell 42 |
| 0ch | `QUEST_DELIVER_CHAOS_CRYSTAL` | give the Chaos Crystal to a keep (this ends any stage) | a keep |
| 0dh | `QUEST_KILL_KING` | step on the last cell (`TRIG_WIN_GAME`) | The King's castle level 2, room 77, cell 43 |

* The UnShrine is on the map only from midnight of Beamday until 7 o'clock, at one of four places at the edge.
* Bosses come into the next new fixed room after a cell has asked for them (`TRIG_REQUEST_BOSS`): Dark Tower level 4, room 36, cell 60;
  UnShrine level 0, room 85, cell 59; castle level 2, room 88, cell 05 (the King and two guards stand in room 78).
* The way at the end: the Crystal Key in room 88 (cell 27) opens its west door, an Ornate Key from level 1 (room dc) the door from 78 to 77.
* A crystal given to a keep destroys all armies and frees all occupied sites.
* After the victory: text, picture, then the disk menu without saving until a game is loaded or the player quits.
