/* LEGGO data: heroes: health display, songs, commands, messages, powers of ten and bit masks.
   The order and sizes give every variable its original offset. */
#include "leg.h"

uint8_t gap_34bf_6d34[3] = {0xff, 0xfb, 0xf3};  /* 6d34  */
uint8_t health_level_y[5] = {0x1a, 0x12, 0xc, 6, 0};  /* 6d37 pixel offset of the top head for health level/2 */
uint16_t health_column_pos[4] = {0x8750, 0x7730, 0x6710, 0x8710};  /* 6d3c per portrait: low byte x, high byte y of the health column */
uint8_t class_to_portrait[4] = {0, 3, 1, 2};  /* 6d44 class (+4a) -> hero/portrait slot: 0,3,1,2 */
ScreenXY damage_popup_positions[4] = {{0x45, 0x8d}, {0x25, 0x7d}, {5, 0x6d}, {5, 0x8e}};  /* 6d48 position of the damage number per hero */
uint8_t damage_popup_colours[16] = {1, 2, 3, 4, 5, 5, 5, 5, 5, 5, 5, 0xf, 0xe, 0xd, 0xc, 8};  /* 6d58 colour by timer */
uint8_t song_stat_offsets[8] = {8, 2, 0xe, 0xa, 0, 0xff, 4, 6};  /* 6d68 Song -> offset from char+10h: dex,str,defence,con,AC,none(ff),int,speed */
uint8_t song_icon_colours[8] = {0x1c, 0x39, 0x29, 0x31, 0, 0x18, 0x4e, 0x57};  /* 6d70 colour map of the note icon per song */
uint8_t teleport_outline_cycle[8] = {2, 8, 1, 4, 4, 1, 8, 2};  /* 6d78 Outline colours while teleport is armed */
uint8_t hidden_outline_cycle[8] = {4, 9, 0xd, 0xb, 0xb, 0xd, 9, 4};  /* 6d80 Outline colours while hidden */
handler hero_command_table[6] = {0x3492, 0x34ea, 0x3612, 0x3742, 0x3746, 0x392c};  /* 6d88 Near handlers of pending command bits 0-5: push 3492, take 34ea, look 3612, open 3742, shut 3746, attack 392c */
uint8_t msg_door_will_not_budge[5] = {0xfe, 0xe, 0xb9, 0xbb, 0xff};  /* 6d94 "The door will not budge" */
uint8_t msg_door_locked_with[13] = {0xfe, 0xe, 0xb9, 0x7f, 0xba, 0x33, 0xfa, 0x6e, 0xf9, 0, 0xf9, 0, 0xff};  /* 6d99 "The door is locked with a.." + key name */
HitMessage msg_hits_for = {0, 0, {0x34, 0xf8}, 0, 0xff};  /* 6da6 <attacker> <verb> for <number> */
LuckMessage msg_luck_save = {0, {0x32, 0x33, 0x31, 0xfa, 0x79}, 0, 0xff};  /* 6dad <hero> does a luck-y dodge/ward/block/parry */
OutOfLuckMessage msg_out_of_luck = {0, {0xfa, 0x27, 0xfa, 0x73, 0x31, 0x35, 0x36, 0xff}};  /* 6db5 <hero>'s luck just ran out */
uint8_t msg_hero_takes_item[10] = {0, 0x38, 0x33, 0xfa, 0x6e, 0xfb, 0, 0xfb, 0, 0xff};  /* 6dbe "<hero> takes .." + item */
uint8_t msg_hero_sees_nothing_there[5] = {0, 0x3a, 0x3b, 0x3c, 0xff};  /* 6dc8 Used when take or look finds nothing */
uint8_t msg_hero_cannot_carry_more[5] = {0, 0x3d, 0x3e, 0x3f, 0xff};  /* 6dcd  */
uint8_t msg_hero_finds_treasure[4] = {0, 0x40, 0x42, 0xff};  /* 6dd2  */
uint8_t msg_hero_finds_no_treasure[5] = {0, 0x40, 0x41, 0x42, 0xff};  /* 6dd6  */
uint8_t msg_hero_sees_actor[4] = {0, 0x3a, 0, 0xff};  /* 6ddb Byte 2 patched with "monsters" (43) or hero name token */
uint8_t gap_34bf_6ddf[1] = {0x90};  /* 6ddf  */
Offset quick_tile_offsets[3] = {0x1014, 0x1290, 0x150c};  /* 6de0 buffer offsets 1014,1290,150c of the saved quick-item areas */
ScreenXY quick_item_pos[3] = {{0x120, 0x60}, {0x100, 0x70}, {0xe0, 0x80}};  /* 6de6 icons of the selected item, weapon and off-hand item */
uint16_t quick_item_fields[3] = {0x40, 0x3c, 0x3d};  /* 6df2 hero field offsets of the 3 quick items; [0] is computed as 36h+[+40] or ffff, others 3c,3d */
uint32_t powers_of_ten[8] = {1L, 0xaL, 0x64L, 0x3e8L, 0x2710L, 0x186a0L, 0xf4240L, 0x989680L};  /* 6df8 1..10000000 */
uint8_t bit_masks_byte[8] = {1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80};  /* 6e18 1 shl n (bytes) */
uint16_t bit_masks_word[16] = {1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000};  /* 6e20 1 shl n (words) */
