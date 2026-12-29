F	74f1
r	uint	DX
p	uint	AX	pixels	pixels of this source colour
p	uint	DX	plane2	destination plane 2 so far
F	7510
r	void
p	byte	AL	map_index	entry of colour_maps
v	unique:10000000:7517	map_offset	-
F	7513
r	void
p	byte	AL	map_index	entry of the table
p	ColourMap*	SI	table
v	SI:7517	map	-
F	751d
r	void
p	ColourMap*	SI	colour_map
e	752d	STUB_CALL_COLOUR_2
e	7537	STUB_CALL_COLOUR_3
e	7541	STUB_CALL_COLOUR_4
e	754b	STUB_CALL_COLOUR_5
e	7555	STUB_CALL_COLOUR_6
e	755f	STUB_CALL_COLOUR_7
F	7569
r	void
v	AX:7586	type_pair	-
v	AL:7588	door_type	-
v	DL:75b4	next_phase	-
v	DL:758f	phase	-
v	BP:75c5	objects_left	-
v	BX:75e2	frame	ObjectFrame*
v	SI:757e	object	-
v	BX:75f2	cycle_offset	uint
e	7586	DOOR_GFX_MASK
e	7588	DOOR_FIRST_TYPE
e	758f	DOOR_PHASE_MASK
e	7594	DOOR_PHASE_OPEN
e	7599	DOOR_LOCK_BIAS
e	759d	DOOR_LOCK_BIAS
e	75aa	GFX_FLIPPED
e	75b4	DOOR_PHASE_MASK
e	75d7	CYCLE_FRAME_MASK
e	75e9	OBJECT_ANIM_MASK
e	75f6	OBJECT_CYCLE_FRAMES
e	75fb	GFX_FLIPPED
F	760a
r	void
v	unique:00013000:761c	entry	-
v	AX:7616	entries_left	-
v	unique:10000016:7620	cell	-
v	SI:7615	next_entry	-
F	7634
r	void
p	uint	BX	object_code	draw list code, high byte 0
p	uint	DI	cell_offset	buffer offset of the floor cell
v	unique:00017100:767c	table_word	-
v	unique:1000000c:76a6	dims_offset	-
v	AX:76fc	mask	-
v	unique:100000cc:76f1	next_dst	-
v	DL:7684	first_width	-
v	CX:7747	words_left	-
v	DH:7752	rows_left	-
v	DX:76ac	dims	-
v	BH:768d	second_image	-
v	BL:7637	gfx	-
v	SI:7634	object	-
v	DI:76f1	dst	PlanarWords*
v	DI:76ba	image_dst	PlanarWords*
v	unique:00013100:772c	plane3_src	-
e	7637	OBJ_CODE_FLASH
e	763c	OBJ_CODE_CONTINUOUS
e	7644	OBJ_CODE_MISSILE
e	7653	OBJ_CODE_ACTOR
e	765e	OBJ_CODE_FIXTURE
e	766f	DOOR_GFX_MASK
e	7682	IMAGE_NONE
F	768f
r	byte	DL
p	byte	BL	image	ff none
p	sbyte	AL	mirror_flag	bit7 = mirrored
p	sbyte	CL	previous_width	words of image A when this is image B, else negative
p	uint	DI	cell_offset
v	unique:00017100:769a	table_word	-
v	unique:10000003:76a6	dims_offset	-
v	AX:76fc	mask	-
v	unique:100000a9:76f1	next_dst	-
v	CX:7747	words_left	-
v	DX:76ac	dims	-
v	DL:7749	width_words	-
v	DH:7752	rows_left	-
v	DI:76f1	dst	PlanarWords*
v	DI:76ba	image_dst	PlanarWords*
v	unique:00013100:772c	plane3_src	-
v	DL:768e	stale_width	byte
e	768f	IMAGE_NONE
e	76a2	OBJECT_IMAGE_DATA
e	76a8	OBJECT_IMAGE_DIMS
e	76ac	DIMS_MINUS_1_FIX
e	76b0	OBJECT_IMAGE_Y
e	76bc	SEG_BACK_BUFFER
e	76cc	FULL_CELL_WORDS
e	76d4	FULL_CELL_WORDS
e	76db	FULL_CELL_WORDS
e	774f	SCREEN_ROW_BYTES
e	769a	OBJECT_IMAGE_OFFSETS
e	76ee	BIT_REVERSE_TABLE
F	7757
r	void
p	byte	DL	width_words
p	byte	DH	rows
p	Pixels4*	SI	src	in DS
p	PlanarWords far*	ES:DI	dst
v	AX:776d	mask	-
v	unique:00013100:778b	plane3_src	-
v	CX:779a	words_left	-
v	ES:7757	dst_segment	ushort
v	DI:7757	dst_words	-
e	7757	SCREEN_ROW_BYTES
F	77a3
r	void
v	CL:77b0	next_index	-
e	77a3	ROOM_LAST_ROW
e	77a6	ROOM_LAST_ROW
F	77ee
v	SI:77b9	floor_mask_row	-	export: Ghidra does not keep a name for this value
r	void
p	uint	BX	row
p	uint	CX	col
v	unique:00013100:77c2	mask_right	-
v	AL:7886	colour_map	byte
v	SI:7823	clear_mask_row	ImageOffset
v	AL:7872	tile	-
v	AX:7833	group_or_mask	-
v	BX:780d	tile_offset	-
v	DX:7851	seed	-
v	BP+DX+CX+BX:78d6	pixels	-
v	DI:78a6	dst	PlanarWords*
v	BX:78a3	mask_row	MaskRow32*
e	77b9	FLOOR_MASK
e	77bc	SCREEN_ROW_BYTES
e	77bf	FLOOR_CELL_ROWS
e	782f	TILE_COLOUR_RANDOM
e	7835	TILE_GROUP_WALL
e	783c	TILE_GROUP_3
e	7843	TILE_GROUP_1
e	7882	FLOOR_COLOUR_GROUPS
e	7886	TILE_FIXED_COLOUR_MASK
e	7895	FLOOR_SHAPES
e	78a0	FLOOR_CELL_ROWS
e	78a3	FLOOR_MASK
e	790a	SCREEN_ROW_BYTES
e	7827	TILE_COLOUR_TABLE
e	788e	TILE_PROPERTIES
v	CX:7871	rolls_left	-	second name for a value the decompiler splits off
v	unique:1000012c:77ee	work_segment	-
F	7912
r	void
v	CX:791b	words_left	-
v	unique:00015700:791e	dst	-
v	DI:7919	next_dst	-
e	791b	SCREEN_WORDS
F	7921
r	void
v	unique:00078d00:793e	int_vector	-
v	AL:7920	stale_al	-
v	BX:7920	stale_bx	-
v	CX:7920	stale_cx	-
e	7932	PALETTE_COLOURS
e	793a	GAME_PALETTE_DAC
e	7947	PALETTE_BLOCK
e	794f	GAME_PALETTE_DAC
e	7959	PALETTE_HIGH_DAC
e	795c	PALETTE_BLOCK
e	7964	GAME_PALETTE_DAC_HIGH
e	796c	VIDEO_EGA_FIRST
e	797a	GAME_PALETTE_EGA
F	798d
r	void far*	ES:DI
v	DI:79af	node	word*
e	79a9	NODE_BYTES
F	79be
r	void
p	word*	DI	node	first word becomes the free list link
F	79c8
r	PixelAddress	AX:offset:w,CX:bit:w
p	uint	CX	x
p	uint	BX	y
F	79e4
r	void
p	uint	CX	x
p	byte	BL	y
p	uint	DX	width
p	uint	AX	height
p	byte	BH	colour	palette index 0-15
F	79ef
r	void
p	uint	CX	x
p	byte	BL	y
p	uint	DX	width
p	uint	AX	height
p	byte	BH	colour	palette index 0-15
v	AL:7a1d	pixel_mask	-
v	DI:7a4f	dst	PlanarBytes*
v	BH:79fa	right_colour	-
v	CX+AX:7a0f	right_edge	-
v	BX:79ef	colour_y	-
F	7a09
r	void
p	uint	CX	x
p	byte	BL	y
p	uint	DX	height
p	byte	BH	colour	palette index 0-15
v	AL:7a1d	pixel_mask	-
v	DI:7a4f	dst	PlanarBytes*
v	CX+AX:7a0f	start	-
e	7a1b	PIXEL_LEFTMOST
e	7a4f	SCREEN_ROW_BYTES
F	7a57
r	void
p	uint	CX	x
p	byte	BL	y
p	uint	DX	width
p	byte	BH	colour	palette index 0-15
v	AX:7a72	count	-
v	AH:7abe	colour_bits	-
v	CX:7ab8	planes_left	-
v	BP:7ac7	col	-
v	DI:7aca	plane_dst	-
v	CF:7abe	plane_bit	-
v	CX+AX:7a5f	start	-
e	7a66	SEG_BACK_BUFFER
e	7a6f	PIXELS_PER_BYTE
e	7a78	BYTE_ALL_PIXELS
e	7aa6	BYTE_ALL_PIXELS
e	7ab8	SCREEN_PLANES
e	7aca	PLANE_BYTES
e	7adc	BYTE_ALL_PIXELS
F	7a89
r	void
p	byte	AL	mask	shifted right by first_bit before use
p	byte	CL	first_bit
p	byte	BH	colour	palette index 0-15
p	byte*	DI	dst	in the back buffer
v	BP:7a8d	plane_offset	-
v	CF:7a92	plane_bit	-
v	AL:7a89	shifted_mask	-
F	7a8b
r	void
p	byte	AL	mask	pixels to set
p	byte	BH	colour	palette index 0-15
p	byte*	DI	dst	in the back buffer
v	BP:7a8d	plane_offset	-
v	CF:7a92	plane_bit	-
e	7a99	PLANE_BYTES
e	7a9d	PLANES_END
F	7b14
r	void
p	Rune*	SI	runes	runes[] of a SpellProgram (15)
p	byte	CL	cell_x
p	byte	CH	cell_y
p	byte	DL	direction	0-7
v	unique:00012300:7c6a	rune_ptr	-
v	unique:00009a00:7c1a	program	-
v	unique:00017000:7b26	rune	-
v	unique:00014b00:7c52	slot_dst	-
v	AX:7b9a	slot	-
v	AX:7bd8	dir_slot_power	-
v	CL:7c93	dir_or_x	-
v	BP:7b14	runes_left	-
v	CH:7c9c	neighbour_y	-
v	SI:7cce	slot_ptr	-
v	SI:7c3d	next_rune	-
v	DI:7c6b	shared_dst	-
v	DI:7c46	shared_runes	-
v	ES:7c76	shared_segment	-
v	ES:7b24	data_segment	ushort
v	SF+DI+AL:7be7	missile	-
v	ES+DI:7c46	shared_node	-
v	DI+BP+SI+SF+AL:7c54	continuous	-
v	unique:00017000:7bc1	stored_slot	-
v	unique:00014a00:7b71	effect_dst	-
v	unique:00017000:7c4a	shared_rune	-
v	unique:00017000:7b89	stored_slot_c	-
e	7b14	PROGRAM_RUNES_LAST
e	7b17	NO_TARGET
F	7b1c
r	void
p	Rune*	SI	runes	up to 16, ended by a byte with bit7
p	byte	CL	cell_x
p	byte	CH	cell_y
p	byte	DL	direction	0-7
p	uint	BX	target_cell	y<<8 or x, ffff none
v	unique:00012300:7c6a	rune_ptr	-
v	unique:00009a00:7c1a	program	-
v	unique:00017000:7b26	rune	-
v	unique:00014b00:7c52	slot_dst	-
v	AX:7b9a	slot	-
v	AX:7bd8	dir_slot_power	-
v	CL:7c93	dir_or_x	-
v	BP:7b1c	runes_left	-
v	CH:7c9c	neighbour_y	-
v	SI:7cce	slot_ptr	-
v	SI:7c3d	next_rune	-
v	DI:7c6b	shared_dst	-
v	DI:7c46	shared_runes	-
v	ES:7c76	shared_segment	-
v	ES:7b24	data_segment	ushort
v	SF+DI+AL:7be7	missile	-
v	ES+DI:7c46	shared_node	-
v	DI+BP+SI+SF+AL:7c54	continuous	-
v	unique:00017000:7bc1	stored_slot	-
v	unique:00014a00:7b71	effect_dst	-
v	unique:00017000:7c4a	shared_rune	-
v	unique:00017000:7b89	stored_slot_c	-
e	7b1c	SPELL_RUNES_LAST
e	7b42	DIRECTION_MASK
e	7b4d	ROOM_WIDTH
e	7b52	ROOM_WIDTH
e	7b9a	PROGRAM_SLOT_MASK
e	7bd8	PROGRAM_SLOT_MASK
e	7c12	DIRECTION_LAST
e	7c33	SURROUND_POWER_LIMIT
e	7c38	POWER_MAX
e	7c65	PROGRAM_SLOT_FLAG
e	7c86	PROGRAM_SLOT_FLAG
e	7c8b	DIRECTION_LAST
e	7c97	ROOM_WIDTH
e	7ca0	ROOM_WIDTH
F	7cd1
r	void
p	SpellProgram**	SI	table	16 pointers
v	CX:7cd1	slots_left	-
e	7cd1	PROGRAM_SLOTS
e	7ce0	NODE_NONE
F	7ced
r	StoredMissile	AL:slot:b,DI:node:SpellProgram*,SF:full:bool
p	Rune*	SI	runes
p	int	BP	runes_minus_1
p	uint	BX	target_cell	y<<8 or x, ffff none
p	uint	ES	data_segment
v	unique:00012300:7cfd	rune_src	-
v	SF+DI+AL:7d23	result	-
v	unique:00014a00:7cfd	copy_dst	-
v	CX:7cfa	runes_left	-
v	DI:7cfd	next_dst	-
v	SF+DI+AX:7cf2	new_slot	-
v	SF:7d1d	full	-
v	AX:7cf2	slot	-
F	7d24
r	StoredContinuous	AL:slot:b,SF:full:bool,SI:next_rune:Rune*,BP:runes_left:sw,DI:node_end:SpellProgram*
p	Rune*	SI	runes
p	int	BP	runes_minus_1
p	uint	ES	data_segment
v	unique:00014a00:7d33	copy_dst	-
v	unique:00015700:7d4a	node_dst	-
v	unique:00015700:7d2e	rune_src	-
v	DI+BP+SI+SF+AL:7d60	result	-
v	unique:1000005c:7d4a	second_rune	-
v	CX:7d2b	words_left	-
v	CX:7d54	power	-
v	DI:7d3d	node_end	-
v	DI:7d25	scratch	-
v	SF+DI+AX:7d3d	new_slot	-
v	SF:7d5c	full	-
v	unique:00012300:7d33	effect_src	-
v	unique:00013000:7d4a	scratch_src	-
e	7d2b	NODE_WORDS
e	7d47	NODE_WORDS
F	7d61
r	ProgramSlot	AX:slot:w,DI:node:SpellProgram*,SF:full:bool
v	SF+DI+AX:7d72	result	-
v	SI:7d61	slot_ptr	-
v	DH:7d64	slots_left	-
v	ES+DI:7d73	node	-
v	AX:7d60	stale_ax	-
v	DI:7d60	stale_di	-
F	7d64
r	ProgramSlot	AX:slot:w,DI:node:SpellProgram*,SF:full:bool
p	SpellProgram**	SI	table	16 pointers
v	SF+DI+AX:7d72	result	-
v	DH:7d64	slots_left	-
v	ES+DI:7d73	node	-
v	AX:7d63	stale_ax	-
v	DI:7d63	stale_di	-
e	7d64	PROGRAM_SLOT_LAST
e	7d78	PROGRAM_SLOT_LAST
F	7d80
r	void
p	byte	CL	cell_x
p	byte	CH	cell_y
p	Rune*	DI	runes_end	end of the runes copied to current_spell_runes; fire_cell_trigger takes it as the actor
v	SI:7d99	rune_ptr	-
v	BL+SF+SI+DL:7de2	occupant	-
v	AX:7dfb	runes_left	-
v	unique:00012300:7d9c	rune	-
v	AH:7d8d	tile_rune	-
v	CX:7ddb	flash	-
e	7d81	ROOM_WIDTH
e	7d8d	TILE_SPELL_RUNE
e	7ddb	FLASH_KIND_MASK
e	7df3	CASTER_MASK
e	7dfb	SPELL_RUNES_MAX
e	7e05	SPELL_EFFECTS
F	7e2e
r	uint	AX
p	uint	BX	effect	SpellEffect 0-0b, high byte 0
v	AH:7e54	tier	-
v	AL:7e50	uses	-
v	BH:7e52	step	-
v	DH:7e45	bonus	-
e	7e30	CASTER_ITEM_FLAG
e	7e3b	SKILL_COUNTER_MAX
e	7e43	SKILL_FIRST_STEP
e	7e4d	SKILL_BONUS_STEP
F	7e65
r	void
p	uint	BX	effect	SpellEffect 0-0b, high byte 0
p	byte	DL	occupant	0-3 hero, 4-0b monster, ff none
p	HeroRecord*	SI	target	hero, or monster figure (order = MonsterStats)
p	byte	CL	cell_x
p	byte	CH	cell_y
p	HeroRecord*	s2	caller_target	the caller's saved SI: Vivify stores the revived hero here
v	unique:00009a00:7f7a	program	-
v	unique:00009a00:80c7	prey_ptr	-
v	unique:00013000:7f5f	entry	-
v	unique:00017100:80c4	monster	-
v	AL:7e7e	value	-
v	AL:827e	luck_gain	-
v	AL:8123	weapon_item	-
v	AX:81c7	amount	-
v	AX:7e65	roll	-
v	AX:81d4	occupant_or_hp	-
v	#79f0ad346f4:81c7	hp	-
v	DL:8226	dead_hero	-
v	BP:7e6d	power	-
v	BX:8258	hero_block	HeroBlock*
v	CX:80f3	index	-
v	unique:00009a00:8280	luck_ptr	-
v	CX:7e65	cell	-
v	SI:7f5d	src	-
v	SI:80f6	door	-
v	DI:7f89	next_dst	-
v	DI:7f5f	dst	-
v	CF:822f	was_first_entry	-
v	ZF+BX+SI:820b	pile	-
v	unique:00017100:7f25	healed_monster	-
v	AX:7f28	new_monster_hp	-
e	7e6f	ACTOR_FIRST_MONSTER
e	7e7e	RESIST_CONSTITUTION
e	7e9a	DAMAGE_POWER_MINUS
e	7eb8	ACTOR_FIRST_MONSTER
e	7ec4	MONSTER_LETHAL_IMMUNE
e	7ed9	ACTOR_NOBODY
e	7efc	ACTOR_NOBODY
e	7f0d	ACTOR_FIRST_MONSTER
e	802f	DELAY_FROZEN
e	804d	ACTOR_FIRST_MONSTER
e	8055	MONSTER_LETHAL_IMMUNE
e	806b	DELAY_PARALYZE_LIMIT
e	8070	DELAY_PARALYZE_MAX
e	8082	FRAME_PARALYZED
e	809c	ACTOR_FIRST_MONSTER
e	80bb	PATH_NONE
e	80c7	PREY_NONE
e	80ce	CASTER_MONSTER
e	80d2	ACTOR_HERO_MASK
e	80d8	CHEAT_INVULNERABLE
e	8100	DOOR_GFX_MASK
e	8103	DOOR_LOCKED_FIRST
e	8108	DOOR_LOCK_BIAS
e	811b	ACTOR_FIRST_MONSTER
e	8120	MAGIC_WEAPON_FIRST
e	8125	INVENTORY_LAST
e	8130	INVENTORY_LAST
e	815d	ITEM_TYPES_PARAM
e	817c	SEG_BACK_BUFFER
e	819e	ACTOR_FIRST_MONSTER
e	81b7	ACTOR_FIRST_MONSTER
e	81bf	MONSTER_LETHAL_IMMUNE
e	81d4	DISRUPT_BASE_DAMAGE
e	821e	CORPSE_FIRST
e	822a	CORPSES
e	8286	ROOM_WIDTH
e	828e	OCC_HERO_FIRST
v	unique:00009a00:8283	luck_max_field	-	second name for a value the decompiler splits off
v	SS:7e64	stack_segment	-
F	7f4f
r	void
p	byte	CL	cell_xy	x<<4 or y
v	unique:00013000:7f5f	entry	-
v	unique:00009a00:7f7a	program	-
v	BX:7f6f	slot	-
v	BP:7f55	entries_left	-
v	SI:7f5d	src	-
v	DI:7f89	next_dst	-
v	DI:7f5f	dst	-
e	7f6f	LIST_SLOT_MASK
e	7f7e	NODE_NONE
F	7f8f
r	void
p	byte	DL	hero_index
F	7f99
r	void
p	HeroRecord*	SI	target	hero, or monster figure
p	byte	DL	target_index	0-3 hero, 4-0b monster
v	unique:00017000:7ff6	class_bit	-
v	BX:7fcf	item_index	-
v	BL:8007	next_slot	-
v	BH:7fdc	no_item	-
v	BX:7ffa	slot	-
v	BP:7fff	category	-
e	7fa0	DELAY_FROZEN
e	7faa	ACTOR_FIRST_MONSTER
e	7fc8	MAGIC_WEAPON_FIRST
e	7fcf	INVENTORY_LAST
e	7fe4	EQUIPMENT_SLOT_NONE
e	7fed	EQUIPMENT_SLOT_NONE
e	8002	CATEGORY_WEAPON
e	8009	INVENTORY_SLOTS
e	8018	ITEM_TYPES_FLAGS
F	82a4
r	SpellPowerRoll	BH:power:b,BL:spell_slot:b
p	HeroRecord*	DI	hero
p	byte	BL	spell_slot	only passed through
v	AX:82a4	roll	-
v	AL:82ac	int_bonus	-
v	BL+BH:82b8	result	-
F	82b9
r	void
p	HeroRecord*	DI	hero
p	byte	BL	spell_slot	0-9, or bit7 + built-in item spell number
v	CX:8301	words_left	-
v	DI:82fb	fill_ptr	-
v	unique:00015700:8304	rune_ptr	-
v	unique:00012800:8309	rune	-
v	BX:8314	runes	-
v	unique:00012300:8309	item_rune_ptr	-
v	unique:00014a00:830a	item_rune_dst	-
v	unique:10000004:82c0	rolled_slot	-
v	BL+BH:82c0	power_roll	-
e	82bd	NO_TARGET
e	82d0	DIRECTION_NONE
e	82eb	CASTER_ITEM_FLAG
e	8301	NODE_WORDS
e	832f	DELAY_FROZEN
e	8352	AIM_POSE_FIRST
e	8357	PATH_NONE
e	832b	ACTIONS_NOT_CLASS
F	837b
r	byte	DL
p	HeroRecord*	DI	hero
p	uint	CX	target_cell	y<<8 or x
v	DH:838b	facing	-
v	DL:8386	direction	-
v	DH:8398	frame	-
v	DH:8395	frame_base	-
v	SF+DL:8381	aim	-
e	8398	CAST_POSE_FIRST
e	8386	DIRECTION_MASK
e	839b	DIRECTION_FIRST_DIAGONAL
F	83a6
r	void
p	HeroRecord*	DI	hero
p	uint	BP	equip_slot	EquipSlot
p	ActionBits	AX	action
v	unique:00012300:842d	rune_ptr	-
v	unique:00012800:842d	rune	-
v	AL:83e0	power	-
v	unique:00017100:841f	cell	-
v	DH:83c3	item_type	-
v	AX:83dd	roll	-
v	BX:83e9	spell_number	-
v	BX:83bb	item_offset	-
v	SI:842d	src	-
v	ES+DI:8425	node	-
v	DI:842d	dst	-
v	unique:00014a00:842e	copy_dst	-
e	83a6	CAST_DELAY_LIMIT
e	83bd	ITEM_TYPES_FLAGS
e	83c1	ITEM_TYPE_MASK
e	83c5	ITEM_TYPE_SPELL
e	83d7	ITEM_POWER_BITS
e	83e5	ITEM_TYPES_PARAM
e	83e9	ITEM_PARAM_NUMBER
e	83f9	CASTER_ITEM_FLAG
e	840c	AIM_POSE_FIRST
e	8419	DELAY_FROZEN
e	8435	NO_TARGET
e	843b	CASTER_ITEM_FLAG
e	8451	ITEM_TYPES_PARAM
e	8455	ITEM_PARAM_NUMBER
e	8469	PATH_NONE
F	8475
r	void
p	HeroRecord*	DI	hero
F	847a
r	void
p	HeroRecord*	DI	hero
F	847f
r	void
p	HeroRecord*	DI	hero
e	8491	FLASH_KIND_FULL_HEAL
F	8496
r	void
p	HeroRecord*	DI	hero
F	8499
r	void
F	849a
r	void
p	HeroRecord*	DI	hero
e	849a	LUCK_PLUS_1
F	84a0
r	void
F	84a1
r	void
F	84a2
r	void
p	HeroRecord*	DI	hero
e	84a2	LUCK_PLUS_3
F	84a8
r	void
p	HeroRecord*	DI	hero
p	uint	BP	equip_slot	EquipSlot
v	AL:84c5	roll	-
v	BX:84b5	item_offset	-
v	AH:84bb	charges	-
v	unique:00009a00:84d1	param_ptr	-
e	84b7	ITEM_TYPES_PARAM
e	84bb	ITEM_CHARGES_MASK
e	84c0	ITEM_ONE_CHARGE
e	84c8	ITEM_WEAR_CHANCE
e	84cc	ITEM_TWO_CHARGES
e	84d1	ITEM_TYPES_PARAM
e	84d7	ITEM_TYPES_PARAM
e	84db	ITEM_PARAM_NUMBER
e	84dd	ITEM_CHARGES_MASK
e	84df	ITEM_TYPES_PARAM
e	84ee	EQUIPMENT_SLOT_NONE
e	84f2	EQUIPMENT_SLOT_NONE
e	8501	EQUIPMENT_SLOT_NONE
e	8510	SONG_NONE
e	84d1	ITEM_ONE_CHARGE
e	850b	SLOT_INSTRUMENT
F	8520
r	void
p	byte	CL	cell_xy	x<<4 or y
p	byte	CH	slot	index of missile_spell_nodes
p	byte	DL	direction	0-7
p	uint	ES	data_segment
v	unique:00013000:8537	src_entry	-
v	unique:00009a00:8548	program	-
v	unique:00015700:8537	dst_entry	-
v	CX:8534	entries_left	-
v	unique:1000004e:8520	oldest	-
v	SI:8531	next_src	-
v	BX:8526	last_index	-
v	DI:852f	next_dst	-
v	SI:853f	oldest_slot	-
e	8527	SPELL_LIST_MAX
e	8534	SPELL_LIST_LAST
e	853f	LIST_SLOT_MASK
e	854c	NODE_NONE
e	8555	SPELL_LIST_LAST
F	8574
r	void
v	s-2	hit_entry	MissileEntry
v	unique:00013000:858d	entry_ptr	-
v	unique:00009a00:86b9	program	-
v	AX:865a	entry	-
v	CX:85a4	cell_yx	-
v	CX:8581	entries_left	-
v	BX:85ef	fixture_offset	-
v	DL:86a8	motion	-
v	BP:862f	last_index	-
v	BX:8673	direction	-
v	DI:858b	dst	-
v	SI:8588	src	-
v	BL+SF+SI+DL:85d8	occupant	-
v	ES:8579	data_segment	ushort
v	SF+DL:8643	aim	-
v	unique:00015700:865e	kept_entry	-
e	85b1	DIRECTION_MASK
e	85bc	ROOM_WIDTH
e	85c1	ROOM_WIDTH
e	85ce	MISSILE_CELL_LAST
e	85d3	MISSILE_CELL_LAST
e	85e1	OCC_FIXTURE_BIAS
e	85e6	OCC_FIXTURES
e	8600	FRAME_STOPS_MISSILE
e	8634	LIST_SLOT_MASK
e	8648	LIST_SLOT_MASK
e	864b	MISSILE_DIRECTION_BITS
e	8673	LIST_SLOT_MASK
e	86a8	DIRECTION_MASK
e	86af	DIRECTION_OPPOSITE
e	86bd	NODE_NONE
F	86c8
r	TargetDirection	DL:direction:b,SF:same_cell:bool
p	uint	CX	from_cell	y<<8 or x
p	uint	BX	to_cell	y<<8 or x
v	DL:86c8	columns	-
v	AX:86ea	slope_mask	uint
v	SF+DL:8708	result	-
v	DL:86d2	table_group	-
v	BH:86ec	rows	-
v	BX:86e4	distances	-
v	BH+BL+DH+DL:86cf	distance	-
e	86d2	TABLE_HORIZONTAL
e	86e6	TABLE_HORIZONTAL
e	86f9	TABLE_DIAGONAL
v	unique:10000026:86ea	next_mask	-	export: a stored name breaks the decompiler here
F	8709
r	void
p	byte	CL	cell_xy	x<<4 or y
p	byte	CH	kind	index of effect_start_frame
v	AL:8750	frame	-
v	AL:8727	matches	-
v	BX:8714	entry_count	-
v	CX:873f	flash	-
v	BX:8731	last_index	-
v	BX:872e	entries_left	-
v	SI:871e	entry	-
e	8717	SPELL_LIST_MAX
e	874a	FLASH_FRAME_MASK
e	8755	SFX_EFFECT_FLASH_MASK
e	8746	SFX_BURST
e	875a	SFX_FLASH_8FRAME_3
F	8765
r	void
p	byte	CL	cell_xy	x<<4 or y
p	byte	CH	slot	index of continuous_spell_nodes
p	uint	ES	data_segment
v	unique:00013000:8781	src_entry	-
v	unique:00009a00:8792	program	-
v	unique:00015700:8781	dst_entry	-
v	unique:1000004f:8767	oldest	-
v	BX:876e	last_index	-
v	CX:877e	entries_left	-
v	SI:8789	oldest_slot	-
v	SI:877b	next_src	-
v	DI:8779	next_dst	-
v	CX:8765	new_entry	-
v	unique:00017100:878e	node	-
e	8771	SPELL_LIST_MAX
e	877e	SPELL_LIST_LAST
e	8789	LIST_SLOT_MASK
e	8796	NODE_NONE
e	879f	SPELL_LIST_LAST
F	87af
r	void
v	unique:00017100:87ca	program	SpellProgram*
v	CX:87b8	entries_left	-
v	unique:00017100:87d3	power	SpellPower
v	BL:87c8	slot_offset	-
v	CX:87f1	cell_yx	-
v	DI:87e1	entry	-
e	87bf	CONTINUOUS_PERIOD_MASK
e	87c5	CONTINUOUS_LAST_OFFSET
F	880b
r	void
v	unique:00078d00:8826	int_vector	-
v	BX:880a	stale_bx	-
v	CX:880a	stale_cx	-
e	881a	PALETTE_COLOURS
e	8822	MIX_PALETTE_DAC
e	882f	PALETTE_BLOCK
e	8837	MIX_PALETTE_DAC
e	8841	PALETTE_HIGH_DAC
e	8844	PALETTE_BLOCK
e	884c	MIX_PALETTE_DAC_HIGH
e	8865	MIX_PALETTE_EGA
e	8854	VIDEO_EGA_FIRST
F	886d
r	void
v	CX:8880	rows_left	-
v	unique:10000050:886d	src_segment	-
v	DI:8883	picture_word	PlanarWords*
e	8877	MIX_CREATURE_OFFSET
e	8880	MIX_CREATURE_ROWS
e	887a	MIX_CREATURE_PLANE_STEP
e	887d	MIX_CREATURE_ROW_BACK
F	889e
r	void
v	BX:88c8	frame	-
v	AL:88ab	script_byte	-
v	#7ffd9f7c35a:88c8	index_high	-
e	88ae	MIX_CREATURE_CHANCE_MASK
e	88b6	MIX_CREATURE_SCRIPT_MASK
e	88e8	ANIM_NONE
e	88ef	MIX_CREATURE_WORDS
e	88f1	IDLE_FRAME_HEIGHTS_BASE1
e	88fa	IDLE_FRAME_OFFSETS_BASE1
e	8903	MIX_CREATURE_OFFSET
F	8909
r	void
p	byte	BL	pose	bits 4-5 body group, bits 0-3 arm group
v	BL:890b	extra_rows	-
v	AH:890d	body_bits	-
v	DI:8915	flask	-
e	890d	POSE_BODY_MASK
e	8910	POSE_BODY_2
e	8918	POSE_BODY_2
e	892f	MIX_ANIM_STORED
e	8945	FLASK_LIFTED
e	8948	FLASK_WORDS
e	895e	FLASK_FRAME_MASK
F	8976
r	void
v	DX:8986	rows_left	-
v	CX:8989	words_left	-
v	AX:899a	mask	-
v	unique:1000004a:8976	src_segment	-
v	DI:898c	dst	PlanarWords*
v	SI:898c	src	PlanarWords*
v	DI:8983	next_dst	ImageOffset
v	SI:8980	next_src	ImageOffset
v	unique:10000062:898c	dst_pos	-
v	unique:1000005a:898c	src_pos	-
e	8980	MIX_FOREGROUND_OFFSET
e	8983	MIX_FOREGROUND_OFFSET
e	8986	MIX_FOREGROUND_ROWS
e	8989	MIX_FOREGROUND_WORDS
e	89d2	MIX_FOREGROUND_ROW_SKIP
e	89d5	MIX_FOREGROUND_ROW_SKIP
F	89dc
r	void
v	BX:89f1	frame	-
v	unique:00017000:89f9	pose_byte	-
v	#7ffd6be4c52:89f1	index_high	-
v	BX:8a03	pose	-
e	8a22	POSE_ARM_MASK
F	8a31
r	void
p	uint	BX	group
p	byte*	SI	groups	4 part numbers per group, bit7 ends
p	MixingPart*	DI	parts
v	unique:00012300:8a3c	part_ptr	-
v	AX:8a4b	sprite	-
v	AX:8a3d	part	-
v	CH:8a3a	count_high	-
v	CX:8a37	parts_left	-
v	SI:8a35	next_part	-
e	8a37	POSE_GROUP_PARTS
F	8a72
r	void
v	BP:8ab0	bowl_index	-
e	8a7d	MIX_BOWL_X
e	8a80	MIX_BOWL_Y
e	8a91	MIX_REAGENT_ICONS
e	8a9a	MIX_REAGENT_ICON_DIMS
e	8aaa	MIX_BOWL_STEP_X
e	8aad	MIX_BOWL_STEP_Y
F	8ab4
r	void
v	BX:8ac8	stock_index	-
e	8ab9	INK_TEXT
e	8ac5	MIX_STOCK_TEXT
e	8ac8	REAGENT_LAST
e	8ad0	REAGENT_STOCK
e	8ada	MIX_STOCK_TEXT_STEP
F	8ae1
r	int	DX
v	DX:8ae9	icons_left	-
e	8ae6	MIX_REAGENT_ICONS
e	8ae9	REAGENTS
e	8aec	MIX_REAGENT_ROW_X
e	8af1	MIX_REAGENT_ROW_Y
e	8af4	MIX_REAGENT_ICON_DIMS
e	8afc	MIX_REAGENT_SPACING
F	8b03
r	void
v	AX:8b03	rune	-
e	8b03	RUNE_LAST
e	8b14	MIX_PANEL_PIECE_X
e	8b17	MIX_STATUS_Y
e	8b1a	MIX_RUNE_GLYPH_DIMS
e	8b1d	MIX_PANEL_PIECE
e	8b0e	DS_MIXING_PANEL_COLOUR_MAP
F	8b28
r	void
p	Rune	AL	rune
v	AL:8b60	x_low	-
v	AL:8b31	rune_low	-
v	AX:8b28	rune_index	-
e	8b4d	MIX_RUNES_Y
e	8b58	MIX_SHAPE_RUNES_Y
e	8b73	MIX_RUNE_BUTTON_DIMS
e	8b78	MIX_RUNE_BUTTON
e	8b9f	MIX_RUNE_GLYPHS
e	8ba2	MIX_RUNE_GLYPH_BYTES
e	8ba8	MIX_RUNE_GLYPH_DIMS
e	8b66	DS_WINDOW_PALETTE
e	8b6d	DS_COLOUR_MAPS
e	8b7e	DS_WINDOW_PALETTE
e	8b95	DS_BIT_MASKS_WORD
F	8baf
r	void
v	DX:8bdd	width_left	-
e	8bcd	MIX_BACKGROUND
e	8bed	WORD_FIRST_HERO
e	8c0d	MIX_ANIM_IDLE
F	8c1b
r	void
v	unique:1000000f:8c1b	rune	-
e	8c24	MIX_NO_SELECTION
e	8c31	MIX_LARGE_RUNES
e	8c3a	MIX_LARGE_RUNE_X
e	8c3d	MIX_LARGE_RUNE_Y
e	8c40	MIX_LARGE_RUNE_DIMS
F	8c4c
r	void
v	BX:8cdb	bowl_index	-
v	DI:8ca0	text_pos	-
v	DI:8c6e	rune_index	-
v	DX+DI:8cc4	cursor	-
v	DX:8c4b	width_left	-
e	8c51	MIX_STATUS_TEXT
e	8c54	MIX_NO_SELECTION
e	8c6b	MIX_STATUS_Y
e	8c7f	MIX_RUNE_GLYPH_BYTES
e	8c83	MIX_RUNE_GLYPHS
e	8c88	MIX_RUNE_GLYPH_DIMS
e	8c98	MIX_STATUS_SPACING
e	8ca8	INK_TEXT
e	8cb2	MIX_NO_SELECTION
e	8cbb	INK_RUNE_NAME
e	8cd2	MIX_REAGENT_TEXT
e	8cd5	INK_HIGHLIGHT
e	8ce1	WORD_FIRST_REAGENT
e	8cf1	CHAR_COMMA
F	8cf9
r	void
v	AL+AH+DL+DH:8d11	digits	-
e	8cfe	SPELL_SLOTS
e	8d17	MIX_SPELL_NUMBER_TEXT
F	8d2a
r	void
v	unique:1000004b:8db7	ticks_left	-
v	unique:10000047:8d55	buttons	-
v	SF+DX:8da1	region	-
v	unique:10000048:8d8d	buttons_now	-
v	unique:10000049:8db1	buttons_old	-
e	8d50	MIX_ANIM_IDLE
e	8d7e	FRAME_TICKS_DUNGEON
e	8d9b	MIX_REGIONS_TIMES_2
F	8dc1
r	void
v	BX:8dd8	rune	-
v	unique:10000008:8dcb	mouse_x	-
e	8dc4	GRAMMAR_MISSILE_COUNT
e	8dc7	GRAMMAR_MISSILE_LIMIT
e	8dda	RUNE_CONTINUOUS
e	8ddf	GRAMMAR_CONTINUOUS_USED
e	8de6	GRAMMAR_MISSILE_FROM_SURROUND
e	8dee	RUNE_MISSILE
e	8df3	GRAMMAR_STEP_USED
F	8dfb
r	void
v	unique:1000000c:8dfb	mouse_y	-
v	unique:1000000a:8e0b	mouse_x	-
v	BX:8e17	rune	-
e	8e00	MIX_RUNES_Y
e	8e10	MIX_RUNES_COLUMN_BITS
e	8e2b	SPELL_RUNES_MAX
F	8e35
r	void
F	8e43
r	void
v	unique:00013000:8e7d	src_ptr	-
v	CL:8e4c	free_slot_rev	-
v	unique:00015700:8e7d	dst_ptr	-
v	BL:8e46	slot	-
v	CX:8e7a	words_left	-
v	SI:8e77	src	-
v	ES+DI:8e70	node	-
v	DI:8e70	dst	-
e	8e43	SPELL_SLOT_LAST
e	8e7a	NODE_WORDS
e	8e82	MIX_ANIM_STORED
F	8e8d
r	void
v	CX:8e9a	words_left	-
v	unique:00015700:8e9d	dst_ptr	-
v	DI:8e94	next_dst	-
e	8e9a	NODE_WORDS
e	8eb3	MIX_ANIM_RESET
F	8ebe
r	sbyte	CL
v	CX:8ec1	slots_left	-
v	unique:00013000:8ec4	slot_ptr	-
v	SI:8ebe	next_slot	-
e	8ec1	SPELL_SLOTS
e	8ec5	NODE_NONE
F	8ed2
r	void
v	unique:1000000f:8ee0	mouse_x	-
v	unique:00009a00:8f07	stock_ptr	-
v	BL:8ed9	bowl_index	-
v	AX:8ef9	reagent	-
v	BX:8f05	stock_offset	-
e	8edb	BOWL_MAX
e	8ee4	MIX_REAGENT_ROW_X
e	8ee9	MIX_REAGENT_SPACING_MASK
e	8eec	MIX_REAGENT_WIDTH
e	8f00	REAGENT_LAST
e	8f07	REAGENT_STOCK
e	8f0d	REAGENT_STOCK
F	8f16
r	void
v	unique:00017000:8f33	reagent	Reagent
v	unique:00009a00:8f4a	stock_ptr	-
v	BX:8f2f	bowl_index	-
v	BX:8f29	last_index	-
F	8f1b
r	void
v	unique:00017000:8f33	reagent	Reagent
v	unique:00009a00:8f4a	stock_ptr	-
v	BX:8f2f	bowl_index	-
v	BX:8f29	last_index	-
F	8f20
r	void
v	unique:00017000:8f33	reagent	-
v	unique:00009a00:8f4a	stock_ptr	-
v	BX:8f3c	bowl_index	-
v	BX:8f29	last_index	-
e	8f45	REAGENT_LAST
e	8f4a	REAGENT_STOCK
F	8f4f
r	void
v	AH:8f78	reagent_bits	-
v	unique:10000036:8f4f	rune	-
v	BP:8f8a	bowl_index	-
v	AH:8fb9	surround_bit	-
v	SI:8fc2	rune_index	-
e	8f52	MIX_NO_SELECTION
e	8f58	MIX_NO_SELECTION
e	8fa1	GRAMMAR_CONTINUOUS_USED
e	8fae	GRAMMAR_STEP_BITS
e	8fb9	GRAMMAR_MISSILE_FROM_SURROUND
e	8fc9	GRAMMAR_MISSILE_KEEP
e	8fd4	MIX_ANIM_FAILED
F	8fda
r	void
v	unique:10000019:900b	buttons	-
v	BL:8fe0	y	-
v	AX:8fe7	lines_left	-
v	unique:1000001a:9011	buttons_now	-
e	8fe2	CHART_LINE_COLOUR
e	8fe4	CHART_WIDTH
e	8fe7	CHART_ROWS_LAST
e	8fef	CHART_ROW_PIXELS
e	8ff5	CHART_HEIGHT
e	8ffd	CHART_COLUMN_2
e	9002	CHART_RIGHT
F	901a
r	void
v	AX:9052	row_y	-
v	AL:9076	reagent_bits	-
v	CX:903d	column_x	-
v	AH:909f	reagent	-
v	CF:9076	uses_reagent	-
v	BX:9023	rune	-
e	9023	RUNE_LAST
e	9042	CHART_COLUMN_2
e	9044	MIX_RUNE_GLYPH_BYTES
e	9048	MIX_RUNE_GLYPHS
e	9050	CHART_ROW_PIXELS
e	905b	MIX_RUNE_GLYPH_CHART_DIMS
e	9074	REAGENT_LAST
e	907f	MIX_REAGENT_ICONS
e	9086	MIX_REAGENT_ICON_BYTES
e	908d	MIX_REAGENT_ICON_DIMS
e	909c	CHART_REAGENT_SPACING
F	90c9
r	void
v	unique:10000050:9112	mouse_y	-
v	unique:1000004e:90d2	buttons	-
v	AX:911f	row	-
v	unique:10000053:90f1	ticks_left	-
v	CX:912a	slots_rev	-
v	SF+DX:9107	region	-
v	DX:9107	region_index	-
v	unique:1000004f:913e	buttons_now	-
e	90cc	BUTTON_NONE
e	90f9	FRAME_TICKS_DUNGEON
e	9102	SPELL_LIST_REGIONS_X2
e	9116	SPELL_LIST_ROWS_Y
e	9121	SPELL_SLOTS
e	9126	SPELL_SLOT_LAST
e	9164	SPELL_SLOT_LAST
F	9178
r	void
F	9185
r	void
p	byte	CH	clicked_slot_rev	9 - slot
p	word*	SI	spells	prepared_spells
v	unique:0000a200:91ba	swapped_runes	-
v	unique:0000a100:91a8	swapped_charges	-
v	CX:93fb	row_rev	-
v	AX:940f	charges	-
v	BP:9404	row	-
v	BL:9188	slot	-
v	DX+DI:942d	cursor	-
e	9185	SPELL_SLOT_LAST
e	9194	NODE_NONE
e	919e	SPELL_SLOT_LAST
e	91c3	SPELL_SLOT_NONE
F	91cb
r	void
v	CX:93fb	row_rev	-
v	AX:940f	charges	-
v	BP:9404	row	-
v	BL:91ce	slot	-
v	DX+DI:942d	cursor	-
e	91cb	SPELL_SLOT_LAST
e	91e4	NODE_NONE
e	91ea	SPELL_SLOT_NONE
F	91f5
r	void
v	DX+DI:942d	cursor	-
v	unique:10000054:927e	buttons	-
v	unique:00012300:9224	need_ptr	-
v	BL:91f8	slot	-
v	AX:940f	charges	-
v	BP:9404	row	-
v	BP:921e	stock_offset	-
v	SI:9221	next_need	-
v	unique:10000055:9284	buttons_now	-
v	unique:00012300:9237	need_ptr_2	-
v	unique:10000056:928c	buttons_old	-
v	DI:91f4	stale_di	-
e	91f5	SPELL_SLOT_LAST
e	9201	CASTINGS_MAX
e	920e	NODE_NONE
e	921e	REAGENT_STOCK_LAST
e	9225	REAGENT_STOCK
e	9234	REAGENT_STOCK_LAST
e	9238	REAGENT_STOCK
e	925a	SPELL_SLOT_NONE
e	925f	MIX_WARNING_X
e	9262	MIX_WARNING_Y
e	9265	MIX_WARNING_WIDTH
e	9268	MIX_WARNING_HEIGHT
e	929e	BUTTON_NONE
F	92a4
r	void
p	word*	SI	spells	prepared_spells
v	unique:10000050:927e	buttons	-
v	unique:00012300:9318	rune_ptr	-
v	AX:932d	height_or_width	-
v	AL:92a7	slot	-
v	DX:92d4	rows_left	-
v	DL:92d9	rune_count	-
v	DH:92f0	count_high	-
v	BP:92ce	unused_places_minus_1	-
v	SI:9350	reagent	-
v	DX+DI:9303	cursor	-
v	DI:92fc	text_pos	-
v	unique:10000051:9284	buttons_now	-
v	unique:10000052:928c	buttons_old	-
v	DI:92a3	stale_di	-
e	92a4	SPELL_SLOT_LAST
e	92b0	SPELL_SLOT_NONE
e	92bd	CHAR_1
e	92d1	SPELL_RUNES_LAST
e	92d7	RECIPE_COLUMNS
e	92e0	RECIPE_RUNES_X
e	92ee	RECIPE_RUNES_HEIGHT
e	92f2	RECIPE_RUNES_WIDTH
e	9306	RECIPE_RUNES_TEXT
e	930e	INK_TITLE
e	9315	SPELL_RUNES_MAX
e	9324	TEXT_ROW_BYTES
e	932a	REAGENT_LAST
e	932d	RECIPE_REAGENTS_HEIGHT
e	9337	RECIPE_LINE_PIXELS
e	933c	RECIPE_REAGENTS_WIDTH
e	933f	RECIPE_REAGENTS_X
e	9342	RECIPE_REAGENTS_Y
e	9364	INK_TEXT
e	936a	CHAR_X
e	9374	INK_TITLE
e	937c	WORD_FIRST_REAGENT
e	9382	TEXT_ROW_BYTES
e	9387	REAGENTS
e	92e3	RECIPE_RUNES_Y
F	9390
r	int	BP
p	Rune*	SI	runes
v	unique:00012300:93a7	rune_ptr	-
v	BP:93a4	places_left	-
v	AL:93ac	reagent_bits	-
v	CF:93b0	uses_reagent	-
v	DI:93ad	reagent	-
e	93a4	SPELL_RUNES_LAST
e	93ad	REAGENT_LAST
F	93c0
r	void
v	AX:940f	charges	-
v	unique:00017000:940f	saved_rng	-
v	BP:9404	row	-
v	CX:93fb	row_rev	-
v	DX+DI:942d	cursor	-
v	unique:1000005e:93c0	saved_rng_state	-
v	DI:93bf	stale_di	-
e	93c5	SPELL_LIST_X
e	93c8	SPELL_LIST_Y
e	93cb	SPELL_LIST_WIDTH
e	93ce	SPELL_LIST_HEIGHT
e	93f2	SPELL_LIST_COLOUR_PAPER
e	93f8	SPELL_LIST_TEXT
e	93fb	SPELL_SLOT_LAST
e	9401	SPELL_SLOT_LAST
e	9416	INK_TEXT
e	9423	NODE_NONE
e	942a	SPELL_RUNES_LAST
e	9440	INK_NUMBER
e	944c	TEXT_ROW_BYTES
F	9454
r	void
v	BP:9462	slot_rev	-
v	DI:9485	dot_pos	-
v	AL+AH+DL+DH:946e	digits	-
F	9457
r	void
p	sbyte	CL	selected_slot_rev	9 - slot, negative none
p	sbyte	CH	hovered_slot_rev	9 - slot, negative none
v	BP:9462	slot_rev	-
v	DI:9485	dot_pos	-
v	AL+AH+DL+DH:946e	digits	-
e	9457	SPELL_LIST_NUMBERS
F	945d
r	void
p	sbyte	CL	selected_slot_rev	9 - slot, negative none
p	sbyte	CH	hovered_slot_rev	9 - slot, negative none
p	uint	DI	text_position	of the first number
p	int	SI	last_slot_rev	exclusive end, ffff = all 10
v	BP:9462	slot_rev	-
v	DI:9485	dot_pos	-
v	AL+AH+DL+DH:946e	digits	-
e	9462	SPELL_SLOT_LAST
e	9469	SPELL_SLOTS
e	9473	INK_TITLE
e	9479	INK_TEXT
e	947f	INK_HIGHLIGHT
e	9488	INK_TITLE
e	948d	CHAR_PERIOD
e	9496	TEXT_ROW_BYTES
F	94a0
r	void
p	int	DX	hovered_button	negative none
v	CX:94ab	button	-
v	DI:94a5	icon	-
v	SI:94c2	sprite	ImageOffset
e	94a8	SPELL_LIST_BUTTONS_Y
e	94ab	SPELL_LIST_BUTTONS_LAST
e	94ba	ITEM_ICON_SPRITE_BYTES
e	94bf	ITEM_ICON_SPRITES
e	94cb	SPELL_LIST_BUTTONS_X
e	94d0	INK_TEXT
e	94dc	SPELL_LIST_BUTTON_BACK
e	94df	SPELL_LIST_BUTTON_BACK
e	94e2	SPELL_LIST_COLOUR_PAPER
e	94eb	ITEM_ICON_SPRITE_DIMS
e	94f9	SPELL_LIST_BUTTONS_STEP
F	9500
r	void
p	uint	SI	site	0-23
v	unique:10000044:9527	buttons	-
v	SF+DX:9574	region	-
v	CF:9509	load_failed	-
v	unique:10000048:951f	ticks_left	-
v	unique:10000045:9566	buttons_now	-
v	unique:10000049:9586	frame_ticks_left	-
F	9511
r	void
v	unique:1000003b:9527	buttons	-
v	SF+DX:9574	region	-
v	unique:1000003f:951f	ticks_left	-
v	unique:1000003c:9566	buttons_now	-
v	unique:10000040:9586	frame_ticks_left	-
e	9533	FRAME_TICKS_TOWN
e	9571	TOWN_REGION_LAST
F	9590
r	void
v	unique:10000017:95b4	mouse_xy	-
v	AX:95dd	item_line	-
v	BX:95e7	stock_offset	-
v	unique:10000019:95c4	mouse_y	-
v	DI:958f	stale_di	-
e	95a9	MENU_BUY_LIST
e	95b9	SHOP_LIST_X
e	95bf	SHOP_LIST_WIDTH
e	95c9	SHOP_LIST_Y
e	95ce	SHOP_LIST_HEIGHT
e	95d9	SHOP_LINES_PER_PAGE
F	95f9
r	void
F	9611
r	void
v	unique:10000277:b88e	dst_segment	-	export: Ghidra does not keep a name for this value
F	9614
r	void
v	AX:a445	hero_word	-
v	DI:9628	hero	-
F	9618
r	void
v	AX:a445	hero_word	-
v	DI:9628	hero	-
F	961c
r	void
v	AX:a445	hero_word	-
v	DI:9628	hero	-
e	9642	GUILD_RECLOTHE_PAGE
F	964f
r	void
v	unique:0000a200:9677	old_gold_lo	-
v	unique:00009a00:9677	gold_ptr	-
v	BL:9661	remainder	-
v	CX:9666	heroes_left	-
v	DI:964f	selected	-
v	SI:9663	hero	-
v	DI+DX+AX:964f	total	-
v	unique:0000a200:968c	selected_old_gold_lo	-
v	unique:00009a00:968c	selected_gold_ptr	-
e	965c	GOLD_REMAINDER_MASK
e	9666	HEROES
e	967f	HERO_RECORD_BYTES
F	9697
r	void
F	969d
r	PartyGold	AX:gold_lo:w,DX:gold_hi:w,DI:hero:HeroRecord*
v	CX:96a3	heroes_left	-
v	DI+DX+AX:96c4	total	-
v	CF:96ac	carry	-
v	SI:96a0	hero	HeroRecord*
e	96a3	HEROES
e	96b8	HERO_RECORD_BYTES
F	96c5
r	void
