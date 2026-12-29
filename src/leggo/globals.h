#ifndef GLOBALS_H
#define GLOBALS_H

#include "types.h"

/* ---- segment 0000 (low memory, not part of the program) */
#define ivt_int9_offset                LOW_MEMORY(uint16_t, 0x24)  /* Interrupt vector 9 */
#define ivt_int9_segment               LOW_MEMORY(Segment, 0x26)
#define ivt_int24_offset               LOW_MEMORY(uint16_t, 0x90)  /* Interrupt vector 24h */
#define ivt_int24_segment              LOW_MEMORY(Segment, 0x92)
#define ivt_int80_offset               LOW_MEMORY(uint16_t, 0x200)  /* Interrupt vector 80h, set to 5957:0000 (a lone IRET); never read in LEGGO */
#define ivt_int80_segment              LOW_MEMORY(Segment, 0x202)
#define bios_crtc_port                 LOW_MEMORY(uint16_t, 0x463)  /* BIOS 40:63: CRT controller port 3d4 or 3b4 */
#define bios_video_type                LOW_MEMORY(VideoType, 0x4f0)  /* BiosCommArea.video_type */
#define bios_locator_type              LOW_MEMORY(LocatorType, 0x4f1)  /* BiosCommArea.locator */
#define bios_sound_type                LOW_MEMORY(SoundType, 0x4f2)  /* BiosCommArea.sound_type */
#define bios_saved_video_mode          LOW_MEMORY(uint8_t, 0x4f3)  /* BiosCommArea.saved_video_mode */
#define bios_save_segment              LOW_MEMORY(Segment, 0x4f4)  /* BiosCommArea.save_segment */

/* ---- segment 1000 (inside the code) */
extern Segment far saved_int9_segment;  /* 0490 Original keyboard vector segment */
extern Offset far saved_int9_offset;  /* 0492 Original keyboard vector offset */
extern Segment far saved_int24_segment;  /* 0494 Original critical error vector segment */
extern Offset far saved_int24_offset;  /* 0496 Original critical error vector offset */
extern FAR_PTR(void) far saved_int8_vector;  /* 0498 Original timer vector, chained every third tick */
extern volatile uint8_t far bios_tick_divider;  /* 049c Counts 3..1; BIOS timer is chained on 0 */
extern DriverPointer far sound_driver;  /* 0667 Far pointer to the loaded sound driver (S00.BIN or R4x.PAC). Offset 0 = API or SoundMailbox, 4 while the driver of types >=2 is started or closed */
extern Segment far music_data_segment;  /* 066b Segment of R8x/R0x.PAC music bank (sound type 0/1) */
extern uint8_t far sound_tick_enabled;  /* 066d ff = timer handler calls driver function 2 */
extern SoundType far sound_type;  /* 066e Copy of 0:04f2: 0 AdLib, 1 Roland (INTRO init test), 2/3 self-contained R4x driver, 4 none */
extern uint8_t far last_item_taken;  /* 066f Item id of the last item picked up by 5cc5 (5d=gold) */
extern POLLED(ScanCode) far last_scancode;  /* 0670 Last make code, 0 = consumed */
extern LocatorType far locator_type;  /* 0671 Copy of 0:04f1 */
extern POLLED(PointerButtons) far pointer_button_state;  /* 0672 bit7 new click (cleared by consumer), bit6 button held */
extern volatile PointerKeyState far pointer_key_state;  /* 0673 Keys down now and at the previous poll */
#define pointer_key_bits_previous      (*(uint8_t far *)((uint8_t far *)&pointer_key_state + 1))  /* Key bits of the previous tick */
extern volatile uint8_t far pointer_key_speed;  /* 0675 Keyboard pointer speed in pixels per tick 2..5 */
extern uint8_t far pointer_key_accel_count;  /* 0676 Ticks held; every 12 the speed rises */
extern volatile uint16_t far pointer_x;  /* 0677 Pointer x 0..310 */
extern volatile uint16_t far pointer_y;  /* 0679 Pointer y 0..184 */
extern volatile uint16_t far drawn_pointer_x;  /* 067b Position at which the pointer is currently drawn */
extern volatile uint16_t far drawn_pointer_y;  /* 067d Position at which the pointer is currently drawn */
extern POLLED(uint8_t) far tick_countdown;  /* 067f Decremented to 0 at 54.6 Hz; frame loops load 6 */
extern VideoType far video_type;  /* 0680 Copy of 0:04f0: 0 CGA, 2 Tandy, 6 EGA, 7 VGA planar, 8 MCGA mode 13h */
extern uint8_t far playing_song;  /* 0681 Song code whose music is playing, ff none, f8 forces refresh */
extern uint8_t far frame_counter;  /* 0682 +1 per game frame, wraps at 256; low bits schedule periodic events */
extern uint8_t far text_background_opaque;  /* 0683 ff text drawn with background colour, 0 transparent */
extern POLLED(uint8_t) far page_flip_pending;  /* 0684 EGA: ff after a page is written, cleared when shown; CGA/Tandy: busy flag during present */
extern uint16_t far sequencer_mask_shadow;  /* 0685 value of the EGA map mask register being written (index, data) */
extern Segment far ega_draw_page_segment;  /* 0687 A000/A800, hidden page; toggled by 0800h on flip */
#define visible_page_toggle            (*(uint8_t far *)((uint8_t far *)&ega_draw_page_segment + 1))  /* bit3 = EGA page 8000h is shown next */
extern Segment far draw_target_segment;  /* 0689 Destination buffer for blitters: 4176 back buffer or cs:068d background */
extern Segment far save_block_segment;  /* 068b Block from LBOOT (0:04f4): SELECT/save data at start, later monster sprites or overworld picture */
extern Segment far work_buffer_segment;  /* 068d 32000 byte buffer: room background without moving objects */
extern uint8_t far message_timer;  /* 068f frames before the message panel scrolls on (5ah new, 1eh between lines); bit7 = text changed */
extern uint8_t far message_ring_top;  /* 0690 first visible row 0-18h of the message ring */
extern uint8_t far message_rows_pending;  /* 0691 visible overland message lines - 1 (ff none, max 3) */
extern uint8_t far message_ring_write;  /* 0692 next row (0,8,16) to write a message in */
extern PresentFlags far present_flags;  /* 0693 bit7 action bar dirty (176 rows), bit6 message area dirty (200 rows), bit0 message area cleared */
extern uint8_t far pointer_key_scancodes[6];  /* 0694 4C keypad5, 1D Ctrl, 4D right, 4B left, 50 down, 48 up */
extern uint8_t far portrait_oval_insets[18];  /* 0fa0 Per-line inset used by clear_portrait_oval */
extern uint8_t far dungeon_fixture_file_digit[8];  /* 208b ASCII digit for PACS\F?.PAC per dungeon ("01011100") */
extern uint8_t far fixture_variant_block_a[8];  /* 2093 Per dungeon index of first 0xfa8-byte fixture variant block (047c words copied) */
extern uint8_t far fixture_variant_block_b[8];  /* 209b Per dungeon index of second fixture variant block (0358 words copied) */
extern uint8_t far rng_state;  /* 2473 8-bit shift register state: bit(s^(s>>3)) shifted in from the top */
extern uint8_t far room_rng_state;  /* 24f3 Reproducible LFSR state (24cd) used for shop stock, prices, rumours; shops seed it with location_kinds[loc]+page type+day/2 (b329) */
extern uint8_t far session_random_seed;  /* 24f4 Random seed drawn once at program start (017f-019c), added to tavern rumour/minstrel town/MoonHenge portent rolls; not used by shop stock or prices, so those town picks differ after a restart */
extern volatile uint8_t far timer_tick_busy;  /* 255d Re-entrancy guard of timer_tick_update */
extern uint8_t far bit_reverse_table[256];  /* 6bcd filled at startup */
extern uint8_t far colour_2_call_operand;  /* 7468 low byte of the address of the routine that draws colour 2, set by set_colour_map */
extern uint8_t far colour_3_call_operand;  /* 7471 low byte of the address of the routine that draws colour 3, set by set_colour_map */
extern uint8_t far colour_4_call_operand;  /* 7486 low byte of the address of the routine that draws colour 4, set by set_colour_map */
extern uint8_t far colour_5_call_operand;  /* 7494 low byte of the address of the routine that draws colour 5, set by set_colour_map */
extern uint8_t far colour_6_call_operand;  /* 74a2 low byte of the address of the routine that draws colour 6, set by set_colour_map */
extern uint8_t far colour_7_call_operand;  /* 74ae low byte of the address of the routine that draws colour 7, set by set_colour_map */
extern uint8_t far expand_end_or_outline_hook;  /* 74b0 OPCODE_RET: plain expansion, OPCODE_NOP: recolour_outline follows */
extern uint8_t far outline_colour_bits;  /* 74e2 palette index used by recolour_outline (1 = leave) */
extern uint8_t far ega_overland_palette[17];  /* b84f 16 EGA palette registers + overscan for the overland map (int10 ax=1002) */
extern Offset far route_mob_offset;  /* c26d mob offset from 0378 during route search; 0 = party (orthogonal steps preferred) */
extern Segment far load_name_segment;  /* c8be saved DS for load_file retry */
extern Offset far load_name_offset;  /* c8c0 saved DX for load_file retry */
extern Segment far load_dest_segment;  /* c8c2 saved ES for load_file retry */
extern Offset far load_dest_offset;  /* c8c4 saved BP for load_file retry */

