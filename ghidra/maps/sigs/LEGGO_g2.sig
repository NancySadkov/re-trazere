F	255e
r	void
v	unique:100000ad:25ba	crtc_port	-	
v	unique:100000ce:2573	old_countdown	-	
v	AL:2623	pixel	-	
v	AX:2618	pixel_ptr	-	
v	BH:25a2	page_offset_high	byte	
v	SS:255d	stack_segment	-	
v	unique:100000af:2505	new_x	-	
v	unique:100000b9:2538	new_y	-	
v	unique:100000c1:2542	old_x_or_y	-	
v	unique:100000b1:253d	new_x_tandy	-	
v	unique:100000bb:25d6	new_y_ega	-	
v	unique:100000c3:25e0	old_x_ega	-	
v	unique:100000b3:25db	new_x_ega	-	
v	unique:100000bd:260a	mcga_y	-	
v	unique:100000b5:2613	pointer_x_now	word	
v	unique:100000bf:250a	drawn_x	word	
v	unique:100000b7:2500	y_value	word	drawn or current y of the pointer
v	unique:100000c5:2511	drawn_y	word	
v	unique:100000c7:2549	drawn_y_value	word	
v	unique:100000c9:25e7	drawn_y_ega	word	
F	2634
r	HotAreaHit	DX:index:sw,SF:none:bool
p	int	DX	last_index
p	HotArea*	SI	areas	tested from the last to the first
v	SF+DX:2663	hit	-	
v	unique:1000000c:2639	x	-	
v	unique:1000000e:2634	y	-	
v	SI:2648	area	-	
F	2664
r	HeroRecord*	DI
F	2679
r	HeroRecord*	DI
p	byte	AL	hero_index	only bits 0-1 are used
F	268b
r	void
v	unique:00015700:26ef	popup_dst	-	
v	CX:26a3	count	-	
v	DI:26e7	popup	-	
F	26f4
r	void
p	HeroRecord*	DI	hero
F	2708
r	void
v	BP:278e	slot_ptr	-	
v	unique:00012400:2736	program_slot	-	
v	unique:00013000:2720	flash_src	-	
v	unique:00013000:274f	missile_src	-	
v	unique:00014b00:2736	id_dst	-	
v	unique:1000002d:2756	half_step_bits	-	
v	AL:2724	draw_id	-	
v	AX:276b	missile_entry	-	
v	AX:276f	new_entry	-	
v	AX:2718	flash_count	-	
v	AH:2754	motion	-	
v	CX:272c	count	-	
v	BX:2776	zero	word	
v	SI:270f	flash	-	
v	SI:2733	continuous	-	
v	SI:2748	missile	-	
v	DI:2720	flash_entry	-	
v	unique:00015700:2771	missile_dst	-	
F	27a5
r	DrawEntry*	DI
p	byte	AH	draw_id
p	byte	BH	zero	always 0
p	Actor*	SI	actor
p	DrawEntry*	DI	entry	next free entry (in ES = DS)
v	unique:00015700:27c6	entry_dst	-	
v	unique:00017000:27a5	cell_x	-	
v	AX:27b1	new_entry	-	
F	27cc
r	bool	ZF
p	HeroRecord*	DI	hero
v	SF+ZF+DH:2822	item_search	-	
v	unique:100000a2:287e	new_state	-	
v	AL:28ef	random_or_x	-	
v	AX:27e7	row_offset	-	
v	DX:27ef	exit_tile	-	
v	BL:27cc	side_facing	-	
v	ZF:28bd	unreached_flag	-	
F	28ff
r	void
p	Cell	CX	exit_cell
v	unique:00013000:2918	slot_ptr	-	
v	SI:2910	slot_ptr2	-	
v	ZF+DH:294d	path	-	
v	AL:2931	random	-	
v	CX:2915	count	-	
v	DL:291d	monsters_alive	-	
v	BX:28fe	stats_node	-	
F	297a
r	NearestHero	AL:hero_index:b,SF:none:bool
p	Monster*	DI	monster
v	SF+AL:29d7	nearest_hero	-	
v	BH+BL+DH+DL:2995	separation	-	
v	AL:2979	stale_al	-	
v	AL:2989	nearest_rev	-	
v	AH:29a6	hero_rev	-	
v	BP:2983	best_distance	-	
v	SI:2986	hero	-	
F	29ad
r	bool	SF
p	Actor*	DI	actor
v	SF+AH+SI:29af	nearest	-	
v	AX:29d2	goal	-	
v	SF:29d5	none	-	
F	29d8
r	NearestMonster	SI:monster:Monster*,AH:distance:b,SF:none:bool
p	Cell	CX	own_cell
v	SF+AH+SI:2a0f	nearest	-	
v	BX:29db	slot_ptr	-	
v	BH+BL+DH+DL:29f4	to_monster	-	
v	unique:00017100:29df	candidate	-	
v	AL:2a07	count	-	
v	AH:29de	best_distance	-	
v	DL:29f4	distance	-	
v	BP:29d7	best	-	
F	2a10
r	CellDistance	DL:distance:b,DH:signs:b,BL:columns:b,BH:rows:b
p	Cell	CX	from
p	Cell	BX	to
v	BH+BL+DH+DL:2a28	separation	-	
v	BL:2a1d	columns	-	
v	BH:2a12	rows	-	
v	CF:2a12	sign_bits	-	
F	2a29
r	void
v	AX:2a39	frame_and_song	-	
v	CX:2a5c	count	-	
v	DX:2a5a	gain	-	
v	BX:2a6b	new_hp	-	
F	2a9f
r	void
v	CX:2aad	count	-	
F	2ac4
r	void
v	SI:2ad2	slot_ptr	-	
v	SF+AL:2b9f	nearest_hero	-	
v	unique:00009a00:2bd4	prey_ptr	-	
v	AL:2b07	random	-	
v	AL:2be1	random_or_prey	-	
v	AX:2b0e	die	-	
v	AX:2be7	goal	-	
v	CX:2ac9	count	-	
v	DL:2b13	skips	-	
v	BX:2b1c	monster_stats	MonsterStats*	
v	DI:2bb8	prey_hero	-	
v	SF:2b7e	no_enemy	-	
e	2b28	ONE_IN_32_MASK
F	2c0a
r	void
p	Monster*	DI	monster
v	SF+AH+SI:2c6f	nearest	-	
v	SF+DL:2d27	aim_direction	-	
v	AL:2c38	spell_choice	-	
v	AL:2cd8	random	-	
v	AL:2d15	rune	-	
v	AX:2d4c	roll	-	
v	DL:2c09	stale_direction	-	
v	DX:2d34	direction_pair	-	
v	DH:2d37	spell_facing	-	
v	BX:2c16	rune_index	-	
v	SI:2d0c	rune_dst	-	
e	2cdb	FIRST_RUNE_MASK
e	2cf8	FIRST_RUNE_MASK
F	2d79
r	void
p	Cell	AX	target
p	byte	BL	axis_order	whatever the caller left there
p	Monster*	DI	monster
v	BX+SI+DH:2d80	flood	-	
v	unique:00013000:2d8e	cell_src	-	
v	unique:00013500:2d8e	new_cell	-	
v	unique:10000056:2d83	actor_index	-	
v	AL:2d8f	new_x	-	
v	AL:2dd4	old_occupancy	-	
v	DX:2dca	old_cell_index	-	
v	BL:2d9d	new_cell_index	-	
v	SI:2d80	wave	-	
F	2dec
r	void
v	ZF+BX+DX:2e7c	exit	-	
v	SF+DI:2e84	new_monster	-	
v	unique:00009a00:2f12	level_ptr	-	
v	AL:2e27	random	-	
v	AX:2f01	die	-	
v	DX:2e15	reserve	-	
v	BL:2ea2	entry_facing	-	
e	2f0b	ONE_IN_32_MASK
e	2e71	RESERVE_WAITING
F	2f1e
r	void
p	Actor*	DI	actor
v	ZF+DH:3029	path	-	
v	BL+SF+SI+DL:325e	occupant	-	
v	AX:304f	step_direction	-	
v	AX:322f	cell_index	-	
v	CX:3088	next_cell	-	
v	DL:2f9f	step_facing	-	
v	BP:3096	doors_left	-	
v	SI:308c	door	-	
v	ZF:2ffd	left_room	-	
v	unique:00009a00:2f29	field_ptr	-	
v	unique:00009a00:32b5	action_ptr	-	
v	unique:00009a00:32c1	target_ptr	-	
v	unique:00017000:2f6e	old_action	-	
v	unique:00017000:3021	old_flags	-	
v	unique:00017100:3373	monster_stats	-	
v	AL:301c	value	-	
v	AL:320d	occupancy	-	
v	AL:333a	value2	-	
v	unique:00009a00:32bc	delay_ptr	-	
v	unique:00017000:311f	flags_before	-	
v	unique:00009a00:3294	prey_ptr	-	
e	324a	SFX_PRESSURE_PLATE
e	3196	OCC_BLOCKED
e	319e	OCC_EXIT
e	312d	OCC_EXIT
F	3332
r	void
p	Actor*	DI	actor
v	ZF+DH:3342	path	-	
v	unique:00009a00:3376	prey_ptr	-	
v	unique:00017100:334e	own_cell	-	
v	unique:00017100:3373	stats	-	
v	AL:3332	random	-	
v	AX:3352	row_offset	-	
e	3383	NEW_PREY_CHANCE_MASK
F	338f
r	void
p	Facing	AL	wanted_facing
p	Actor*	DI	actor
# BL: occupancy code of the cell, valid only when SF is set (used at 85dd); 0-16h when the monster slot was free
v	AH:339a	turn	-	
F	33b6
r	CellActor	DL:index:b,SI:actor:Actor*,SF:none:bool,BL:occupancy:OccupancyCode
p	Cell	CX	cell
v	BL+SF+SI+DL:33ee	occupant	-	
v	BL+SF+SI+DL:33f2	occupant2	-	
v	BX:33cd	actor_index	-	
v	SI:33b5	actor	-	
v	BL:33e1	occupancy	-	
v	BX:33d9	figure_offset	-	
e	33c8	OCC_ACTOR
F	33f3
r	void
p	HeroRecord*	DI	hero
v	DX:3416	new_orders	-	
v	BP:342d	category	-	
v	DI:635c	active_hero	-	
v	unique:1000008b:6360	saved_segment	-	
v	AX:345c	handler_result	word	
v	AH:3462	command_result	-	
v	CX:3408	bit	-	
v	CX:3413	command	-	
v	DX:3402	orders	-	
F	3492
r	CommandResult	AH
p	HeroRecord*	DI	hero
v	CF+BX+CX:349e	ahead	-	
v	unique:00009a00:34d0	gfx_ptr	-	
v	unique:00017000:3492	facing	-	
v	unique:00017000:34ab	occupancy	-	
v	AL:34c6	gfx	-	
v	AX:34a5	offset	-	
F	34ea
r	CommandResult	AH
p	HeroRecord*	DI	hero
v	SF+ZF+DH:35d8	item_search	-	
v	CF+BX+CX:3513	ahead	-	
v	ZF+BX+SI:3508	pile	-	
v	unique:00009a00:3592	gold_ptr	-	
v	unique:00017000:352d	occupancy	-	
v	unique:00017000:353f	fixture_gfx	-	
v	AL:355d	pickup	-	
v	AL:358a	random	-	
v	AX:351d	cell_index	-	
v	AX:3585	roll	-	
v	AX:3590	gold	-	
v	AH:351f	index_high	byte	
v	CL:352b	ahead_xy	-	
v	DX:35e8	next_gold_cell	-	
v	DX:35df	value	-	
v	SI:3543	other_cell_index	-	
e	358d	GOLD_RANDOM_MASK
e	3535	OCC_FIXTURE_END
F	35fe
r	CommandResult	AH
p	byte*	SI	message	first byte is replaced by the hero's name word
F	360d
r	CommandResult	AH
v	AH:3610	result	-	
F	3612
r	CommandResult	AH
p	HeroRecord*	DI	hero
v	AH:3671	result	-	
v	CF+BX+CX:3612	ahead	-	
v	ZF+BX+SI:36a1	pile	-	
v	unique:00017000:36d2	fixture_gfx	-	
v	AX:3617	cell_index	-	
v	AH:3619	index_high	byte	
v	CL:36bc	ahead_xy	-	
v	CL:36e4	look_xy	-	
v	BL:36a9	occupancy	-	
v	BX:3633	plaque_gfx	-	
v	SI:3648	inscription	-	
v	SI:36d6	other_cell_index	-	
v	AH:36b2	index_high2	byte	
e	3625	OCC_FIXTURE_END
e	36c8	OCC_FIXTURE_END
F	3742
r	CommandResult	AH
p	HeroRecord*	DI	hero
v	AH:3750	result	-	
v	CF+BX+CX:38de	ahead	-	
v	BP+BX+AL:37e6	door_lock	-	
v	unique:00009a00:3872	gfx_ptr	-	
v	unique:00009a00:391e	fixture_ptr	-	
v	unique:00017000:3758	facing	-	
v	unique:00017000:38eb	occupancy	-	
v	AL:3772	target_xy	-	
v	AX:38e5	offset	-	
v	CL:3765	own_xy	-	
v	CL:377a	door_value	-	
v	BX:37f2	inventory_index	-	
v	BP:3785	doors_left	-	
v	SI:3818	message	-	
v	CF:379c	door_facing	-	
v	unique:00009a00:3921	fixture_next_ptr	-	
F	3746
r	CommandResult	AH
p	HeroRecord*	DI	hero
v	AH:3750	result	-	
v	CF+BX+CX:38de	ahead	-	
v	unique:00009a00:391e	fixture_ptr	-	
v	unique:00017000:3758	facing	-	
v	unique:00017000:38eb	occupancy	-	
v	AL:3772	target_xy	-	
v	AX:38e5	offset	-	
v	CL:3765	own_xy	-	
v	CL:377a	door_value	-	
v	BP:3785	doors_left	-	
v	SI:3753	door	-	
v	CF:379c	door_facing	-	
v	unique:00009a00:3921	fixture_next_ptr	-	
F	38de
r	CommandResult	AH
p	byte	DL	open_or_shut	40h open, 20h shut: property bit of the fixture
p	HeroRecord*	DI	hero
v	CF+BX+CX:38de	ahead	-	
v	unique:00009a00:391e	fixture_ptr	-	
v	unique:00017000:38eb	occupancy	-	
v	AL:391e	gfx_step	-	
v	AX:38e5	offset	-	
v	unique:00009a00:3921	fixture_next_ptr	-	
F	392c
r	CommandResult	AH
p	HeroRecord*	DI	hero
v	SF:392c	no_enemy	-	
F	3937
r	void
p	Item	CH	item
p	uint	BP	offset	where the name starts in message
p	byte*	SI	message
v	AX+CX+BX:396e	word_text	-	
v	CL:3975	value	char	
v	DX:3939	article_length	-	
v	BX:3941	type_offset	-	
v	BP:39ab	end	-	
v	unique:00017000:39ae	second_word	-	
F	39c5
r	CellAhead	CX:cell:Cell,BX:facing:w,CF:inside:bool
p	Actor*	DI	actor
v	CF+BX+CX:39dc	ahead	-	
v	unique:00017000:39c5	facing	-	
F	39dd
r	ScanCode	AL
p	TextWindow*	SI	window
v	unique:10000010:39ec	button_state	-	
v	AL:39e3	key	-	
F	39f5
r	WindowInput	AL:key:ScanCode,AH:zero:CommandResult
p	TextWindow*	SI	window
v	AH+AL:39f8	input	-	
F	39fa
r	CommandResult	AH
p	TextWindow*	SI	window
p	HeroRecord*	DI	hero
v	unique:1000000e:3a0e	button_state	-	
F	3a02
r	WindowInput	AL:key:ScanCode,AH:zero:CommandResult
p	TextWindow*	SI	window
v	AH+AL:3a16	input	-	
v	unique:1000000e:3a0e	button_state	-	
F	3a17
r	void
p	TextWindow*	SI	window
v	DI:3a16	unused_position	-	
F	3a6b
r	ScanCode	AL
v	unique:10000013:3a7f	key	-	
v	unique:10000015:3a6b	button_state	-	
v	unique:10000016:3a77	click_state	-	
F	3a8c
r	ScanCode	AL
v	unique:10000009:3a92	key	-	
F	3a9d
r	DoorLock	AL:key_item:Item,BX:lock:LockedDoor*,BP:template_door:TemplateObject*
p	RoomObject*	SI	door
v	BP+BX+AL:3af0	door_lock	-	
v	BP+BX+AL:3ac1	door_lock2	-	
v	SF+AL+BX:3ab5	adjoining	-	
v	unique:00017100:3acf	entry_room_word	-	
v	unique:00017100:3ad5	entry_room_word2	-	
v	AL:3aca	key_minus_1	-	
v	AH:3a9c	stale_ah	-	
v	BX:3acc	lock	-	
v	BP:3a9c	stale_bp	-	
F	3aca
r	LockSearch	AL:key_item:Item,BX:lock:LockedDoor*
p	byte	CL	level_code	dungeon<<4 or level
p	byte	CH	room
p	byte	AH	cell_xy
v	BX+AL:3af0	lock_search	-	
v	unique:00017100:3acf	entry_room_word	-	
v	unique:00017100:3ad5	entry_room_word2	-	
v	AL:3aca	key_minus_1	-	
v	BX:3acc	lock	-	
F	3af1
r	void
p	byte	BL	cell_xy
p	byte	CL	spell_range	only for spell triggers
p	Rune	CH	spell_effect	only for spell triggers
p	Actor*	DI	actor	who stepped on the cell
v	SF+DL:40f2	aim_direction	-	
v	BL+SF+SI+DL:4177	occupant	-	
v	BX+AL:3bab	lock_search	-	
v	ZF+SI:3b0a	trigger_search	-	
v	SI+BX+AL+DH+DL+CX:4259	aim	-	
v	SF+BP+SI+DH+DL+BX+AX:3f92	map_bit	-	
v	ZF+BX:3ceb	template_object	-	
v	ZF+BX:3d02	live_object	-	
v	unique:00013000:41d9	template_src	-	
v	unique:00014a00:40bd	rune_out	-	
v	unique:00015700:40a6	rune_in	-	
v	unique:00015700:41d9	tile_out	-	
v	unique:00017000:40bb	rune	-	
v	AL:3f26	occupancy	-	
v	AL:4067	value	-	
v	AL:41fe	value2	-	
v	AX:3f80	row_big_endian	word	
v	CL:3d39	col	-	
v	CX:3ee5	dest_cell	-	
v	CX:4036	value_word	-	
v	CX:41d6	count	-	
v	CX:41ed	cell_word	-	
v	CH:3d33	row	-	
v	CH:405c	template_high	-	
v	DL:3d51	tile	-	
v	DX:3f80	levels	word	
v	DH:3d24	target_room	-	
v	BL:3b1b	trigger_type	-	
v	BX:3b63	template_obj	-	
v	BX:3b84	live_obj	-	
v	BP:3f70	row_offset	-	
v	BP:415b	index	-	
v	SI:3ed0	moved_actor	-	
v	SI:3f70	level_map	-	
v	SI:41d9	template_row	-	
v	DI:409d	scratch_ptr	-	
v	DI:40b5	scratch_dst	-	
v	DI:41d3	tile_dst	-	
v	ZF:3f60	teleported	-	
v	unique:00012300:40bd	rune_src	-	
v	unique:00013000:3e74	platform_src	-	
v	unique:00015700:3e74	platform_out	-	
v	unique:00017100:410b	type_and_cell	word	
v	unique:00009a00:3cf3	gfx_ptr	-	
v	unique:00009a00:3d0a	gfx_other_ptr	-	
v	unique:00009a00:3d0e	gfx_other_ptr2	-	second object picture, mirrored too
e	2795	NO_MONSTER
e	2927	NO_MONSTER
e	296d	NO_MONSTER
e	29e1	NO_MONSTER
e	2ada	NO_MONSTER
e	3146	NO_MONSTER
e	33e7	NO_MONSTER
e	4598	NO_MONSTER
e	467e	NO_MONSTER
e	4995	NO_MONSTER
e	4c41	NO_MONSTER
e	4dfd	NO_MONSTER
e	4e20	NO_MONSTER
e	4e6a	NO_MONSTER
e	4faa	NO_MONSTER
e	4fdb	NO_MONSTER
e	500b	NO_MONSTER
e	5063	NO_MONSTER
e	50ec	NO_MONSTER
e	512e	NO_MONSTER
e	5183	NO_MONSTER
e	5159	NO_MONSTER
e	515e	NO_MONSTER
e	2cc7	CELL_NONE
e	2d2c	CELL_NONE
e	2d7d	CELL_NONE
e	40f8	CELL_NONE
e	49cb	CELL_NONE
e	4cbe	CELL_NONE
e	4f8b	CELL_NONE
e	508d	CELL_NONE
e	531d	CELL_NONE
e	2560	SEG_STACK_DATA
e	2581	VIDEO_PLANAR_FIRST
e	260e	SCREEN_WIDTH
e	277d	HERO_COUNT
e	2a5c	HERO_COUNT
e	2aad	HERO_COUNT
e	4632	HERO_COUNT
e	4643	HERO_COUNT
e	497d	HERO_COUNT
e	4bb6	HERO_COUNT
e	52f6	HERO_COUNT
e	535e	HERO_COUNT
e	278b	MONSTER_SLOTS
e	2915	MONSTER_SLOTS
e	2922	MONSTER_SLOTS
e	2ac9	MONSTER_SLOTS
e	498b	MONSTER_SLOTS
e	4bc4	MONSTER_SLOTS
e	4e62	MONSTER_SLOTS
e	4f98	MONSTER_SLOTS
e	4fc9	MONSTER_SLOTS
e	4ffd	MONSTER_SLOTS
e	505b	MONSTER_SLOTS
e	50e0	MONSTER_SLOTS
e	5154	MONSTER_SLOTS
e	271e	OBJ_EFFECT_FLASH
e	2738	OBJ_STATIONARY_SPELL
e	274d	OBJ_MISSILE
e	2778	OBJ_ACTOR
e	27d5	ROOM_LAST
e	27db	ROOM_LAST
e	4d1f	ROOM_LAST
e	4d24	ROOM_LAST
e	27e5	ROOM_SIZE
e	30ff	ROOM_SIZE
e	322d	ROOM_SIZE
e	3350	ROOM_SIZE
e	34a3	ROOM_SIZE
e	351b	ROOM_SIZE
e	3615	ROOM_SIZE
e	36ae	ROOM_SIZE
e	38e3	ROOM_SIZE
e	39d4	ROOM_SIZE
e	39d9	ROOM_SIZE
e	3d3b	ROOM_SIZE
e	3dd7	ROOM_SIZE
e	3dfb	ROOM_SIZE
e	3ee7	ROOM_SIZE
e	3f1a	ROOM_SIZE
e	41af	ROOM_SIZE
e	4215	ROOM_SIZE
e	429e	ROOM_SIZE
e	4a40	ROOM_SIZE
e	4b26	ROOM_SIZE
e	4b4b	ROOM_SIZE
e	4d4e	ROOM_SIZE
e	4d56	ROOM_SIZE
e	27f3	TILE_FIRST_FLOOR
e	29c8	TILE_FIRST_FLOOR
e	3309	TILE_FIRST_FLOOR
e	3358	TILE_FIRST_FLOOR
e	42a6	TILE_FIRST_FLOOR
e	4859	TILE_FIRST_FLOOR
e	4b82	TILE_FIRST_FLOOR
e	28dc	TILE_LEVEL_EXIT
e	3107	TILE_LEVEL_EXIT
e	4d85	TILE_LEVEL_EXIT
e	281c	QUEST_ITEM_KEY_FIRST
e	281e	QUEST_ITEM_END
e	2859	FLOOR_RECORD_HEADER
e	292c	MONSTERS_ALL_FOLLOW
e	2938	CELL_COORD_BITS
e	293c	CELL_ABSENT_BITS
e	295d	RESERVE_PER_LOST_MONSTER
e	50f9	RESERVE_PER_LOST_PLAIN
e	5103	RESERVE_PER_LOST_RANKED
e	2a48	SONG_MASK
e	2a4b	SONG_HEALING_RATE
e	2acc	ACTOR_FIRST_MONSTER
e	2f56	ACTOR_FIRST_MONSTER
e	2fb2	ACTOR_FIRST_MONSTER
e	2fed	ACTOR_FIRST_MONSTER
e	3034	ACTOR_FIRST_MONSTER
e	30a1	ACTOR_FIRST_MONSTER
e	30e9	ACTOR_FIRST_MONSTER
e	31d0	ACTOR_FIRST_MONSTER
e	3276	ACTOR_FIRST_MONSTER
e	326b	ACTOR_FIRST_MONSTER
e	327d	ACTOR_FIRST_MONSTER
e	329a	ACTOR_FIRST_MONSTER
e	3313	ACTOR_FIRST_MONSTER
e	3347	ACTOR_FIRST_MONSTER
e	33d2	ACTOR_FIRST_MONSTER
e	372f	ACTOR_FIRST_MONSTER
e	42ee	ACTOR_FIRST_MONSTER
e	4333	ACTOR_FIRST_MONSTER
e	4338	ACTOR_FIRST_MONSTER
e	4441	ACTOR_FIRST_MONSTER
e	44a2	ACTOR_FIRST_MONSTER
e	44b5	ACTOR_FIRST_MONSTER
e	458a	ACTOR_FIRST_MONSTER
e	45b1	ACTOR_FIRST_MONSTER
e	46b0	ACTOR_FIRST_MONSTER
e	470b	ACTOR_FIRST_MONSTER
e	474e	ACTOR_FIRST_MONSTER
e	45b6	ACTOR_INDEX_END
e	2b0a	MONSTER_CAST_LEVEL
e	2b30	BLINK_DELAY
e	2b6d	NEW_PREY_MIN
e	2bcd	LOSE_HIDDEN_PREY_MIN
e	2be4	RANDOM_CELL_MASK
e	2be7	RANDOM_CELL_BASE
e	2c0a	CAST_DELAY_LIMIT
e	2d05	PREFIX_DISPELL_MIN
e	2cab	COMBO_SPELL_CHOICES
e	2d41	POSE_ACTION_FIRST
e	2f9c	POSE_ACTION_FIRST
e	2d74	MONSTER_SPELL_DELAY
e	2db1	EFFECT_KIND_TELEPORT
e	3f39	EFFECT_KIND_TELEPORT
e	4875	EFFECT_DEATH_PUFF
e	2e16	RESERVE_SPENT
e	2e1d	RESERVE_WAITING_BYTE
e	2e2a	RESERVE_ROLL_MASK
e	2eab	CELL_MIDDLE
e	51a5	CELL_MIDDLE
e	2faa	ATTACK_ACTIONS
e	2fbf	SPEED_BASE
e	30e4	GFX_LOCKED_DOOR
e	34cc	GFX_LOCKED_DOOR
e	37d7	GFX_LOCKED_DOOR
e	3b6d	GFX_LOCKED_DOOR
e	3b91	GFX_LOCKED_DOOR
e	3bca	GFX_LOCKED_DOOR
e	3bf6	GFX_LOCKED_DOOR
e	4a2d	GFX_LOCKED_DOOR
e	3b98	GFX_LOCKED_DELTA
e	3bd4	GFX_LOCKED_DELTA
e	3b9c	GFX_LOCKED_DELTA
e	3c03	GFX_LOCKED_DELTA
e	3830	GFX_LOCKED_DELTA
e	3834	GFX_LOCKED_DELTA
e	3872	GFX_LOCKED_DELTA
e	316a	SFX_DOOR_BIAS
e	38cd	SFX_DOOR_BIAS
e	34db	SFX_BUTTON
e	34df	SFX_LEVER
e	3924	SFX_CONTAINER
e	3858	SFX_UNLOCK_BIAS
e	34d9	GFX_BUTTON
e	34c8	GFX_LEVER
e	363b	GFX_LEVER
e	3636	GFX_PLAQUE
e	3242	TILE_TOGGLE
e	4b89	TILE_TOGGLE
e	3246	TILE_TOGGLE_END
e	4b8e	TILE_TOGGLE_END
e	350d	FRAME_CAN_OPEN
e	3742	FRAME_CAN_OPEN
e	3917	FRAME_CAN_OPEN
e	3746	FRAME_CAN_SHUT
e	37de	FRAME_CAN_SHUT
e	38a3	FRAME_CAN_SHUT
e	5220	FRAME_LOOT_MASK
e	3572	ITEM_GOLD
e	35c6	ITEM_GOLD
e	35d4	ITEM_GOLD
e	485e	ITEM_GOLD
e	46a0	ITEM_GOLD
e	3568	TAKE_DELAY
e	35ed	TAKE_NEXT_GOLD_DELAY
e	3851	UNLOCK_DELAY
e	3603	HERO_NAME_WORD
e	3739	HERO_NAME_WORD
e	46c4	HERO_NAME_WORD
e	4729	HERO_NAME_WORD
e	3728	WORD_MONSTERS
e	46bb	WORD_MONSTER
e	46d1	WORD_BLASTS
e	46e0	WORD_FIRST_BLOW
e	477a	WORD_FIRST_DODGE
e	3954	WORD_SOME
e	395d	WORD_A
e	3991	MSG_GLUE_CHAR
e	39a0	TXT_ITEM_WORD
e	39b5	TXT_ITEM_WORD
e	39c0	TXT_END
e	3a39	WINDOW_TEXT_DY
e	3ae3	KEY_UNOPENABLE
e	3aec	KEY_ITEM_BASE_MINUS_1
e	3b1e	TRIGGER_TYPE_COUNT
e	3b06	RANDOM_ROOM_BITS
e	4221	OCC_FIXTURE
e	4226	FIXTURES_MAX
e	3d53	TILE_VOID
e	3d5d	TILE_VOID
e	3de1	TILE_VOID
e	3e3a	TILE_VOID
e	3e53	TILE_VOID
e	41b7	TILE_VOID
e	3d58	TILE_VOID_OPEN
e	41bf	TILE_VOID_OPEN
e	42ba	DEFENCE_ACTION_FIRST
e	4316	GUARD_DELAY_MAX
e	4349	COLOUR_GROUP_MYSTIC_ONLY
e	435c	MYSTIC_FIRST
e	4363	MYSTIC_END
e	4381	ROLL_LIMIT
e	4391	ROLL_LIMIT
e	43e2	HIT_GOOD
e	43e9	HIT_VERY_GOOD
e	43f0	HIT_BEST
e	44d3	MONSTER_WEAPON
e	44c5	MONSTER_STAT_BASE
e	44c8	MONSTER_STAT_BASE
e	4518	STAT_BONUS_BASE
e	4541	WEAPON_ITEM_FIRST
e	479a	POPUP_FRAMES
e	4806	GAME_OVER_FRAMES
e	47c7	CORPSE_FIRST
e	48be	POPUP_LIMIT
e	48c4	POPUP_MAX
e	4909	MESSAGE_FRAMES
e	490f	MESSAGE_ROW_HEIGHT
e	4941	MESSAGE_ROW_HEIGHT
e	4944	MESSAGE_RING_ROWS
e	491d	MESSAGE_RING_LAST
e	492d	MESSAGE_RING_LAST
e	4935	MESSAGE_RING_ROWS
e	4950	MESSAGE_PANEL_ROW
e	4966	SEG_BACK_BUFFER
e	4a91	PATH_STEPS_MAX
e	4cba	MONSTER_GROUP_WAVES
e	4dc2	LOOT_TIER_MAX
e	4e09	BATTLE_CAPTAIN_LEVELS
e	4e2c	BATTLE_MAGE_LEVELS
e	4e0d	BATTLE_LEADER_HP
e	4e30	BATTLE_LEADER_HP
e	4eaf	LEVEL_WEAK_MONSTERS
e	4ebe	LEVEL_RANK1_A
e	4ec3	LEVEL_RANK1_B
e	4f10	BOSS_HP
e	5043	UPGRADE_HP
e	5046	UPGRADE_HP
e	504e	UPGRADE_LEVEL_HP
e	5051	UPGRADE_LEVEL_HP
e	5056	UPGRADE_SPEED
e	50a4	MONSTER_SPEED_BASE
e	50ae	HP_FACTOR_LEVEL_25
e	50b5	HP_FACTOR_LEVEL_16
e	50c2	MONSTER_HP_BASE
e	50db	FOLLOWER_FIRST_DELAY
e	51b9	FOLLOWER_DELAY_STEP
e	527c	CATEGORY_FIRST_SCROLL
e	5280	CATEGORY_FIRST_ITEM_9D
e	5284	CATEGORY_FIRST_BAG
e	529a	RARE_ITEM_CHANCE
e	5389	HERO_ENTER_DELAY_STEP
e	4796	DAMAGE_POPUPS
e	488a	DAMAGE_POPUPS
e	489c	DAMAGE_POPUPS
e	479a	DAMAGE_POPUP_TIMERS
e	4892	DAMAGE_POPUP_TIMERS
e	4896	DAMAGE_POPUP_TIMERS
e	3db5	DIRECTION_VARIABLES
e	3e25	DIRECTION_VARIABLES
e	3e89	DIRECTION_VARIABLES
e	3e9f	DIRECTION_VARIABLES
e	4a62	DOOR_BACK_DIRECTIONS
e	4af9	PATH_CELL_TAKEN
e	4b10	PATH_CELL_TAKEN
e	30ca	GFX_DOORWAY_FLIPPED
e	3795	GFX_DOORWAY_FLIPPED
e	2756	MISSILE_LOW_DIRECTION_BITS
e	275b	MISSILE_LOW_DIRECTION_BITS
e	28a2	BATTLE_MAP_WRAP
e	28ae	BATTLE_MAP_WRAP
e	269a	PLAYING_SONG_UNKNOWN
e	35d6	ITEM_GOLD_BAG_END
e	3a55	WINDOW_TEXT_COLOUR
e	47cc	CELL_ABSENT_BITS
e	4834	TILE_STAINABLE_END
e	4830	TILE_STAINABLE
e	3909	SEG_OBJECT_GFX
e	51fe	SEG_OBJECT_GFX
e	4146	SEG_BACK_BUFFER
e	4b69	SEG_TILES
e	4ba5	ROOM_CELL_COUNT
e	3e71	ROOM_CELL_WORDS
e	41d6	ROOM_CELL_WORDS
e	49ef	ROOM_CELL_WORDS
e	3887	OBJ_PER_TEMPLATE
e	3c6b	OBJ_PER_TEMPLATE
e	4275	OBJ_PER_TEMPLATE
e	4c0d	GFX_ONE_CELL
e	4911	MESSAGE_ROWS_FULL
e	4952	SCREEN_ROW_BYTES
e	4960	MESSAGE_LAST_COLUMN
e	4f6c	BOSS_FRAME
e	50b0	HP_FACTOR_LEVEL
e	50b7	HP_TABLE_LEVELS
e	3996	ASCII_N
e	3975	ASCII_LOWER_CASE
e	453c	WEAPON_ITEM_END
e	4eda	MONSTER_SPRITE_FILES
e	3e0c	DIRECTION_VARIABLES
e	3e58	OCC_BLOCKED
e	3c50	ROOM_SIZE
e	3cbc	ROOM_SIZE
e	3cd1	OCC_ACTOR
e	41b9	OCC_BLOCKED
F	3b2e
r	TriggerSearch	SI:trigger:RoomTrigger*,ZF:found:bool
p	byte	DL	level_code	dungeon<<4 or level
p	byte	DH	room
p	byte	BL	cell_xy
v	ZF+SI:3af0	trigger_search	-	
v	unique:00017100:3b37	entry_room_word	-	
v	unique:000a3200:3b33	end_bit	-	
v	SI:3b2e	trigger	-	
v	ZF:3b33	found	-	
F	3d1c
r	void
p	byte	CL	cell_xy
p	byte	DL	tile
p	byte	DH	room
p	RoomTrigger*	SI	trigger
v	AL:3d3f	cell_index	-	
v	AL:3d6d	occupancy	-	
v	CL:3d39	col	-	
v	CX:3d30	cell_word	-	
v	CH:3d33	row	-	
v	DL:3d51	new_tile	-	
v	DX:3d21	room_and_tile	-	
v	DH:3d24	target_room	-	
v	BX:3d41	template_tile	-	
F	3ec3
r	bool	ZF
p	byte	AL	dest_xy
p	byte	CL	source_xy
v	BL+SF+SI+DL:3ed0	occupant	-	
v	AL:3eeb	dest_index	-	
v	AL:3f26	occupancy	-	
v	AX:3f1c	source_index	-	
v	CX:3ece	source_cell	-	
v	CX:3ee5	dest_cell	-	
v	CX:3ec5	cell_word	-	
v	SI:3ed0	actor	-	
v	ZF:3ed0	not_moved_flag	-	
v	ZF:4281	moved	-	
F	3fa0
r	LevelMapBit	AX:row_bits:w,BX:mask_offset:w,DL:target_level:b,DH:own_level:b,SI:level_map:w,BP:row_offset:w,SF:no_map:bool
p	RoomTrigger*	SI	trigger
v	SF+BP+SI+DH+DL+BX+AX:3fe5	map_bit	-	
v	SF+BP+SI+DH+DL+BX+AX:4281	map_bit2	-	
v	unique:00017000:3fa0	level_code	-	
v	unique:00017100:3fb4	big_endian_word	word	
v	BL:3fb8	offset_high	-	
v	BP:3f9f	stale_bp	word	
v	unique:00017100:3fd1	row_big_endian	word	
F	412e
r	void
v	CF:413a	load_failed	-	
F	4205
r	FixtureAim	CX:cell:Cell,DL:direction:b,DH:effect:Rune,AL:range:b,BX:fixture_offset:w,SI:program:Rune*
p	byte	CL	range
p	Rune	CH	effect
p	RoomTrigger*	SI	trigger
v	SI+BX+AL+DH+DL+CX:4281	aim	-	
v	SI+BX+AL+DH+DL+CX:4252	aim2	-	
v	unique:10000005:4252	packed_result	-	
v	unique:1000003c:4212	cell_pair	-	
v	CL:4246	missile_direction	byte	
v	DX:4212	cell_word	-	
v	#7dfd451512f:4252	packed_low	-	low word of packed_result
F	4208
r	FixtureAim	CX:cell:Cell,DL:direction:b,DH:effect:Rune,AL:range:b,BX:fixture_offset:w,SI:program:Rune*
p	byte	CL	range
p	Rune	CH	effect
p	byte	DL	cell_xy
v	SI+BX+AL+DH+DL+CX:4281	aim	-	
v	SI+BX+AL+DH+DL+CX:4252	aim2	-	
v	unique:10000005:4252	packed_result	-	
v	unique:1000003c:4212	cell_pair	-	
v	CL:4246	missile_direction	byte	
v	DX:4212	cell_word	-	
v	SI:4207	stale_si	word	
v	#7dfd451512f:4252	packed_low	-	low word of packed_result
F	426b
r	TemplateSearch	BX:object:TemplateObject*,ZF:found:bool
p	byte	AL	cell_xy
p	byte	BH	room
v	ZF+BX:4281	template_object	-	
v	CX:4275	count	-	
v	BX:4271	object	-	
v	ZF:427c	found	-	
F	4282
r	ObjectSearch	BX:object:RoomObject*,ZF:found:bool
p	byte	AL	cell_xy
v	ZF+BX:4281	door_search	-	
v	ZF+BX:429b	live_object2	-	
v	CX:4291	count	-	
v	ZF:428d	found	-	
F	4287
r	ObjectSearch	BX:object:RoomObject*,ZF:found:bool
p	byte	AL	cell_xy
v	ZF+BX:4281	live_object	-	
v	ZF+BX:429b	live_object2	-	
v	CX:4291	count	-	
v	ZF:428d	found	-	
F	429c
r	void
p	byte	DL	target_index
p	byte	DH	attacker_index
p	HeroRecord*	SI	target
p	HeroRecord*	DI	attacker
v	AX:42a0	row_offset	-	
v	AL:42ad	random	-	
e	42cf	SFX_MELEE_HIT
F	42db
r	void
p	byte	AL	action_minus_1
p	HeroRecord*	DI	figure
F	42e9
r	void
p	byte	DH	attacker_index
p	HeroRecord*	SI	target
p	HeroRecord*	DI	attacker
F	4303
r	void
p	HeroRecord*	DI	attacker
p	HeroRecord*	SI	target
v	unique:00017000:4305	target_action	-	
v	AL:4303	not_guarding	-	
v	AL:431c	random	-	
F	432b
v	DL:43c9	quality_or_level	-	export: Ghidra does not keep a name for this value
r	void
p	HeroRecord*	DI	attacker
p	HeroRecord*	SI	defender
p	byte	DH	attacker_index
p	byte	DL	defender_index
v	AL:43ae	strength_bonus	-	
v	AX:436d	attack_roll	-	
v	AX:4375	defence_roll	-	
v	AX:43b3	total	-	
v	CX:437b	margin	-	
v	CX:4384	quality	-	
v	BL:43c7	armour_part	-	
v	AX:43d7	damage	-	
v	BP:436a	scratch	CombatScratch*	
F	43fb
r	CombatScratch*	BP
p	HeroRecord*	DI	attacker
p	HeroRecord*	SI	defender
p	byte	DH	attacker_index
p	byte	DL	defender_index
v	DH+DL+CH+CL+BH+BL+AH+AL:440d	combat_stats	-	
v	AL:4418	dexterity_bonus	-	
F	444e
r	void
p	HeroRecord*	DI	attacker
p	byte	AL	attacker_index
p	CombatScratch*	BP	combat
v	AL:4472	dexterity_bonus	-	
v	AL:4486	strength_bonus	-	
v	DX:448d	score	-	
v	DH+DL+CH+CL+BH+BL+AH+AL:444e	stats	-	
F	44af
r	CombatStats	AL:to_hit:b,AH:parry:b,BL:damage_die:b,BH:flat_damage:b,CL:strength:b,CH:dexterity:b,DL:level_term:b,DH:armour:b
p	HeroRecord*	DI	figure
p	byte	AL	figure_index
v	DH+DL+CH+CL+BH+BL+AH+AL:44d8	combat_stats	-	
v	DH+DL+CH+CL+BH+BL+AH+AL:4515	combat_stats2	-	
v	AH+AL+BH+BL:44d9	weapon	-	
v	CL:4502	strength	-	
v	CH:4504	dexterity	-	
v	DL:44dc	level_term	-	
v	#7df0d934205:44d8	hit_parry_die	-	to_hit, parry and damage die of a monster
v	#17df80d7051e:44d8	die_and_flat	-	damage die and flat damage of a monster
F	4516
r	byte	AL
p	byte	AH	stat
v	AL:4521	bonus	-	
F	4524
r	byte	DL
p	HeroRecord*	DI	hero
v	DL:452d	term	-	
F	4530
r	WeaponLookup	BL:die:b,BH:flat:b,AL:to_hit:b,AH:parry:b
p	uint	BX	zero	always 0
p	HeroRecord*	DI	hero
v	AH+AL+BH+BL:4561	weapon	-	
v	unique:00017100:454c	die_and_flat	-	
v	AX:4530	to_hit_and_parry	word	
v	DX:4532	die_and_flat_out	-	
v	BL:4534	slot	-	
v	BX:4541	weapon_index	-	
v	BH:4534	zero_high	byte	
F	4562
r	void
v	unique:00009a00:45a5	hp_owner	-	
v	unique:00009a00:45e3	experience_ptr	-	
v	unique:00017000:46d5	attacker_action	-	
v	unique:00017000:473b	luck	-	
v	unique:00017100:45a0	victim_stats	-	
v	AL:4754	random	-	
v	AX:462d	value	-	
v	AX:4759	value2	-	
v	AH:4729	byte_value	-	
v	CL:4763	new_luck	-	
v	CX:45e1	experience	-	
v	DL:465a	share	byte	
v	DL:474e	luck_limit	-	
v	DX:465c	hero_experience	-	
v	BX:46ff	hero_block	HeroBlock*	
v	BX:4791	count_or_offset	-	
v	DI:45de	reward_hero	-	
v	DI:46d1	figure	-	
v	CF:45a5	survives	-	
v	unique:00009a00:4610	experience_ptr2	-	
v	unique:00009a00:47a0	hp_ptr	-	
v	BX:4587	index_or_value	-	
v	DI:462f	party_hero	HeroRecord*	
v	unique:00009a00:465e	hero_experience_ptr	-	
v	DI:4646	rewarded_hero	HeroRecord*	
e	46ef	SFX_HERO_HURT
F	47b9
r	void
p	byte	AL	hero_index
p	HeroRecord*	DI	hero
v	AL:483f	occupancy	-	
v	BL:4828	cell_index	-	
v	BX:47f6	hero_rev	-	
v	SI:47f3	candidate	HeroRecord*	
F	481c
r	void
p	Cell	CX	cell
p	Item	DL	item	ff none
v	AL:483f	occupancy	-	
v	BL:4828	cell_index	-	
F	487d
r	void
v	AL+AH+DL+DH:48d9	digits	-	
v	unique:00009a00:4896	timer_ptr	-	
v	unique:00017100:4892	timer	-	
v	AL:48e7	low_digit	byte	
v	AX:48e9	last_digits	word	
v	CL:48cc	x_low	byte	
v	DX:48dc	first_digits	word	
v	SI:4882	hero_index	-	
v	SI:4888	popup_offset	-	
v	ES:48a9	data_segment	word	
v	#7ff49e6465a:48cc	x_high	-	second name for a value the decompiler splits off
F	4901
r	void
p	byte*	SI	message
v	AL:490f	rows_pending	-	
v	AL:4950	screen_row	-	
v	BL:4941	ring_row	-	
e	4915	MESSAGE_RING_LAST
F	4974
r	void
p	byte	CH	code	0: actors do not block
v	DX:498e	slot_ptr	-	
v	CX:497d	count	-	
v	BX:4980	code_word	word	
F	49a6
r	void
p	byte	BH	code
p	byte*	SI	grid
p	Actor*	DI	actor
v	unique:00017100:49a6	cell	-	
F	49bd
r	PathResult	DH:status:PathStatus,ZF:found:bool
p	Cell	CX	goal
p	byte	BL	axis_order	bit0 set: the y neighbours of the goal are tried before the x neighbours
p	Actor*	DI	actor
v	ZF+DH:49d5	path	-	
v	BX+SI+DH+CH:49ce	flood	-	
v	DH:49bf	status	-	
F	49bf
r	PathResult	DH:status:PathStatus,ZF:found:bool
p	Cell	CX	goal
p	byte	DL	actors_block	0 = ignore the other actors
p	byte	BL	axis_order
p	Actor*	DI	actor
v	ZF+DH:49d5	path	-	
v	BX+SI+DH+CH:49ce	flood	-	
v	DH:49bf	status	-	
F	49d6
r	FloodResult	DH:status:PathStatus,SI:wave:Cell*,BX:wave_end:Cell*
p	Cell	CX	start
p	Cell	BP	second_start	x ff none
p	byte	DH	max_waves
p	byte	BL	axis_order
p	Actor*	DI	actor
v	BX+SI+DH:4aec	flood	-	
v	ZF+DI:4a81	visit	-	
v	unique:00013000:49f2	occupancy_in	-	
v	unique:00015700:49f2	grid_out	-	
v	unique:100000dd:4a7c	next_write	-	
v	AL:4a44	cell_index	-	
v	AX:4a95	directions_lo	-	
v	CX:49ef	count	-	
v	CX:49fe	grid_index	-	
v	DL:4a89	steps	-	
v	BX:4a76	zero_word	word	
v	BX:4aad	direction	-	
v	BX:4aeb	end_ptr	-	
v	BP:4a97	directions_hi	-	
v	SI:49e7	occupancy_src	-	
v	SI:4a7c	wave_ptr	-	
v	DI:49ea	grid_dst	-	
v	DI:4a24	door	-	
v	DI:4a73	next_start	-	
v	CF:4a49	side	-	
v	CF:4ac1	carry	-	
v	#79f00103544:4a7c	spare_queue	-	queue buffer of the wave after the next one
v	#3f0f39f2b2:4a7c	next_wave	-	start of the next wave in the other buffer
F	49da
r	FloodPathResult	CH:status:PathStatus,DH:waves_left:PathStatus,SI:wave:Cell*,BX:wave_end:Cell*
p	Cell	AX	actor_cell
p	Cell	CX	start
p	Cell	BP	second_start	x ff none
p	byte	DH	max_waves
p	byte	DL	actors_block	0 = ignore the other actors
p	byte	BL	axis_order
p	Actor*	DI	actor
v	BX+SI+DH+CH:4aec	flood	-	
v	ZF+DI:4a81	visit	-	
v	unique:00013000:49f2	occupancy_in	-	
v	unique:00015700:49f2	grid_out	-	
v	unique:10000102:4a7c	next_write	-	
v	unique:1000010e:4a7c	next_start_copy	-	
v	AL:4a44	cell_index	-	
v	AX:4a95	directions_lo	-	
v	CX:49ef	count	-	
v	CX:49fe	grid_index	-	
v	DL:4a89	steps	-	
v	BX:4a76	zero_word	word	
v	BX:4aad	direction	-	
v	BP:4a97	directions_hi	-	
v	SI:49e7	occupancy_src	-	
v	SI:4a7c	wave_ptr	-	
v	DI:49ea	grid_dst	-	
v	DI:4a24	door	-	
v	DI:4a73	next_start	-	
v	CF:4a49	side	-	
v	CF:4ac1	carry	-	
v	#79f00103544:4a7c	spare_queue	-	queue buffer of the wave after the next one
v	#3f0f39f2b2:4a7c	next_wave	-	start of the next wave in the other buffer
F	4aed
r	PathVisit	DI:queue:Cell*,ZF:goal_found:bool
p	Cell	AX	cell
p	byte	CL	goal_index	y*10+x
p	byte	CH	direction	Facing that leads back
p	byte	BH	zero	always 0
p	Cell*	DI	queue	in ES = DS
v	ZF+DI:4b1a	visit	-	
v	unique:00015700:4b17	queue_dst	-	
v	unique:000a2c00:4af9	taken	-	
v	BL:4af7	cell_index	-	
v	ZF:4af9	goal_found	-	
F	4b1b
r	PathVisit	DI:queue:Cell*,ZF:goal_found:bool
p	Cell	AX	cell
p	byte	CL	goal_index
p	byte	DL	wave	bit7: rows before columns
p	byte	BH	zero	always 0
p	Cell*	DI	queue
v	ZF+DI:4b1f	visit	-	
v	ZF+DI:4b66	visit2	-	
v	AX:4b24	cell_south	-	
v	AX:4b32	cell_north	-	
v	AX:4b49	cell_east	-	
v	AX:4b56	cell_west	-	
v	CH:4b1a	last_direction	-	
v	#7ffe71a9036:4b1f	queue_end	-	
F	4b24
r	PathVisit	DI:queue:Cell*,ZF:goal_found:bool
p	Cell	AX	cell
p	byte	CL	goal_index
p	byte	BH	zero	always 0
p	Cell*	DI	queue
v	ZF+DI:4b2d	visit	-	
v	AX:4b32	cell_north	-	
v	CH:4b23	last_direction	-	
F	4b49
r	PathVisit	DI:queue:Cell*,ZF:goal_found:bool
p	Cell	AX	cell
p	byte	CL	goal_index
p	byte	BH	zero	always 0
p	Cell*	DI	queue
v	ZF+DI:4b51	visit	-	
v	AX:4b56	cell_west	-	
v	CH:4b48	last_direction	-	
F	4b67
r	OccupancyCode	AL
p	byte	AL	tile
v	AL:4b7a	code	-	
e	4b74	TILE_PROPERTY_TABLE
F	4b98
r	void
v	unique:00013000:4bca	slot_ptr	-	
v	SI:4bc7	slot_ptr2	-	
v	unique:00012300:4ba8	tile_src	-	
v	unique:00014a00:4bac	occupancy_out	-	
v	AL:4ba9	code	-	
v	CX:4ba5	count	-	
v	DL:4bea	fixture_type	-	
v	BX:4baf	zero	word	
v	BX:4c09	cell_index	-	
v	BX:4c12	other_cell_index	-	
v	SI:4b9f	tile_ptr	-	
v	SI:4bda	fixture	-	
v	DI:4ba2	occupancy_dst	-	
F	4c26
r	void
p	OccupancyCode	DL	code
p	byte	BH	zero	always 0
p	Actor*	DI	actor
v	unique:00017100:4c26	cell	-	
F	4c3f
r	NewMonster	DI:monster:Monster*,SF:full:bool
v	SF+DI:4c71	new_monster	-	
v	AX:4c41	none_free	-	
v	BX:4c44	slot_offset	-	
v	DI:4c3e	monster	-	
v	ES+DI:4c57	monster_node	-	
v	ES+DI:4c60	stats_node	-	
F	4c72
r	void
v	BX+SI+DH:4cc8	flood	-	
v	SF+DI:4cd5	new_monster	-	
v	unique:00013000:4d06	cell_src	-	
v	unique:00013500:4cda	cell	-	
v	AL:4c77	random	-	
v	CX:4c8c	monster_count	-	
v	CX:4cdd	monsters_left	-	
v	DX:4c72	room_random	-	
v	DX:4c7a	skips	-	
v	SI:4cfd	wave_ptr	-	
v	BP:4ceb	second_start_cell	-	
F	4d15
r	ExitCell	DX:cell:Cell,BX:side:w,ZF:found:bool
v	ZF+BX+DX:4da1	exit	-	
v	AL:4d2e	value	-	
v	AX:4d36	side	-	
v	AX:4d4b	scan_index	-	
v	CX:4d3b	counters	-	
v	CH:4d92	cells_left	-	
v	DX:4d14	cell_word	word	
v	BP:4d18	entry_side	-	
e	4d78	OCC_EXIT
F	4da2
r	byte	DL
v	AH+AL:4da2	party	-	
v	unique:10000003:4dad	level	-	
v	AL:4db0	random1	-	
v	AL:4db7	random2	-	
F	4dbf
r	void
p	byte*	AX	category_list
p	MonsterStats*	SI	stats
v	SF+DH+DL:4dd2	picked	-	
v	DL:4dd8	item	-	
F	4dde
r	void
v	SI:4e65	slot_ptr	-	
v	unique:00017100:4e02	stats	-	
v	CX:4e62	count	-	
v	unique:00017100:4e25	mage_stats	-	
F	4e7e
r	void
p	Monster*	DI	monster
v	unique:00017000:4eda	sprite_set	-	
v	unique:00017100:4e7f	stats	-	
v	AX:4e82	rank	-	
v	CL:4e9b	level_code	-	
v	DL:4e9d	normal_level	-	
v	DH:4eab	value	-	
v	DH:4eb4	level_lead	-	
F	4ef6
r	void
v	AH+AL:4f15	party	-	
v	SF+DI:4f2d	new_monster	-	
v	unique:00017100:4f30	stats	-	
v	DI:4f2d	boss	-	
v	CX:4f86	cell	-	
F	4f2d
r	void
p	uint	CX	boss_index
p	uint	DX	hp
p	byte	AL	level
v	SF+DI:4f2d	new_monster	-	
v	unique:00017100:4f30	stats	-	
v	CX:4f86	cell	-	
v	DI:4f2d	boss	-	
F	4f98
r	void
p	byte	DL	points
v	SI:4f9e	slot_ptr	-	
v	unique:00017100:4fa8	monster	-	
v	AL:4fb5	random	-	
v	CX:4f98	count	-	
v	DX:5016	points_left	-	
v	unique:00017100:4fd9	monster2	-	
v	unique:00017100:5009	monster3	-	
F	5025
r	int	DX
p	int	DX	points
p	Monster*	DI	monster
v	AL:5025	random	-	
F	5043
r	void
p	MonsterStats*	BX	stats
F	504b
r	void
p	MonsterStats*	BX	stats
F	5056
r	void
p	MonsterStats*	BX	stats
F	505b
r	void
v	SI:505e	slot_ptr	-	
v	CX:505b	count	-	
F	5077
r	void
p	Monster*	DI	monster
v	unique:00017100:5096	stats	-	
v	unique:1000002c:509c	level_high	-	
v	AL:5077	random_facing	-	
v	AL:509c	level	-	
v	AL:50c0	hp_factor	-	
v	AX:50c2	hp	-	
F	50ce
r	void
v	SI:50dd	slot_ptr	-	
v	BL+BH:5134	follower_start	-	
v	unique:00017100:50ea	monster	-	
v	AL:5117	random_or_rank	-	
v	AX:511e	reserve_gain	-	
v	CX:50e0	count	-	
v	DL:514d	normal_level	-	
v	BH:5134	delay_or_level	-	
v	DI:50ce	leader	-	
v	unique:00017100:5157	dismissed	-	
v	unique:00017100:5181	follower	-	
F	5144
r	void
v	SI:5151	slot_ptr	-	
v	unique:00017000:5165	level	-	
v	CX:5154	count	-	
v	DL:514d	normal_level	-	
F	5199
r	FollowerStart	BH:next_delay:b,BL:leader_facing:Facing
p	Cell	DX	cell
p	Facing	BL	leader_facing
p	byte	BH	delay
p	Monster*	DI	monster
v	BL+BH:51c6	follower	-	
F	51c7
r	void
v	CX:51db	count	-	
v	SI:51cd	slot	-	
F	51d2
r	void
v	CX:51db	count	-	
v	SI:51d8	slot	-	
F	51f2
r	void
v	SF+DH+DL:524e	picked	-	
v	AL:5233	random_or_flags	-	
v	AX:5209	die	-	
v	AX:5244	random_tier	word	
v	CX:51fb	count	-	
v	SI:5203	fixture	-	
e	5238	ONE_IN_32_MASK
F	5260
r	PickedItem	DL:item:Item,DH:count:b,SF:none:bool
p	uint	BX	tier
p	byte*	SI	category_list	ended by a byte >=80h
v	SF+DH+DL:52d1	picked	-	
v	unique:00012300:5271	category_src	-	
v	unique:00017000:5278	first_item	-	
v	unique:00017100:5264	price_max	-	
v	unique:00017100:5268	price_min	-	
v	AL:5297	random	-	
v	AX:5272	category_offset	-	
v	AX:52c0	choice	-	
v	AH:5288	any_price	-	
v	CX:528e	items_left	-	
v	DL:52cd	item	byte	
v	BX:5291	item_offset	-	
v	DI:526c	candidate_ptr	uint	
e	526c	DRAW_LIST_BUFFER
e	52b8	DRAW_LIST_BUFFER
e	52c7	DRAW_LIST_BUFFER
F	52ea
r	void
v	ZF+DH:52e2	path	-	
v	BX+SI+DH:5324	flood	-	
v	ZF+BX+DX:52d2	exit_cell	-	
v	unique:00017000:5359	party_facing	-	
v	CX:52f6	count	-	
v	DX:52d2	goal	-	
v	DX:5353	entry_cell	-	
v	BX:532b	goal_next	Cell*	
v	BX:5348	goal_ptr	-	
v	BH:5389	enter_delay	-	
v	SI:52f9	hero	-	
v	DI:52e9	path_actor	-	
v	DI:534b	leader	-	