/* ---- segment 1ca3 */
extern CombatScratch far combat;  /* 0000 Shared combat record of the attack being resolved */
extern int8_t far outline_offsets[16];  /* 0010 8 dx,dy pairs for icon outlines */
extern uint8_t far item_category_thresholds[9];  /* 0020 Lowest item id of each category (01 helm,11 amulet,17 boots,1d shield,28 body armour,35 gloves/rings,42 weapons,5d misc,a9 instruments), used by 1a38 */
extern Offset far actor_offset_tables[4];  /* 002a SS pointers to dx,dy sprite offset tables by actor size class (3=heroes) */
extern uint8_t far pointer_sprite_tandy_cga[96];  /* 02b2 Tandy: 50h image + 50h mask, second copy for odd x; CGA: 4 pre-shifted sets of 60h (built at startup) */
extern uint16_t far pointer_planes_ega[64];  /* 0312 4 planes x 16 rows of the EGA pointer */
extern uint16_t far pointer_mask_ega[16];  /* 0392 EGA pointer mask */
extern uint16_t far pointer_sprite_tandy_src;  /* 03b2 Tandy pointer pictures (140h bytes), copied to 02b2 at startup */
extern uint8_t far unpac_key[256];  /* 0432 unpacker: substituted byte values */
extern uint8_t far unpac_second[256];  /* 0532 unpacker: second byte of each pair */
extern uint8_t far unpac_first[256];  /* 0632 unpacker: first byte of each pair */
extern uint8_t far unpac_lookup[256];  /* 0732 unpacker: byte -> 0 literal, 80 or index, ff search */
extern uint16_t far main_stack_top_word;  /* 0a30 top word of the program stack: return address of calls made after SP was reset to 0a32 */

/* ---- segment 1d47 */
extern uint8_t far fixed_icon_colours[3];  /* 0000 colour map of the pack, map and flee icons (draw_dungeon_hud) */
extern uint8_t far floor_colour_groups[40];  /* 0003 5 groups of 8 colour maps */
extern uint8_t far missile_sprites[2208];  /* 0030 45h bytes each, 23 rows */
extern uint8_t far burst_sprites[3228];  /* 08d0 Explosion/impact frames, offsets DS:7674 */
extern uint8_t far stationary_spell_sprites[1392];  /* 156c 4 frames of 0aeh bytes */
extern uint16_t far floor_diamond_mask[32];  /* 1adc packed: road bits + node coordinates (500h bytes unpacked) */
extern uint8_t far floor_shapes[832];  /* 1b1c c0h bytes each: 32x16, 3 planes */
extern uint8_t far packed_world_sprites[4296];  /* 1e5c packed: sun, moon, party, patrols, armies, markers, UnShrine (2678h bytes) */
extern uint8_t far packed_world_hitmap[5448];  /* 2f24 packed: hidden pointer-to-node image (4880h bytes) */
extern uint8_t far packed_world_picture[12080];  /* 446c packed: overland map picture for the current video type (7d00h bytes) */
extern uint8_t far tile_colour_sets[1536];  /* 739c shapes 76-7d of the current dungeon set */
extern TileProperty far tile_property_table[256];  /* 799c 2 bytes per tile: +0 graphic, bit7 solid; +1 colour map, ff = drawn from the room seed */
extern uint8_t far floor_item_sprites[2322];  /* 7b9c 16 px wide, 6 bytes per row, offsets DS:730e */
extern uint8_t far item_icon_sprites[4860];  /* 84ae 90 bytes each (16x15, 3 planes), index = item record byte 0 */
extern ScreenXY far fixed_icon_pos[3];  /* 97aa pack, map and flee icons */
extern Offset far item_icon_offsets[27];  /* 97b6 */
extern uint8_t far item_icon_y_adjust[26];  /* 97ec */
extern uint16_t far hud_image_dims[14];  /* 9806 low byte words wide, high byte rows */
extern Offset far hud_image_offsets[14];  /* 9822 relative to 9a2e */
extern Offset far hud_object_parts[16];  /* 983e */
extern uint8_t far hud_object_part_count[16];  /* 985e */
extern uint16_t far wallpaper_tile[128];  /* 9926 32x32 2 planes */
extern uint8_t far action_bar_masks[8];  /* 9a26 20,20,20,10,8,4,2,1 */
extern uint8_t far hud_images[1656];  /* 9a2e 3-plane stone tiles and hand signs */
extern uint8_t far corner_wall_top[264];  /* a0a6 */
extern uint8_t far corner_wall_bottom[264];  /* a1ae */
extern uint8_t far action_slab[216];  /* a2b6 48x12 */
extern uint8_t far action_slab_joint[72];  /* a38e 16x12 */
extern uint8_t far health_heads[288];  /* a3d6 4 heads 16x9, 4 planes */
extern uint8_t far status_icons[144];  /* a4f6 note, regeneration, antimage 16x8 3 planes */
extern uint8_t far retreat_icon_overlay_a[96];  /* a586 Flicker picture of the retreat icon */
extern uint8_t far retreat_icon_overlay_b[80];  /* a5e6 Second flicker picture of the retreat icon */
extern Offset far mascot_part_offsets[4];  /* a636 */
extern uint16_t far mascot_part_dims[4];  /* a63e */
extern uint8_t far mascot_part_base_image[4];  /* a646 */
extern Offset far mascot_image_offsets[15];  /* a64a */
extern uint8_t far mascot_frames[156];  /* a668 4 part images per frame */
extern Offset far mascot_sequences[20];  /* a704 pointers to frame lists ended by bit7; numbers >=20 clamp not checked */
extern uint8_t far mascot_images[3168];  /* a7ac 4-plane, image 0 = 48x56 whole figure */
extern uint8_t far item_icons[5828];  /* b40c 32 px wide 3-plane */

/* ---- segment 29f4 */
extern ObjectFrame far object_frames[124];  /* 0000 door and fixture pictures of the dungeon (F?.PAC) */
extern uint8_t far object_cycle_frames[88];  /* 01f0 8 frames per animation id */
extern uint8_t far object_image_dims[508];  /* 0248 4 bytes: words-1, rows-1, BE offset*4 upward */
extern uint8_t far object_image_offsets[254];  /* 0444 big endian, relative to 0542 */
extern uint8_t far object_image_data[0x8b46];  /* 0542 4-plane words */
extern uint8_t far border_gfx[480];  /* 9088 ABORDPC.PAC: location frame border tiles */
extern uint8_t far border_gfx_overlay[816];  /* 9268 second layer of the location frame border */
extern ColourMap far border_colour_maps[9];  /* 9598 colour maps of the scene frames and the re-clothe panel (number 4) */
extern SceneBorderColours far border_colour_index[17];  /* 95ce colour map numbers per SceneId, SCENE_KING_AUDIENCE included; hero_clothes_maps follows */
extern ColourMap far hero_clothes_maps[64];  /* 95f0 8 colour maps for each of 4 heroes, then the same for the alternate pictures */
extern uint8_t far uinv_gfx[384];  /* 9858 UINV.PAC: command icons, frame corner, portraits */
extern uint8_t far border_corner_gfx[256];  /* 99d8 16x32 picture drawn at the right border of the scene frame, row 30h */
extern uint8_t far portrait_gfx[4568];  /* 9ad8 8 portraits of 110h bytes (4 characters, +4 alternative when char.+4c bit4) */

/* ---- segment 34bf (data segment) */
extern uint16_t save_magic[2];  /* 0000 1F 2E 3D 4C; start of the 67c4h-byte game state written to LEGEND0n.SAV */
extern HeroRecord heroes[4];  /* 0004 stride 80h, struct Character: Berserker, Troubadour, Assassin, Runemaster records, stride 80h */
#define hero0_cheat_flags              ((uint8_t *)((uint8_t *)&heroes + 0x4c))  /* bit7 set by naming cheat: invulnerable, and Make Weapon opens doors */
#define runemaster_level               ((uint8_t *)((uint8_t *)&heroes + 0x1c1))  /* level byte of hero 3 */
extern uint16_t reagent_stock[8];  /* 0204 Party stock of reagents in REVERSED order: word[7-id]; id 0 Wing of Bat,1 Brimstone,2 Mandrake,3 Crystal,4 Hedjog Venom,5 Dragon Tooth,6 Nightshade,7 Phoenix Claw; max 999 */
extern HeroIndex selected_hero;  /* 0214 Active hero; the Runemaster is the only one who may open spell mixing in town */
extern RoomStateFlags room_state_flags;  /* 0215 80 room untouched since entry, 40 first visit: generate contents, 20 previous room was untouched, 10 party fleeing/retreating to entrance, 08 boss requested by trigger 14h */
extern uint16_t current_actor_index;  /* 0216 Index of actor being updated: 0-3 heroes, 4-11 monsters */
extern Cell room_entry_cell;  /* 0218 cell where the party entered (from dungeon_entry_table on dungeon start) */
extern DiskOperation disk_operation;  /* 021a DISK_BUSY while saving or loading; only written in LEGGO */
extern uint8_t ambient_anim_frame;  /* 021b overland: random 0..15 sun frame (moon uses >>2); reused as another animation counter in dungeons */
extern uint16_t ambient_anim_sequence;  /* 021c Idle animation script 0-7, FFFF none (mixing screen) */
extern uint16_t room_map_x;  /* 021e Map column 0-15 of the room, west to east; random 3..0a in a field battle */
extern uint16_t room_map_y;  /* 0220 Room row 0-15; ff after leaving the dungeon through the north */
extern uint16_t dungeon_level;  /* 0222 Current level inside the dungeon */
extern DungeonId dungeon_index;  /* 0224 Current dungeon; DUNGEON_FIELD_BATTLE while fighting an Evil army */
extern FieldBattle field_battle_flag;  /* 0226 0 dungeon, ff new wilderness battle, 80 wilderness battle already populated */
extern Rune mix_selected_rune;  /* 0227 rune selected for mixing 0-15, >=10h none */
extern uint8_t missile_back_direction;  /* 0228 Spell grammar while mixing: bits0-1 Missiles used, 20h a Missile was mixed after a Surround (blocks Continuous), 40h Continuous used, 80h last shape was Forward/Surround. During casts reused as direction not to spread into */
extern uint8_t spell_slot_rev;  /* 0229 Selected spell slot as 9-slot, FF none */
extern NEAR_PTR(SpellNode) spell_node_free_list;  /* 022a Head of free 16-byte block list, ffff empty */
extern NEAR_PTR(SpellNode) spell_node_heap_top;  /* 022c next never-used 16-byte node, starts at 483e */
extern uint16_t effect_flash_count;  /* 022e Number of effect flashes minus 1 (ffff none) */
extern uint16_t missile_count;  /* 0230 Number of missiles in flight minus 1 (ffff none, max 30h) */
extern uint16_t continuous_spell_count;  /* 0232 Number of continuous spell fields minus 1 (ffff none) */
extern uint16_t monster_reserve;  /* 0234 monster budget of the current area; ambush: army strength in, remaining strength out; negative = exhausted/cleared */
extern uint16_t current_room_id;  /* 0236 room_id_map entry (logical): bit15 random room, low nibble fixed-room template, top 3 bits of low byte orientation */
extern uint16_t runes_known;  /* 023a Bit mask of runes (0-15) the party knows */
extern uint8_t songs_known;  /* 023c Bit mask of 8 bard songs known */
extern uint8_t active_song;  /* 023d FF none; stopped when the instrument is destroyed. Low 3 bits song, upper bits strength */
extern uint8_t mix_anim_id;  /* 023e Mixing figure animation 0-4, FF idle */
extern uint8_t mix_anim_frame;  /* 023f Frame in current mixing figure animation */
extern uint8_t backstab_flag;  /* 0240 0 = backstab (attack score x2, damage x3) */
extern uint8_t guard_flag;  /* 0241 0 = target guards (defence x2) */
extern uint8_t spell_power;  /* 0242 Power of the spell being executed */
extern uint8_t spell_caster;  /* 0243 Hero index of caster, bit7 = from item, ff = monster/trap */
extern SteedType steed_type;  /* 0244 0 none,1 Nags,2 Chargers,3 Destriers; lost when fleeing a field battle */
extern uint8_t dead_heroes_mask;  /* 0245 Bit n = hero n is dead and his corpse item exists; cleared on revival */
extern uint8_t game_over_countdown;  /* 0246 frames until defeat screen after the King's castle falls (starts 32h); ff = forced disk menu */
extern ScreenModeFlags screen_mode_flags;  /* 0247 Which screen is open */
extern HeroIndex selected_character_saved;  /* 0248 Selection to restore when the inventory closes */
extern SiteId current_site;  /* 0249 Site the party is in */
extern SceneId current_scene;  /* 024b Scene whose picture and menu are shown */
extern QuestStage quest_stage;  /* 024d Low 7 bits: task of the moment (QuestStage), advanced by the towns, giving crystals and type 10h triggers; bit 7 audience text, bit 14 sewer offered, bit 15 rumour of this stage heard */
extern uint16_t menu_state;  /* 024f sub-menu state of the current scene; ffff = top menu; meaning depends on scene */
extern uint16_t unshrine_phase;  /* 0251 0..7 appearing/shown, ffff hidden, ff07 down to ff00 fading; started at weekday 6 hour 0, ended at hour 7 */
extern uint8_t monster_level;  /* 0253 Dungeon monster level = average hero level + stage/2 + dungeon bonus */
extern uint8_t game_minute;  /* 0254 0..59, +2 per overland frame */
extern uint8_t game_hour;  /* 0255 0..23, starts at 7 */
extern uint8_t day_of_month;  /* 0256 Day of month (0 based), used in shop seeds */
extern uint8_t game_month;  /* 0257 0..11, name word 6e+month */
extern uint16_t game_year;  /* 0258 displayed +1200 */
extern Weekday weekday;  /* 025a name word 67+n */
extern uint8_t evil_level;  /* 025b starts 7, +1 per month up to 0c; army strength per slot index */
extern uint8_t evil_base;  /* 025c starts 14h, +5 per month while below 27h; base strength of roaming armies */
extern uint8_t reinforcements_enabled;  /* 025d 0 = no random reinforcements in dungeons; set by trigger type 19h */
extern DamagePopup damage_popups[4];  /* 025e per hero */
extern uint8_t party_sprite_files[4];  /* 026e SPIT\Mnn numbers of the heroes, 1a-1d or 1e-21 */
extern uint8_t monster_sprite_files[4];  /* 0272 Tileset ids of current level (copied from dungeon_level_tilesets) */
extern uint8_t visible_inventory_slots[16];  /* 0276 Town inventory strip: inventory slot shown at each of 16 positions, FF empty */
extern SiteShops site_shops[24];  /* 02ab Shop scenes per site, filled by init_site_shops */
extern uint8_t site_aid_requested[19];  /* 030b 1 = a keep should send a patrol here */
extern uint8_t site_reagent_stock[18];  /* 031e apothecary stock bit mask per site, bit n = reagent n (word 10+n) */
extern uint8_t site_node[23];  /* 0330 Site grid cell, x*16+y; the UnShrine cell follows in unshrine_node */
extern uint8_t unshrine_node;  /* 0347 site_node[17h]: current UnShrine cell x*16+y, 0 when absent */
extern int16_t site_garrison[18];  /* 0348 Garrison of sites 0..11h; bit 15 (negative) = enemy occupied, bits 0-14 men */
extern int16_t king_garrison;  /* 036c site_garrison[12h]; negative starts the defeat countdown */
extern MapMob party_mob;  /* 0378 MapMob 0: the player party */
extern MapMob patrol_mobs[8];  /* 0390 MapMob 1..8: friendly patrols, 2 per keep in keep_sites order */
extern MapMob army_mobs[8];  /* 0450 MapMob 9..16: Evil armies */
extern LockedDoor locked_door_table[271];  /* 0510 LockedDoor records; an entry with bit7 in dungeon_level ends the list */
extern uint8_t random_room_door_locks[4];  /* 094e Template number of the adjoining fixed room per side N,E,S,W of a generated room, bit7 none. Its door objects are shared with that room */
extern uint8_t direction_variables[16];  /* 0952 Direction values (0-3) for moving platforms, used by trigger types 7 and 8 */
extern RoomTrigger room_triggers[294];  /* 0962 294 RoomTrigger records of 8 bytes, ended by a byte with bit7 */
extern NEAR_PTR(Rune) trigger_spell_table[10];  /* 12b4 rune sequences of trigger type 11h, ended by ff */
extern uint16_t floor_items_size;  /* 12f4 Offset from 12f6 of the current room's floor item record (kept last) */
extern uint8_t floor_items_db[4096];  /* 12f6 FloorRecord store: header, then piles {cell, entries-1, (item, count)...}; the current room is the last record */
extern Offset level_map_offsets[64];  /* 22f6 Big-endian offsets into level_room_bitmaps indexed by dungeon*8+level, bit15 none */
extern uint8_t level_room_bitmaps[6144];  /* 2376 16 big-endian row words per level: bit (15-x) = room exists */
extern RoomTemplate room_templates[16];  /* 3b76 level file contents (2048 bytes, Rxy.PAC); before the first load: 4-byte initial object list {level code, room, cell, item}, ended by a byte >=80h */
#define room_template_objects          ((uint8_t *)((uint8_t *)&room_templates + 0x64))  /* First object list (room_templates+64h) */
extern uint16_t level_room_map[256];  /* 4376 word per square [y*16+x]: low byte bit7 = corridor (or empty), high byte = template (low nibble) + transform bits; byte-swapped into current_room_word */
extern uint16_t empty_squares[16];  /* 4576 Squares of the level map without a corridor: bit 15-x of row y, bytes swapped. A clear bit on a square without a room is a corridor (get_neighbour_exit_mask) */
extern uint16_t visited_rooms[16];  /* 4596 Per-row room bit masks of current level (auto-map/visited), saved with the level */
extern uint8_t template_exit_masks[56];  /* 45b6 exit mask per template*4+side (see get_neighbour_exit_mask) */
extern NEAR_PTR(Monster) figure_pointers[4];  /* 45ee indexed by actor index: 0-3 unused, 4-0bh = monster_actors, ffff none */
extern NEAR_PTR(Monster) monster_actors[8];  /* 45f6 monsters in the room, ffff free slot */
extern uint8_t shadow_palette[6];  /* 4606 Palette for hidden actors */
extern uint8_t hero_colour_maps[24];  /* 460c 6 logical colours per hero (copied from 29f4:95f0 when created or edited) */
extern uint8_t dungeon_level_tilesets[32];  /* 4624 4 tileset ids per level of current dungeon */
extern EffectFlash effect_flashes[48];  /* 4644 running effect pictures, effect_flash_count + 1 entries */
extern MissilePayload missile_slot_params[16];  /* 46a4 target, power and caster per missile program slot */
extern NEAR_PTR(SpellProgram) missile_spell_nodes[16];  /* 46e4 programs of flying missiles, ffff free */
extern MissileEntry missile_list[48];  /* 4704 Missiles in flight, missile_count+1 entries */
extern NEAR_PTR(SpellProgram) continuous_spell_nodes[16];  /* 4764 programs of continuous spells, ffff free */
extern SpellPower continuous_spell_params[16];  /* 4784 power and caster per continuous program slot */
extern ContinuousSpell continuous_spell_list[48];  /* 47a4 cells with a continuous spell, continuous_spell_count + 1 entries */
extern Rune item_spell_runes[16];  /* 4804 copy of the built-in rune list of an item while it is cast */
extern NEAR_PTR(Rune) prepared_spells[10];  /* 4814 mixed spells: pointers to 16-byte rune lists, FFFF empty */
extern uint8_t prepared_spell_charges[10];  /* 4828 Castings left per mixed spell, max 99 */
extern uint8_t rune_use_counters[12];  /* 4832 casts per effect rune 4-0f, feeds rune_skill_bonus */
extern uint8_t node_pool[1536];  /* 483e 16 byte nodes: up to 96 before room_floor 4e3e */
extern uint8_t room_tiles[100];  /* 4e3e Live tile per cell y*10+x: 0 none, 1-4 exits (3/4 also change level), 5+ floor, a0-af pressure tiles, b0-bf spell-sensitive (rune=low nibble), c0-cb void/floor */
extern uint8_t trigger_cell_map[100];  /* 4ea2 ff where an active trigger exists that is fired by stepping */
extern uint8_t path_grid[100];  /* 4f06 working copy for the path search (80+direction when visited) */
extern OccupancyCode occupancy_map[100];  /* 4f6a y*10+x */
extern uint16_t fixture_count;  /* 4fce Count minus 1 */
extern RoomObject room_fixtures[14];  /* 4fd0 furniture of the room */
extern uint16_t door_count;  /* 5008 Count minus 1 */
extern RoomObject room_doors[14];  /* 500a doors of the room */
extern Offset inscription_offsets[16];  /* 5042 Big-endian text offsets relative to this table */
extern Inscription room_inscriptions[16];  /* 5062 loaded with M80+n.PAC (1 to 15 entries), ended by a byte >=80h; the texts follow */
extern Cell path_queue[128];  /* 5442 cells of the current wave, ends with a byte ff */
extern Cell path_queue_next[128];  /* 5542 cells of the next wave */
extern uint16_t draw_list_count;  /* 5642 entries-1 in draw_sort_list (shared with the dungeon renderer and shop lists) */
extern uint16_t shop_stock[64];  /* 5644 Goods: low byte price/16 as sort key (from a price of 1000h on the low byte of the price: the division is skipped, read from the code a981), high byte item; ffff ends. The tavern stores the numbers of unknown songs here, draw_overland_mobs its {y, mob} list */
extern uint8_t word_list[1620];  /* 5844 Length-prefixed words: 0-0Fh runes, 10h-17h reagents, 18h-1Fh hero names, 46h-5Dh locations, 5Eh-64h buildings, 8Fh.. song titles, 9Fh-A6h attributes */
extern uint8_t item_word_list[808];  /* 5e98 Length-prefixed words used by item names (index = item_defs name bytes); 63h.. rune glyph strings of spell items */
extern ItemType item_types[179];  /* 61c0 */
extern WeaponStats weapon_stats[27];  /* 6758 27 WeaponStats for items 42h-5ch */
extern uint8_t text_victory_window[224];  /* 67c4 Ending text window */
extern uint8_t msg_party_defeated[73];  /* 68a4 "Sadly, your attempts proved pitiful..." */
extern uint8_t save_file_name[13];  /* 68ed "LEGEND00.SAV", digits patched at +6 */
extern uint8_t msg_disk_menu[81];  /* 68fa Menu with load, quit, save */
extern uint8_t msg_disk_menu_no_save[61];  /* 694b Menu with load, quit */
extern uint8_t msg_confirm_quit[157];  /* 6988 Press Y to quit */
extern uint8_t msg_choose_load_slot[71];  /* 6a25 Slot 0-9 to load */
extern uint8_t msg_choose_save_slot[69];  /* 6a6c Slot 0-9 to save */
extern uint8_t msg_confirm_save[27];  /* 6ab1 Digits patched at +1bh */
extern uint16_t confirm_save_slot_digits;  /* 6acc Slot digits inside msg_confirm_save */
extern uint8_t msg_confirm_load[27];  /* 6afd Digits patched at +1bh */
extern uint16_t confirm_load_slot_digits;  /* 6b18 Slot digits inside msg_confirm_load */
extern uint8_t msg_return_to_game[42];  /* 6b49 Press any key to return */
extern uint8_t msg_disk_write_error[147];  /* 6b73 Error writing to disk */
extern uint8_t msg_disk_full[185];  /* 6c06 Disk Full */
extern CharacterNameLine txt_character_name_line;  /* 6cbf String indices patched at +7,+8,+0ah */
extern LevelLine txt_level_line;  /* 6ccb Level patched at +10h */
extern uint8_t txt_steed_line[41];  /* 6cdf Text before the steed name */
extern ExperienceGoldLine txt_experience_gold_line;  /* 6d08 Experience and gold numbers patched */
#define arrow_tile_by_direction        ((uint8_t *)((uint8_t *)&txt_experience_gold_line + 0x2b))  /* Tiles f7,ff,fb,f3 showing a direction variable */
extern uint8_t health_level_y[5];  /* 6d37 pixel offset of the top head for health level/2 */
extern uint16_t health_column_pos[4];  /* 6d3c per portrait: low byte x, high byte y of the health column */
extern uint8_t class_to_portrait[4];  /* 6d44 class (+4a) -> hero/portrait slot: 0,3,1,2 */
extern ScreenXY damage_popup_positions[4];  /* 6d48 position of the damage number per hero */
extern uint8_t damage_popup_colours[16];  /* 6d58 colour by timer */
extern uint8_t song_stat_offsets[8];  /* 6d68 Song -> offset from char+10h: dex,str,defence,con,AC,none(ff),int,speed */
extern uint8_t song_icon_colours[8];  /* 6d70 colour map of the note icon per song */
extern uint8_t teleport_outline_cycle[8];  /* 6d78 Outline colours while teleport is armed */
extern uint8_t hidden_outline_cycle[8];  /* 6d80 Outline colours while hidden */
extern handler hero_command_table[6];  /* 6d88 Near handlers of pending command bits 0-5: push 3492, take 34ea, look 3612, open 3742, shut 3746, attack 392c */
extern uint8_t msg_door_will_not_budge[5];  /* 6d94 "The door will not budge" */
extern uint8_t msg_door_locked_with[13];  /* 6d99 "The door is locked with a.." + key name */
extern HitMessage msg_hits_for;  /* 6da6 <attacker> <verb> for <number> */
extern LuckMessage msg_luck_save;  /* 6dad <hero> does a luck-y dodge/ward/block/parry */
extern OutOfLuckMessage msg_out_of_luck;  /* 6db5 <hero>'s luck just ran out */
extern uint8_t msg_hero_takes_item[10];  /* 6dbe "<hero> takes .." + item */
extern uint8_t msg_hero_sees_nothing_there[5];  /* 6dc8 Used when take or look finds nothing */
extern uint8_t msg_hero_cannot_carry_more[5];  /* 6dcd */
extern uint8_t msg_hero_finds_treasure[4];  /* 6dd2 */
extern uint8_t msg_hero_finds_no_treasure[5];  /* 6dd6 */
extern uint8_t msg_hero_sees_actor[4];  /* 6ddb Byte 2 patched with "monsters" (43) or hero name token */
extern Offset quick_tile_offsets[3];  /* 6de0 buffer offsets 1014,1290,150c of the saved quick-item areas */
extern ScreenXY quick_item_pos[3];  /* 6de6 icons of the selected item, weapon and off-hand item */
extern uint16_t quick_item_fields[3];  /* 6df2 hero field offsets of the 3 quick items; [0] is computed as 36h+[+40] or ffff, others 3c,3d */
extern uint32_t powers_of_ten[8];  /* 6df8 1..10000000 */
extern uint8_t bit_masks_byte[8];  /* 6e18 1 shl n (bytes) */
extern uint16_t bit_masks_word[16];  /* 6e20 1 shl n (words) */
extern uint8_t boss_ranks[5];  /* 6e40 MonsterStats+06 per boss index */
extern uint8_t boss_positions[5];  /* 6e45 (x<<4)+y */
extern uint8_t boss_sprites[5];  /* 6e4a MonsterStats+07; index 1 = 26h needs a Mystic weapon */
extern MonsterFlags boss_flags[5];  /* 6e4f by boss index */
extern Item boss_drops[5];  /* 6e54 by boss index: 3 keys, ff none */
extern uint8_t boss_delays[5];  /* 6e59 Actor+0b */
extern uint8_t monster_hp_per_level[16];  /* 6e5e hp multiplier by level */
extern MonsterFlags spawn_flags_minor[8];  /* 6e6e random flags of reinforcements, cost 1 reserve point */
extern MonsterFlags spawn_flags_major[16];  /* 6e76 random flags of reinforcements */
extern MonsterFlags monster_flags_first[8];  /* 6e86 random flags of room monsters, cost 1 point */
extern MonsterFlags monster_flags_second[16];  /* 6e8e random flags of room monsters, cost 1 point */
extern uint8_t monster_upgrade_choice[16];  /* 6e9e offset into monster_upgrade_handlers, ff nothing */
extern handler monster_upgrade_handlers[3];  /* 6eae hp, level, speed */
extern Rune monster_buff_runes[4];  /* 6eb4 */
extern Rune monster_first_runes[16];  /* 6eb8 first 16 of 32 random choices (continues in monster_effect_runes) */
extern Rune monster_effect_runes[16];  /* 6ec8 random effect runes */
extern Rune monster_combo_spells[128];  /* 6ed8 8 prepared rune sequences of 16 runes, ff-padded */
extern Rune spell_scratch[16];  /* 6f58 Rune sequence being built by monsters and triggers */
extern uint8_t room_rotation_table[16];  /* 6f68 Next orientation bits (indexed by old>>5) for each sense, 8 bytes each */
extern uint8_t exit_side_fixed_coord[4];  /* 6f78 fixed coordinate of side N,E,S,W: 0,9,9,0 */
extern uint8_t exit_side_scan_order[10];  /* 6f7c 0,9,1,8,.. order in which border cells are tried */
extern uint8_t stat_display_layout[18];  /* 6f86 9 pairs: character field offset, text offset in 7ed6 */
extern uint8_t diagonal_start[19];  /* 6f98 index of the first cell of each isometric diagonal; +x gives the depth key */
extern Offset cell_screen_offsets[100];  /* 6fac buffer offset of each floor cell in drawing order */
extern uint8_t furniture_small_by_dungeon[112];  /* 7074 16 types (<15h) per dungeon */
extern uint8_t furniture_large_by_dungeon[112];  /* 70e4 16 types (>=15h) per dungeon */
extern uint8_t wilderness_scenery[16];  /* 7154 object types */
extern uint8_t corridor_furniture_by_dungeon[56];  /* 7164 8 types per dungeon */
extern NEAR_PTR(uint8_t) loot_class_lists[12];  /* 719c item category lists (ff ended) by ObjectFrame loot class - 1 */
extern uint8_t captain_loot_list[8];  /* 71f3 item categories */
extern uint8_t mage_loot_list[4];  /* 71fb item categories */
extern ItemCategoryRange item_category_ranges[13];  /* 71ff */
extern handler trigger_type_table[26];  /* 721a Near handlers of trigger types 0-19h */
extern uint8_t object_anim_frames[64];  /* 724e 16 frames per animated object type (base frame-2, or -4c) */
#define room_exit_shapes               ((uint8_t *)((uint8_t *)&object_anim_frames + 0x30))  /* map glyph - 1 for templates 0 and 1 by orientation bits */
extern uint8_t corridor_centre_cells[16];  /* 728e */
extern uint8_t corridor_exits[4];  /* 729e exit mask N,E,S,W, bits 7-2 positions, 1-0 door type */
extern uint8_t corridor_arm_cells[32];  /* 72a2 8 cells per side */
extern uint8_t corridor_edge_start[4];  /* 72c2 first exit cell per side */
extern uint16_t corridor_door_start[4];  /* 72c6 first door object per side (position, flip) */
extern uint8_t corridor_corner_cells[32];  /* 72ce 8 widening cells per side */
extern uint8_t transform_side_map[32];  /* 72ee [transform>>5][side] = template side, bit7 = reversed order */
extern Offset floor_item_image_offsets[55];  /* 730e big and small floor pictures by ItemType.icon, the next entry is the end */
extern uint16_t item_prices[179];  /* 737c Base price per item, FFFF not tradable */
extern HotArea inventory_hot_areas[9];  /* 74e2 Item grid, equip, drop, disk, exit, portraits 0-3 */
extern handler inventory_click_handlers[9];  /* 752a slots, equip, drop, disk, exit, hero 0-3 */
extern HotArea dungeon_hot_areas[18];  /* 753c Rectangles of the dungeon screen, same order as dungeon_click_handlers */
extern handler dungeon_click_handlers[18];  /* 75cc walk, map, inventory, retreat, off-hand, weapon, magic item, rally, hero 0-3, 5 behaviour toggles, special ability */
extern handler dungeon_key_handlers[10];  /* 75f0 Keyboard handlers: Enter gather, Esc flee, F5-F10 commands */
extern uint8_t entry_x_after_exit[4];  /* 7604 New x for exit side 0-3 (ff = keep) */
extern uint8_t entry_y_after_exit[4];  /* 7608 New y for exit side 0-3 (ff = keep) */
extern uint8_t door_back_directions[4];  /* 760c path_grid marks behind a door, by side 1 east and 2 south (8, 1) */
extern uint8_t door_other_side_xor[4];  /* 7610 per side N,E,S,W: XOR that turns the packed cell of a door into the cell seen from the neighbouring room (y 0<->8, x 0<->8) */
extern int8_t dir_cell_delta[4];  /* 7614 N,E,S,W: -10,+1,+10,-1 */
extern int8_t dir_packed_delta[8];  /* 7618 Packed position step for 8 directions (0-3 straight, 4-7 diagonal) */
extern int8_t dir_dx[8];  /* 7620 0 N,1 E,2 S,3 W,4 NE,5 SE,6 SW,7 NW: 0,1,0,-1,1,1,-1,-1 */
extern int8_t dir_dy[8];  /* 7628 pixel step y per 86c8 direction */
extern uint8_t screen_colour_table[16];  /* 7630 colours of the three lines under the statistics at 0ch-0eh; first entries logical to palette colour */
extern uint8_t action_anim_offsets[12];  /* 7640 Offsets from 7640 of ff-terminated frame lists for combat actions (0-7 attacks bash..slice, 8-11 dodge, ward, block, parry) */
extern uint8_t action_anim_frames[39];  /* 764c Frame deltas added to 14h+facing*5 */
extern Offset burst_frame_offsets[12];  /* 7674 Offset of each frame from 1d47:08d0 */
extern uint8_t burst_frame_heights[12];  /* 768c Rows of each frame */
extern uint16_t stationary_spell_heights[4];  /* 7698 offset above the cell, per frame */
extern uint16_t missile_half_step_x[16];  /* 76a0 x offset by direction*2 + half step */
extern uint16_t missile_half_step_y[16];  /* 76c0 y offset by direction*2 + half step */
extern uint16_t health_column_steps[3];  /* 76e0 offset steps between the 4 saved columns; code uses base 76de with index 6,4,2 (the read with index 0 is not used) */
extern uint8_t health_column_save[864];  /* 76e6 4 columns, 27 rows x 8 bytes (planes 3,2,1,0) */
extern uint8_t quick_tile_save[960];  /* 7a46 Background under the 3 quick item icons: 20 rows x 16 bytes each (two words of planes 3,2,1,0). In animated scenes (b47f): {animation id, script position} pairs of the active animations, ffff ends */
extern uint8_t sprite_file_name[13];  /* 7e06 digits patched: M00-M21 figure sprites (3c00h bytes = 40 frames 32x32x3 planes), M80-M87 per dungeon data to DS:5042 */
extern uint8_t path_fixture_pac[12];  /* 7e13 F0/F1 object graphics to 29f4:0, F2 dungeon specific parts */
extern uint8_t path_tiles_pac[16];  /* 7e1f diamond mask + 118 floor shapes to 1d47:1adc */
extern uint8_t path_tiles_extra_pac[16];  /* 7e2f 7 dungeon sets: 600h bytes shapes, then 200h bytes floor code table each */
extern char path_victory_pac[19];  /* 7e3f full screen picture */
extern uint8_t colour_stub_offsets[16];  /* 7e52 logical colour -> code offset from 1000:74e3 of the stub that ORs its planes */
extern uint8_t text_colour;  /* 7e62 Foreground colour of the character printer */
extern uint8_t text_background_colour;  /* 7e63 Background colour of the character printer */
extern uint8_t popup_text_buffer[4];  /* 7e64 digits, ff ended (first used as colour palette) */
extern char action_words[25];  /* 7e68 SHUT,OPEN,LOOK,TAKE,PUSH each ff terminated, 5 bytes apart */
extern NEAR_PTR(uint8_t) class_action_names[4];  /* 7e81 pointers by class: BERSERKER RAGE, CAST SPELL, BARDISH MELODY, HIDE IN SHADOW */
extern uint8_t text_known_songs[17];  /* 7ec3 Title text "Known Songs" */
extern StatisticsText txt_statistics;  /* 7ed6 Af Df Ac Str Int Spd Dex Con Lck and hits template */
extern uint8_t txt_cannot_use[16];  /* 7f7f " can't use that" */
extern uint8_t txt_held_item_line[16];  /* 7f8f Held item name template; byte 0 set to ff requests the "can't use that" message */
extern MapTownLine txt_map_town_name;  /* 7fb2 Column at +1, string index at +7 */
extern MapLevelLine txt_map_level;  /* 7fbc " - Level 0", digit at +9 */
extern uint8_t big_char_image[48];  /* 7fc8 scratch 8x8 glyph as 16 px 3-plane image */
extern PointerSaveUnder pointer_save_under;  /* 7ff8 Screen contents under the mouse pointer */
extern uint8_t world_disk_probe_name[13];  /* 807a PACS\A00.PAC */
extern uint8_t msg_insert_world_disk[57];  /* 8087 Please insert LEGEND WORLD disk */
extern uint8_t dungeon_disk_probe_name[13];  /* 80c0 SPIT\M00.PAC */
extern uint8_t msg_insert_dungeon_disk[59];  /* 80cd Please insert LEGEND DUNGEON disk */
extern uint8_t game_disk_probe_name[12];  /* 8108 PACS\F0.PAC */
extern uint8_t msg_insert_game_disk[56];  /* 8114 Please insert LEGEND GAME disk */
extern uint8_t sound_driver_file_name[13];  /* 814c PACS\S00.BIN */
extern uint8_t music_file_name[13];  /* 8159 PACS\R42.PAC, digits patched at +6 */
extern DriverSound sound_effect_map[16];  /* 8166 indexed by SoundEffect; id 10h would read the first byte of song_tune_map */
extern DriverTune song_tune_map[8];  /* 8176 indexed by Song */
extern uint8_t palette_dac[24];  /* 817e 16 RGB entries for INT 10h AX=1012 (video type 7/8) */
extern uint8_t vga_palette_high[24];  /* 8196 colours 8-15, loaded to DAC 10h-17h for type 7 */
extern uint8_t palette_ega[17];  /* 81ae EGA palette registers for INT 10h AX=1002 */
extern handler spell_effect_handlers[12];  /* 81c0 Damage,Healing,Dispell,Speed,Paralyze,Antimage,Thrall,Make Weapon,Teleport,Regeneration,Disrupt,Vivify */
extern handler item_power_handlers[9];  /* 81d8 item type 30h, param&1f: 0 hide(8475) 1 rage(847a) 2 full heal(847f) 3 nothing(8499) 4 full heal(8496) 5 Luck and max +1(849a) 6,7 nothing(84a0,84a1) 8 Luck and max +3(84a2) */
extern uint8_t rune_reagent_masks[16];  /* 81ea Reagent bit mask per rune (bit n=reagent n): 80 40 01 08 02 10 20 06 04 60 44 88 C0 38 32 94 */
extern uint8_t reagent_need_counts[8];  /* 81fa Units of each reagent for the spell last counted */
extern uint8_t txt_limit_of_99[21];  /* 8202 Message 'Limit of 99 Mixed' */
extern uint8_t txt_ingredients_low[19];  /* 8217 Message 'Ingredients Low' */
extern uint8_t txt_listing_of_spell[24];  /* 822a 'Listing of Spell n' */
extern uint8_t txt_listing_spell_digit;  /* 8242 Patched digit */
extern uint8_t txt_listing_runes_column;  /* 8246 cursor column patched so that the rune glyphs are centred */
extern uint8_t txt_ingredients[22];  /* 8249 'Ingredients' */
extern uint8_t txt_mixing_hero_name[7];  /* 825f Name line of mixing screen, byte +7 patched with 18h+2*hero */
extern uint8_t txt_mixing_hero_name_word;  /* 8266 first name word of the hero, patched (18h+2*hero) */
extern uint8_t txt_chart_rune_name[1];  /* 8268 Chart rune name template {x,y,rune} patched */
extern uint8_t txt_chart_rune_column;  /* 8269 patched cursor column */
extern uint8_t txt_chart_rune_row;  /* 826a patched cursor row */
extern Rune txt_chart_rune_word;  /* 826d patched rune (= word number) */
extern IconButton spell_list_button_icons[3];  /* 826f bottom to top: button 2, 1, 0 of the spell list */
extern HotArea mixing_regions[12];  /* 8275 mouse rectangles of the mixing screen */
extern uint16_t mixing_click_handlers[12];  /* 82d5 shape rune, effect rune, exit, store, reset, spell list, add reagent, take back first/middle/last, mix, recipe chart */
extern HotArea spell_list_regions[5];  /* 82ed whole panel, rows, 3 buttons */
extern uint16_t spell_list_handlers[4];  /* 8315 select/swap, show recipe, mix another, delete */
extern uint16_t mix_spell_length;  /* 831d Runes in the spell being mixed */
extern uint8_t mix_reagent_count;  /* 831f Reagents in the bowl -1 (FF none, max 2) */
extern Reagent mix_reagent_ids[3];  /* 8320 reagents in the bowl */
extern uint8_t txt_mixing_spell_number[10];  /* 8323 'Spell n' template */
extern uint8_t txt_mixing_spell_digits[2];  /* 832d patched spell number 1-10 */
extern uint8_t txt_mixing_spell_runes[4];  /* 832f colour codes fe 0f fd 00; the text runs on into current_spell_runes (font characters 0-0f are the rune signs), ended by its ff */
extern Rune current_spell_runes[16];  /* 8333 rune list being mixed or executed, FF padded */
extern Offset idle_frame_offsets[3];  /* 8344 Sprite offsets of idle frames 1-3 in 29f4 */
extern uint8_t idle_frame_heights[3];  /* 834a 6,8,11 */
extern NEAR_PTR(uint8_t) idle_anim_scripts[8];  /* 834d idle frame scripts, 0 blank, FF end */
extern uint16_t mixing_sprite_sizes[12];  /* 838e Width words / height of figure parts */
extern Offset mixing_sprite_offsets[12];  /* 83a6 Offsets of figure parts in 29f4 */
extern NEAR_PTR(uint8_t) mix_anim_scripts[5];  /* 83be pose scripts by mix_anim_id, FF end */
extern uint8_t mixing_body_groups[16];  /* 83fd 4 groups of 4 part numbers */
extern uint8_t mixing_arm_groups[44];  /* 840d 11 groups of 4 part numbers */
extern MixingPart mixing_body_parts[11];  /* 8439 */
extern MixingPart mixing_arm_parts[21];  /* 845a */
extern Offset flask_frame_offsets[12];  /* 8499 3 variants x 4 frames */
extern uint8_t flask_positions[6];  /* 84b1 {x,y} per variant */
extern uint8_t flask_heights[3];  /* 84b7 Heights per variant */
extern NEAR_PTR(Rune) item_spell_ptrs[32];  /* 84ba built-in rune programs of items indexed by ItemSpell, FF ended */
extern uint8_t direction_nibble_table[12];  /* 8596 Result table of direction_to_target */
extern uint8_t effect_start_frame[16];  /* 85a2 first animation frame per effect kind (colour nibble, frame nibble) */
extern char path_spelbits_pac[18];  /* 85b2 PACS\SPELBITS.PAC */
extern uint8_t txt_spells_in_use[21];  /* 85d5 'Spells In Use' */
extern uint8_t mixing_palette_vga[48];  /* 85ea 16 RGB DAC triples */
extern uint8_t mixing_palette_ega[17];  /* 861a EGA palette registers */
extern uint8_t tilesets_sewer[4];  /* 8630 1 level */
extern uint8_t tilesets_king[12];  /* 8634 3 levels */
extern uint8_t tilesets_unshrine[8];  /* 8640 2 levels */
extern uint8_t tilesets_moonhenge[8];  /* 8648 2 levels */
extern uint8_t tilesets_dark_tower[20];  /* 8650 5 levels */
extern uint8_t tilesets_fagranc[32];  /* 8664 8 levels */
extern uint8_t tilesets_guild_cellar[8];  /* 8684 2 levels */
extern DungeonEntry dungeon_entry_table[7];  /* 868c Entry level, room and cell per dungeon */
extern int8_t stair_level_delta[4];  /* 86a8 -1,1,1,-1 by exit side */
extern uint8_t days_in_month[12];  /* 86ac 1f 1c 1f 1e 1f 1e 1f 1f 1e 1f 1e 1f */
extern uint8_t reagent_quantities[4];  /* 86b8 0,1,10,100 */
extern uint16_t loot_price_tiers;  /* 86bc ascending price limits by story chapter */
extern uint16_t shop_price_caps[15];  /* 86be Highest base price stocked per quest stage: 75,125,250,250,500,750,1000,1000,1500,1750,2000,2500,3000,3000,3000 */
extern HotArea town_regions[13];  /* 86dc mouse rectangles of the town screen */
extern uint16_t town_click_handlers[13];  /* 8744 3 portraits, split gold, inventory, pool gold, leave, item strip, cancel, page up, page down, menu line, mix */
extern uint16_t town_menu_handlers[16];  /* 875e Jump table by town_page_type */
extern TownCommand menu_line_command_sets[96];  /* 877e 6 bytes per scene: commands of the 6 clickable text lines */
extern TownCommand menu_line_commands[6];  /* 87e4 Commands of the 6 clickable text lines of the current page */
extern uint8_t vga_overland_palette[48];  /* 87ea 16 RGB DAC triples */
extern int8_t grid_step_x[8];  /* 881a N NE E SE S SW W NW */
extern int8_t grid_step_y[8];  /* 8822 */
extern int8_t grid_step_index[8];  /* 882a y*16+x delta per direction */
extern SiteByte keep_sites[4];  /* 8832 Delmortis, Eb's Pass, Boot Hill, Hightower */
extern SiteByte keep_aid_priority[32];  /* 8836 8 sites per keep in order of priority, SITE_LIST_END ends; The King first */
extern uint16_t donation_costs[3];  /* 8856 100, 1000, 10000 gold */
extern uint16_t donation_men[3];  /* 885c 5, 50, 500 men */
extern uint8_t horse_prices[4];  /* 8862 0, 10, 50, 100 gold */
extern uint8_t msg_under_siege[5];  /* 8866 <site> is under siege */
extern uint8_t msg_approaching[3];  /* 886b You are approaching <site> */
extern uint8_t msg_men_reach[6];  /* 886e The men of <keep> reach <site> */
extern uint8_t msg_site_status[7];  /* 8874 hover line: site name - defence state */
extern Word status_line_site;  /* 887b */
extern uint8_t status_line_dash;  /* 887c 66h = the word printed as dash, ffh ends the line */
extern Word status_line_word1;  /* 887d */
extern Word status_line_word2;  /* 887e */
extern uint8_t msg_date[7];  /* 8880 weekday, the day suffix of month year */
extern Word date_line_weekday;  /* 8887 */
extern uint8_t date_line_day;  /* 888a */
extern Word date_line_suffix;  /* 888d */
extern Word date_line_month;  /* 888f */
extern uint16_t date_line_year;  /* 8891 */
extern uint8_t msg_repels_attack[6];  /* 8894 <site> smashes the Evil attack (word 26) */
extern uint8_t msg_site_falls[6];  /* 889a <site> falls to Enemy attack */
extern uint8_t msg_destroys_hordes[6];  /* 88a0 <site> destroys the Evil hoardes */
extern uint8_t msg_men_repulsed[6];  /* 88a6 The men of <keep> are repulsed */
extern uint8_t msg_liberated[4];  /* 88ac <site> is liberated */
extern uint8_t msg_reinforced[4];  /* 88b0 <site> is reinforced */
extern uint8_t msg_midnight_evil[39];  /* 88b4 Midnight and new Evil walks the land */
extern uint8_t txt_centered_word_a[1];  /* 88db template: position, colour, word (used by print_centred_word) */
extern uint8_t centred_word_column;  /* 88dc */
extern uint8_t centred_word_row;  /* 88dd */
extern uint8_t centred_word_colour;  /* 88df */
extern Word centred_word_index;  /* 88e2 */
extern uint8_t fmt_centred_item_word[1];  /* 88e4 same with f9 prefix for item dictionary */
extern uint8_t centred_item_word_column;  /* 88e5 */
extern uint8_t centred_item_word_row;  /* 88e6 */
extern uint8_t centred_item_word_colour;  /* 88e8 */
extern uint8_t centred_item_word_index;  /* 88ec */
extern uint8_t fmt_equipped_item[4];  /* 88ee template patched with two item name words */
extern uint8_t equipped_item_text_code;  /* 88f2 f9h item word follows; without an item the slot byte is stored here */
extern uint8_t equipped_item_word1;  /* 88f3 */
extern uint8_t equipped_item_word2_code;  /* 88f4 */
extern uint8_t equipped_item_word2;  /* 88f5 */
extern uint8_t fmt_character_name[7];  /* 88f7 template patched with name words 18+2n, 19+2n */
extern Word hero_name_word1;  /* 88fe 18h+2*hero */
extern Word hero_name_word2;  /* 88ff 19h+2*hero */
extern uint8_t str_gold_label[14];  /* 8901 Gold: */
extern uint16_t town_intro_handlers[7];  /* 890f draw_location_menu handlers of scenes 0..6 */
extern uint8_t txt_king_no_permit[84];  /* 891d */
extern uint8_t txt_king_unbidden[73];  /* 8971 */
extern uint8_t txt_king_insane_visit[92];  /* 89ba */
extern uint8_t txt_king_fool[109];  /* 8a16 */
extern uint8_t txt_king_has_permit[68];  /* 8a83 King page with permit */
extern uint8_t txt_king_gives_key[129];  /* 8ac7 */
extern char txt_king_guards;  /* 8b48 Control text */
extern uint8_t txt_ancient_ask[52];  /* 8bc0 */
extern uint8_t txt_ancient_wants_staff[127];  /* 8bf4 */
extern uint8_t txt_ancient_thanks[131];  /* 8c73 */
extern uint8_t txt_fagranc_gate[61];  /* 8cf6 */
extern char txt_gates_locked;  /* 8d33 Control text */
extern char txt_gate_opened;  /* 8d52 Control text */
extern uint8_t txt_dark_tower_voice[64];  /* 8dc6 */
extern char txt_dark_tower_question;  /* 8e06 Control text */
extern uint8_t answer_dark_tower[8];  /* 8e1c 'kilijan' */
extern uint8_t txt_moonhenge_stones[86];  /* 8e24 */
extern char txt_moonhenge_question;  /* 8e7a Control text */
extern uint8_t answer_moonhenge[16];  /* 8eb7 FF 'zendites' 0 'druid' 0 */
extern char txt_unshrine_portents;  /* 8ec7 Control text */
extern uint8_t unshrine_direction_texts[4];  /* 8f15 Offsets from this table to the texts North, East, South, West */
extern uint8_t txt_unshrine_riddles[90];  /* 8f33 */
extern char txt_riddle_1;  /* 8f8d Control text */
extern char txt_riddle_2;  /* 8fdb Control text */
extern char txt_riddle_3;  /* 902a Control text */
extern uint8_t answer_unshrine_first[12];  /* 907d 'tetrahagael' */
extern uint8_t answer_unshrine_second[11];  /* 9089 'skalet rha' */
extern uint8_t answer_unshrine_third[7];  /* 9094 'mystic' */
extern uint8_t unshrine_corner_nodes[4];  /* 909b 70 (north) f8 (east) 7f (south) 06 (west), x<<4 or y */
extern uint8_t txt_unshrine_manifests[38];  /* 909f */
extern uint8_t txt_keep_menu[6];  /* 90c5 +6 patched with the garrison word */
extern int16_t keep_menu_garrison;  /* 90cb Number shown in txt_keep_menu */
extern uint8_t txt_keep_give_crystal[18];  /* 9107 */
extern char txt_crystal_given;  /* 9119 Control text */
extern char txt_last_crystal;  /* 9183 Control text */
extern char txt_horse_menu;  /* 91f4 Control text */
extern char txt_horse_offer;  /* 924d Control text */
extern uint8_t horse_offer_price;  /* 9253 Low byte of the price in txt_horse_offer */
extern char txt_donate_menu;  /* 92a4 Control text */
extern NEAR_PTR(uint8_t) scene_menu_texts[7];  /* 9321 texts of scenes 9..0f (Guild..Enemy Banner) */
extern char txt_hide_success;  /* 94a3 Control text */
extern char txt_hide_failed;  /* 9502 Control text */
extern char txt_army_destroyed;  /* 9563 Control text */
extern char txt_army_moves_on;  /* 95bb Control text */
extern char txt_horses_eaten;  /* 9604 Control text */
extern uint8_t txt_enter_sewer[12];  /* 9630 */
extern uint8_t txt_ratmen_in_sewers[78];  /* 963c Balenhalm greeting at stage 6 */
extern uint8_t txt_you_may_visit[18];  /* 968a */
extern uint8_t txt_numbered_line[2];  /* 969c Menu line template {row, digit} patched for lists */
extern uint8_t numbered_line_row;  /* 969e Row in txt_numbered_line */
extern uint8_t numbered_line_digit;  /* 969f Digit character in txt_numbered_line */
extern char txt_no_runes_on_item;  /* 96a2 Control text */
extern char txt_runes_on_item;  /* 96d5 Control text */
extern char txt_present_item;  /* 9709 Control text */
extern char txt_all_runes_known;  /* 972e Control text */
extern char txt_choose_rune;  /* 9753 Control text */
extern char txt_rune_offer;  /* 9769 Control text */
extern uint8_t rune_offer_glyph;  /* 9770 Rune sign in txt_rune_offer */
extern char txt_rune_price;  /* 9772 Control text */
extern uint16_t rune_offer_price;  /* 9778 Number shown in txt_rune_price */
extern uint16_t rune_prices[16];  /* 97a3 500,2000,1000,1500,1000,1000,2000,1500,1500,3000,1500,3000,4000,8000,15000,20000 */
extern NEAR_PTR(uint8_t) rune_description_texts[16];  /* 97c3 Descriptions printed by the Ancient */
extern char txt_reagent_offer;  /* 9a39 Control text */
extern uint8_t reagent_offer_price;  /* 9a42 Low byte of the number in txt_reagent_offer */
extern char txt_prayer_luck;  /* 9a96 Control text */
extern uint16_t prayer_new_luck;  /* 9aaa Number shown in txt_prayer_luck */
extern char txt_prayer_menu;  /* 9ade Control text */
extern char txt_prayer_no_luck;  /* 9b53 Control text */
extern char txt_prayer_maximum;  /* 9b99 Control text */
extern uint8_t prayer_tries[3];  /* 9bd1 1,4,16 */
extern uint16_t prayer_costs[3];  /* 9bd4 25,100,400 */
extern char txt_sell_offer;  /* 9bda Control text */
extern uint16_t sell_offer_price;  /* 9be4 Number shown in txt_sell_offer */
extern char txt_no_trade;  /* 9c2c Control text */
extern char txt_what_selling;  /* 9c51 Control text */
extern char txt_buy_arms;  /* 9c76 Control text */
extern char txt_buy_items;  /* 9c96 Control text */
extern uint8_t txt_item_price[10];  /* 9cb7 template: price field with "Gold" */
extern uint16_t txt_item_price_value;  /* 9cc1 patched price (low word of the 32-bit number) */
extern uint8_t txt_item_price_blank[15];  /* 9ccb blanks the price field */
extern NEAR_PTR(uint8_t) barkeep_joke_texts[8];  /* 9cda Jokes when no news */
extern char txt_all_songs_known;  /* 9ede Control text */
extern char txt_barkeep_offer;  /* 9f03 Control text */
extern char txt_barkeep;  /* 9f4e Control text */
extern char txt_barkeep_rips_off;  /* 9f5d Control text */
extern char txt_barkeep_colleague;  /* 9f6f Control text */
extern NEAR_PTR(uint8_t) barkeep_rumour_texts[14];  /* 9fb1 Quest hints by stage 0-13 */
extern char txt_minstrel_elsewhere;  /* a44c Control text */
extern char txt_song_list;  /* a490 Control text */
extern char txt_song_line_2;  /* a4b5 Control text */
extern char txt_song_offer;  /* a4bb Control text */
extern char txt_training_offer;  /* a4fd Control text */
extern uint16_t training_price_high;  /* a509 High word of the number in txt_training_offer */
extern uint16_t training_price_low;  /* a50b Low word of the number in txt_training_offer */
extern char txt_training_not_yet;  /* a569 Control text */
extern uint16_t training_missing_high;  /* a571 High word of the number in txt_training_not_yet */
extern uint16_t training_missing_low;  /* a573 Low word of the number in txt_training_not_yet */
extern char txt_reclothe;  /* a5bd Control text */
extern char txt_level_gained;  /* a5f0 Control text */
extern char txt_rename;  /* a623 Control text */
extern TextField field_common_name;  /* a653 Typed common name (11 characters) */
extern char txt_rename_rest;  /* a662 Control text */
extern TextField field_rest_of_name;  /* a677 Typed rest of the name (up to 14) */
extern char txt_rename_from;  /* a68b Control text */
extern TextField field_home_place;  /* a698 Typed home place (up to 12) */
extern char txt_incorrect;  /* a6a8 Control text */
extern char txt_escape_to_quit;  /* a6be Control text */
extern char txt_answer_field;  /* a6d4 Colours, then field_answer */
extern TextField field_answer;  /* a6d8 Typed riddle answer (14 characters) */
#define text_input_buffer              ((char *)((uint8_t *)&field_answer + 3))  /* Typed riddle answer */
extern uint8_t train_attribute_pick[8];  /* a6ea 0,1,2,3,4,5,0,5 -> base attribute byte [+11h+2*n] */
extern uint8_t train_attribute_words[8];  /* a6f2 Word numbers: armour class, strength, intelligence, speed, dexterity, constitution */
extern uint32_t level_exp_table[29];  /* a6fa Experience/8 needed at level n */
extern uint8_t scancode_to_char[60];  /* a76e FF ignore,0 caps,1 backspace,2 escape,0Dh enter */
extern uint8_t txt_kingdom_fallen[246];  /* a7ee box size bytes then text */
extern uint8_t day_suffix_index[31];  /* a8e4 0 st 1 nd 2 rd 3 th per 0-based day */
extern uint8_t village_shop_pairs[16];  /* a903 2 shop ids per village instance, stored swapped */
extern uint8_t town_shop_sets[16];  /* a913 4 shop ids per town instance, each word swapped */
extern uint8_t site_type[24];  /* a923 low nibble scene type (6 keep 7 town 8 village, 0..5 specials), high nibble instance number */
extern uint16_t garrison_cap[9];  /* a93b Men restored after a crystal is given, by page type: 1000 King, 127 city, 31 town */
extern ScreenXY site_marker_xy[19];  /* a94d Marker position of sites 0..12h; y is 3 too large */
extern uint8_t anim_active_bits[4];  /* a999 32 scene animation flags, byte = (id^1f)>>3 */
extern SceneByte loaded_town_pages[5];  /* a99d Scenes loaded in save_block_segment, 2ee0h bytes each: 0 = the site itself, 1-4 its shops */
extern char name_scene_pac[13];  /* a9a2 PACS A00.PAC, digits patched at +6 (offset of 00) */
extern char name_abordpc_pac[17];  /* a9af */
extern char name_uinv_pac[14];  /* a9c0 */
extern uint8_t army_monster_sets[32];  /* a9ce 4 monster graphic set numbers per Evil army slot 0..7; monster level also rises with the slot */
extern char name_world_pac[15];  /* a9ee */
extern ScanCode town_scancodes[16];  /* a9fd Keys of the town screens */
extern TownCommand town_key_commands[16];  /* aa0d Command of each key */
extern char path_rooms_pac[14];  /* aa1d ROOMS R00.PAC, digits patched at +7 */
extern uint8_t overland_frame_colours[4];  /* aa2c colour map passed to the frame drawer */
extern uint8_t scene_colour_map[6];  /* aa30 working copy of the current 6-byte colour map */
extern FAR_PTR(void) command_icon_ptrs[4];  /* aa36 16x16 icons: 29f4:9858 9918 98b8 and 34bf:ad66 */
extern uint8_t txt_error_loading[116];  /* aa46 box size bytes then text */
extern uint8_t txt_version[54];  /* aaba Version 1.02 USA / Mar. 18 1992 */
extern uint8_t portrait_frame_corner[126];  /* aaf0 21 rows of 1 word, 3 planes: upper left quarter of a portrait frame */
extern uint8_t portrait_frame_end[30];  /* ab6e Ornament above and (flipped) below the row of portraits */
extern uint8_t portrait_frame_joint[42];  /* ab8c Ornament between two portraits */
extern uint8_t item_slot_corner[72];  /* abb6 12 rows, upper left quarter of an item slot */
extern uint8_t button_slot_corner[72];  /* abfe Same for the four command icons */
extern uint16_t inventory_button_images[192];  /* ac46 4 images 16x16, 3 planes: button n uses colour map inventory_button_colours[n^3] */
extern uint8_t border_top_left_image[180];  /* adc6 Frame of the inventory screen */
extern uint8_t border_top_image[84];  /* ae7a */
extern uint8_t border_top_right_image[252];  /* aece 3 words x 14 rows */
extern uint8_t border_bottom_left_image[192];  /* afca 2 words x 16 rows; drawn with SI left by the piece before it */
extern uint8_t border_bottom_image[84];  /* b08a */
extern uint8_t border_bottom_right_image[252];  /* b0de */
extern uint8_t border_left_image[66];  /* b1da 11 rows */
extern uint8_t window_corner_image[42];  /* b21c 7 rows of 1 word, 3 planes */
extern uint8_t window_edge_h_images[336];  /* b246 8 pieces of 2ah bytes, 16x7 */
extern uint8_t window_edge_v_images[768];  /* b396 8 pieces of 60h bytes, 16x16 */
extern ColourMap monster_colour_maps[208];  /* b696 by MonsterStats.colour_map */
extern ColourMap burst_colour_maps[16];  /* bb76 by the high nibble of EffectFlash.frame */
extern ColourMap stationary_spell_colour_maps[16];  /* bbd6 by effect rune - 4 */
extern ColourMap missile_colour_maps[16];  /* bc36 by effect rune - 4 */
extern ColourMap colour_maps[112];  /* bc96 6 logical colours each, for source colours 2-7; map 0 also marks the selected rune button */
extern ColourMap window_palette;  /* bf36 default colours of draw_ornate_window (= colour map 70h) */
extern ColourMap mixing_panel_colour_map;  /* bf3c colours of the piece at the bottom right of the mixing screen */
extern ColourMap large_rune_colour_map;  /* bf42 colours of the large rune in the mixing screen */
#define inventory_button_colours       ((uint8_t *)((uint8_t *)&large_rune_colour_map + 4))
extern uint8_t hud_tile_colours_normal[6];  /* bf4a */
extern uint8_t hud_tile_colours_lit[6];  /* bf50 */
extern uint8_t slab_colours_normal[4];  /* bf56 reads 6 bytes, overlaps the next map */
extern uint8_t slab_colours_lit[4];  /* bf5a reads 6 bytes, overlaps the next map */
extern uint8_t action_text_colours_normal[4];  /* bf5e CGA uses +2 */
extern uint8_t action_text_colours_lit[2];  /* bf62 */
extern uint8_t font8x8[1024];  /* bf64 128 chars of 8 bytes, 1 bit/pixel; 00-0f are the 16 rune signs, 10-1f line drawing */
extern uint8_t font8x8_two_plane[2048];  /* c364 128 chars of 16 bytes (plane0,plane1 per row); 60-7a are symbols */

/* ---- segment 4176 */
extern uint16_t far loaded_magic_low;  /* 0000 2e1f in a valid save game (start of the back buffer, load area) */
extern uint16_t far loaded_magic_high;  /* 0002 4c3d in a valid save game */
extern uint16_t far back_buffer_plane_1;  /* 1f40 second of the 4 planes of 1f40h bytes; in post_map_message only the plane size 1f40h (PLANE_BYTES) added to an offset */
extern uint8_t far pointer_none;  /* 348f address 34bf:ffff: the "no pointer" value ffff as shown by the decompiler */
extern uint16_t far back_buffer_plane2;  /* 3e80 4000 words; the number 3e80h is also the word count of the whole buffer (60a5) */
extern uint8_t far video_convert_table;  /* 7d00 conversion tables behind the four planes: Tandy colour remap b[256], or CGA word tables of planes 1 and 0 */

/* ---- segment 4a56 */
extern uint8_t far hero_sprites[0xf000];  /* 0000 4 banks of 3c00h bytes, 40 frames 32x32 3 planes */
extern uint8_t far portrait_x[4];  /* f000 */
extern uint8_t far portrait_y[4];  /* f004 */

/* ---- segment 5957 */
extern uint8_t far iret_stub[7139];  /* 0000 an IRET for interrupt 80h, then bytes nothing refers to */

#endif
