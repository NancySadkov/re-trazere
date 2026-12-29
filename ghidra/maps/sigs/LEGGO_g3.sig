# LEGGO 5396-74f0: rooms, doors, triggers, text, blitters
F	5396
r	void
v	CX:539a	doors_left	int
v	DL:53b7	door_cell	byte	entry cell, moved over the edge for the north and west exits
v	BX:53a4	edge	Side	side on which the door cell lies outside the entry cell, SIDE_NONE otherwise
v	SI:53c0	door	RoomObject*
e	53a4	SIDE_NONE
e	53a7	ROOM_LAST
e	53b9	ROOM_LAST
e	53ac	SIDE_WEST
e	53d5	GFX_FLIPPED
e	53dc	DOOR_STATE_OPEN
F	53e1
r	void
v	unique:0000a100:5432	new_flags	RoomStateFlags
v	unique:00015700:54c0	clear_dst	byte far*
v	unique:00017100:54ef	trigger_place	-	level byte and room byte of the trigger
v	unique:00017100:542a	visited_before	uint
v	AL:5507	value_or_cell	byte	random byte, then tile index y*10+x of the trigger
v	AX:5445	reserve_gain	uint	1-6 on a first visit, else 1
v	AX:5452	work	uint	room bit, then new reserve, then packed cell
v	CX:54bb	count_or_place	int	word counter, then level and room of this room
v	SI:54e4	trigger	RoomTrigger*
v	DI:54b8	clear_pos	byte*
v	AL:5466	random	byte
v	CX:54f8	packed_cell	uint	packed cell in both bytes, reduced to y and x
v	DX:54dd	room_place	int	level byte and room byte of this room
v	unique:00017100:5420	room_bit	uint
e	5456	RESERVE_WAITING_BYTE
e	545c	RESERVE_SPENT
e	5469	RESERVE_ROLL_MASK
e	54bb	ROOM_CELL_WORDS
e	54c5	ROOM_TRANSFORMED
e	5503	ROOM_SIZE
e	550f	TILE_FIRST_SPELL
e	5513	TILE_VOID
e	5517	TRIGGER_CELL_MARK
e	543b	ROOM_GENERATED
F	551f
r	void
p	uint	BX	room_word	template number and ROOM_ transform bits
v	AL:557b	shape	byte	new wall tile
v	DX:552f	col	int
v	DH:5544	zero	byte	high byte of the column
v	BX:5554	tile_offset	int	neighbour tile x 2, or its cell
v	SI:552c	cell	int
v	DI:5568	other_cell	int	cell above, later diagonal; then tile x 2
v	BX:5583	above_offset	int	tile above, then diagonal, x 2
v	BX:55ae	left_offset	int	tile to the left x 2
e	552c	ROOM_LAST_CELL
e	552f	ROOM_LAST
e	5532	TILE_VOID
e	554c	TILE_WALL_VOID_LEFT
e	5556	TILE_COLOUR_TABLE
e	555e	TILE_COLOUR_TABLE
e	5566	TILE_WALL_OPEN_LEFT
e	5568	ROOM_LAST
e	5579	TILE_WALL_OPEN_ABOVE
e	5585	TILE_COLOUR_TABLE
e	558d	TILE_COLOUR_TABLE
e	55b0	TILE_COLOUR_TABLE
e	55b8	TILE_COLOUR_TABLE
e	55c9	ROOM_LAST
v	AL:557b	wall_shape	-	second name for a value the decompiler splits off
F	5522
r	void
v	AL:557b	shape	byte	new wall tile
v	DX:552f	col	int
v	DH:5544	zero	byte	high byte of the column
v	BX:5554	tile_offset	uint	neighbour tile x 2, or its cell
v	SI:552c	cell	uint	
v	DI:5568	other_cell	uint	cell above, later diagonal; then tile x 2
v	BX:5583	above_offset	uint	tile above, then diagonal, x 2
v	BX:55ae	left_offset	uint	tile to the left x 2
v	AL:557b	wall_shape	-	second name for a value the decompiler splits off
F	55d3
r	void
p	uint	BX	room_word	template number and ROOM_ transform bits
v	unique:00013000:564f	object_src	TemplateObject far*
v	AX:5669	object	TemplateObject
v	AX:55fd	src_or_dst_col	int
v	AX:5605	dst_col	int
v	CX:55e4	col_or_index	int	column, then index of the new room object
v	DX:562d	draws_left	uint	random numbers skipped, from the seed
v	BX:55e1	row_or_objects_left	int
v	BH:5656	gfx_type	byte
v	BP:55f3	dst_row	int
v	DI:567f	list	RoomObject*	room_fixtures or room_doors; their counter lies in the word before
v	AH+AL:566b	placed	PlacedObject
v	ZF+AH+AL:5673	roll	FurnitureRoll
v	CX:564c	objects_left	int
v	BL:567a	placed_type	byte
v	unique:00017100:5692	object_index	int
v	unique:10000037:55db	template_no	uint
v	SI:5649	object_next	TemplateObject*
e	55d8	ROOM_TEMPLATE_MASK
e	55e1	ROOM_LAST
e	55e4	ROOM_LAST
e	55eb	ROOM_FLIP_Y
e	55f0	ROOM_LAST
e	55f5	ROOM_FLIP_X
e	55fa	ROOM_LAST
e	55ff	ROOM_TRANSPOSE
e	564c	OBJ_PER_TEMPLATE
e	5656	GFX_TYPE_MASK
e	5659	GFX_LOCKED_DOOR
e	565e	ROOM_TRANSFORMED
e	5663	GFX_LOCKED_DELTA
e	5666	GFX_FLIPPED
e	566e	ROOM_RANDOM_FURNITURE
e	567a	GFX_TYPE_MASK
e	5682	GFX_LOCKED_DOOR
e	5687	GFX_FIRST_FURNITURE
F	56a4
r	FurnitureRoll	AL:cell_xy:b,AH:gfx:b,ZF:dropped:bool
p	byte	AL	cell_xy
p	byte	AH	gfx	type, bit7 flipped
v	AL:56b3	random_or_type	byte	random byte, then new type, then second row
v	AL:56eb	cell_low	byte
v	AL:56f4	random_or_col	byte	random byte for the flip, then column of the second cell
v	AL:5756	second_cell	OccupancyCode
v	ZF+AH+AL:5761	result	FurnitureRoll
v	ZF+AH+AL:5764	blocked_result	FurnitureRoll
v	AH:56eb	new_gfx	byte
v	BX:56c7	type_table	byte*	16 types per dungeon
v	ZF:575e	dropped	bool
v	AL:56bd	random_type	byte	random byte, then the new type and the second row
v	BL:572a	second_col	byte
v	CH:5736	second_row	byte	new type, then the row of the second cell
v	unique:00017000:56df	table_gfx	byte
v	AX:56a4	cell_and_gfx	uint	cell in the low byte, picture in the high byte
v	AX:56e8	kept_cell_and_gfx	uint	cell in the low byte, unflipped picture in the high byte
e	56a6	GFX_TYPE_MASK
e	56a9	GFX_FIRST_FURNITURE
e	56b6	FURNITURE_KEEP_MASK
e	56c1	FURNITURE_TYPE_MASK
e	56c4	GFX_ONE_CELL
e	56e3	GFX_NONE
e	56e8	GFX_FLIPPED
e	56ed	GFX_ONE_CELL
e	5714	FRAME_TWO_CELLS
e	5736	ROOM_SIZE
e	573b	ROOM_SIZE
F	5765
r	void
v	unique:00013000:57bf	entry_src	uint far*
v	unique:00014b00:5789	id_dst	byte*
v	unique:00015700:57d1	key_dst	DrawEntry far*
v	AX:5780	count_or_index	int	objects left, then object index
v	AX:579c	door_id	int	id in the high byte
v	AX:57c2	packed	uint	entry without its column
v	AX:5824	previous	DrawEntry
v	AH:578d	id	byte
v	DX:5783	entries_left	uint
v	DX:57eb	current	DrawEntry	depth key and id
v	BL:5817	key_before	byte
v	BH:57f1	index_high	byte
v	SI:577b	object	RoomObject*
v	SI:57bd	entry_pos	uint*
v	DI:57ba	entry	DrawEntry*
v	CX:57ac	doors_left	int
v	CX:5829	entries_to_check	uint
v	DL:57ca	row	byte
v	BX:57e9	index	int	id of the entry, then object index and object type
v	BH:5809	type_high	byte
v	DI:57a1	door_entry	DrawEntry*
v	unique:00014b00:57a3	door_id_dst	byte*
v	AH:57a1	door_no	byte	also the id of the entry in the pair check
v	AX:57cf	key_entry	DrawEntry
v	DH:57f1	current_id	byte
v	SI:5797	door	RoomObject*
v	SI:57eb	pair_entry	DrawEntry*
v	DI:57ee	pair_objects	RoomObject*
v	unique:00017000:5809	object_type	byte	picture type of the second object
e	5785	DRAW_FURNITURE
e	57f3	DRAW_IDS_PER_KIND
e	57f8	DRAW_FURNITURE
e	57fd	DRAW_IDS_PER_KIND
e	5810	GFX_ONE_CELL
F	582c
r	void
v	unique:00017100:583e	first	word
v	unique:00017100:5840	second	word
v	CX:5856	left_or_word	word	entries left, then the word before the current one
v	DX:583c	swaps_or_left	int	swaps upwards, then entries left on the way down
v	DX:5864	swaps_down	int
v	SI:582c	entry	word*
v	SI:583e	before	word*
v	DI:5884	span	word
v	DI:585f	down_left	int	entries left on the way down
v	unique:00017100:5866	upper	word
v	unique:00017100:5869	lower	word
F	5888
r	PlacedObject	AL:cell_xy:b,AH:gfx:b
p	byte	AL	cell_xy
p	byte	AH	gfx	type, bit7 flipped
p	byte	DL	transform	ROOM_FLIP_Y, ROOM_FLIP_X, ROOM_TRANSPOSE
v	AL:5890	col	byte
v	BL:58a0	row	byte
v	BL:58e5	type_or_row	byte	type without flip, then the final row
v	AX:58ed	result	PlacedObject
v	BH:5895	gfx_type	byte
e	5895	GFX_TYPE_MASK
e	5898	ROOM_FLIP_Y
e	589d	ROOM_LAST
e	58a2	GFX_ONE_CELL
e	58a7	GFX_FIRST_FURNITURE
e	58ba	ROOM_FLIP_X
e	58bf	ROOM_LAST
e	58c3	GFX_ONE_CELL
e	58c8	GFX_FIRST_FURNITURE
e	58db	ROOM_TRANSPOSE
e	58e2	GFX_FLIPPED
F	58f0
r	void
v	unique:10000010:58f0	map_x	word
v	BP:58fc	map_y	word
v	BP:5904	row_south	uint	map_y+1, then map_y
F	58f8
r	void
p	int	CX	map_x
p	int	BP	map_y
v	BP:5904	row_south	uint	map_y+1, then map_y
F	5929
r	byte	DL
p	uint	CX	map_x	neighbour square
p	Side	DI	side
p	uint	BP	map_y	neighbour square
v	AL:599d	mask_byte	byte	room word byte, then exit mask, then shifted mask
v	DX:599d	reversed_bits	uint
v	unique:00088700:599f	reversed_next	-
v	BL:5985	mask_index	byte	template*4+side; bit7: positions in reverse order
v	BX:599a	positions_left	int
v	CF:5998	carry	bool
v	AH:599d	template_or_bits	byte	template byte of the room word, then the exit mask
v	unique:0009a000:5959	template_or_shift	byte	template byte of the room word, exit mask, or map_x+1 for the revealed bit
v	unique:00017000:598c	template_no	byte
v	unique:1000001c:5962	template_and_flips	byte	high byte of the room word
v	#79f291fb0b6:599d	exit_mask_pair	uint	exit mask in both bytes, the low one is shifted out
v	unique:00017100:5940	room_word	uint	
e	592d	MAP_SIZE
e	5952	EXITS_CORRIDOR
e	5964	ROOM_TEMPLATE_MASK
e	5978	TRANSFORM_ROW_MASK
e	5989	EXIT_INDEX_MASK
e	599a	EXIT_POSITIONS
e	59a4	DOOR_KIND_MASK
e	596b	ADJOINING_TEMPLATE_TABLE
F	59aa
r	void
v	unique:00015700:59ca	tile_dst	byte far*
v	unique:00015700:59d1	occupancy_dst	OccupancyCode far*
v	AL:5a0c	random_col	byte
v	AL:5a22	random_row	byte
v	AL:5a43	tries_left	sbyte	7-38
v	AL:5a67	cell	byte
v	AL:5a71	random_gfx	byte
v	AL:5a78	second_cell	byte	random byte, then the second cell of a two-cell piece
v	AL:5a9c	cell_mod10	byte
v	CX:59c7	count_or_cell	int
v	CX:59e1	cols_left_or_cell	int
v	CX:5a39	blocks_left	uint	1-16
v	CH:5ace	pieces_left	sbyte
v	DX:59b1	draws_left	word
v	BX:59e4	cell_pos	int
v	BH:5a20	cell_high	byte
v	BP:59db	index	int	rows left, then cell of a block
v	SI:5a3b	piece	RoomObject*
v	DI:59c4	tile_pos	byte*
v	DI:59cc	occupancy_pos	OccupancyCode*
v	AL:5a15	block_col	byte
v	AL:5a27	block_row	byte
v	AH:5a84	piece_gfx	byte
v	CX:59d1	words_left	int
v	BL:5a8c	other_cell	byte	second cell of a two-cell piece
v	BX:59de	inner_cell	int
v	BX:59ef	edge_index	int	position on the north and south edge
v	BP:59f2	edge_cell	int	first cell of the row on the west and east edge
v	unique:100000d4:59e4	next_cell	int
v	AL:5a1a	x	byte
v	AL:5a56	y	byte
v	CX:59f5	edges_left	int
v	AL:5a3e	tries_random	byte
v	AL:5a5b	y_in_range	byte
v	AL:5a49	random_x	byte
v	AL:5a4e	piece_x	byte	2-9; 8 and 9 are tried again
e	59c7	ROOM_CELL_WORDS
e	59cf	ROOM_CELL_WORDS
e	59d9	TILE_BATTLE_FLOOR
e	59db	ROOM_INNER
e	59de	ROOM_FIRST_INNER_CELL
e	59e1	ROOM_INNER
e	59f5	EXIT_POSITIONS
e	59fc	ROOM_ROW9_OFFSET
e	5a02	ROOM_LAST
e	5a07	ROOM_SIZE
e	5a1c	ROOM_INNER
e	5a29	ROOM_INNER
e	5a33	TILE_VOID
e	5a41	SCENERY_TRIES_MASK
e	5a43	SCENERY_TRIES_MIN
e	5a47	SCENERY_LAST
e	5a50	ROOM_INNER
e	5a5d	ROOM_INNER
e	5a74	GFX_FLIPPED
e	5a86	GFX_ONE_CELL
e	59f8	TILE_BATTLE_EXIT
e	59f2	ROOM_SECOND_ROW_CELL
e	5a2d	ROOM_SIZE
e	5a63	ROOM_SIZE
e	5a9c	ROOM_SIZE
e	5aa0	ROOM_SIZE
v	unique:100000d8:5a9c	remainder	-	second name for a value the decompiler splits off
F	5adc
r	void
v	unique:00015700:5b57	tile_dst	byte far*
v	AL:5ae6	exits_or_gfx	byte	random byte, furniture type, exit mask of the side, or gfx of the shared door
v	AL:5b16	floor_or_flip	byte	random flip or column, then the floor tile
v	AH:5beb	cell_step	sbyte	1 along the north and south side, else one row
v	CX:5b54	word_or_index	int	word counter, cell index, tile or doors left
v	CX:5b8c	cells_or_offset	int	cells of the arm left, door offset, edge cells left
v	CX:5c0c	door_word	uint	cell_xy and gfx of the next door
v	CH:5bbb	high_byte	byte
v	DX:5ae3	draws_left	uint
v	BX:5bfc	door_offset	int
v	BP:5aec	count_or_cell	word	fixture_count, then tile cell or door_count
v	BP:5b71	side	uint
v	SI:5b88	arm_cell	byte*
v	SI:5bf3	positions_left	int
v	SI:5c70	door	RoomObject*
v	DI:5b4f	corner_cells	byte*	tile pointer, then 8 cells of the side: 0-3 near its first positions, 4-7 near its last
v	CF:5bf8	has_exit	bool
v	SF+AL+BX:5c73	adjoining	AdjoiningDoor
v	AL:5aff	pick	byte	random column or row bits, then the exit mask
v	AL:5b32	random_row	byte
v	AH:5c4e	edge_step	char	1 along the north and south side, else one row
v	BX:5b5e	cell	word
v	BH:5b8f	cell_high	byte
v	BP:5b59	centre_index	int
v	SI:5c4e	edge_left	int
v	DI:5b6e	side_corners	byte*	8 corner cells of the side
v	CF:5c53	exit_here	bool
v	AL:5b25	exits	byte	furniture values, exit mask of the side, then gfx of the shared door
v	DL:5b92	floor_tile	byte
v	DX:5b6b	tile_or_count	int	corridor floor tile, corner index, then doors left
v	BX:5bf8	next_door_offset	int
v	BH:5c31	index_high	byte
v	AL:5b35	fixture_or_wall	byte
v	AL:5c53	shared_gfx	byte
v	CX:5c6d	count	int
v	CH:5bfa	side_high	byte
v	AL:5b28	exits_low	byte	exits 0 and 1 of the corridor, 3 counts as 0
v	CX:5ba1	corner_index	int	index into side_corners
v	unique:00017000:5b12	furniture_gfx	byte	
v	CX:5bcf	far_corner_index	int	index into side_corners, second pair
v	unique:00017000:5c78	shared_door_gfx	byte	picture of the door on the other side
e	5aec	COUNT_NONE
e	5afb	CORRIDOR_FURNITURE_MASK
e	5b19	GFX_FLIPPED
e	5b35	CORRIDOR_FURNITURE_MASK
e	5b37	CORRIDOR_FURNITURE_MASK
e	5b3f	CORRIDOR_FURNITURE_CELL
e	5b54	ROOM_CELL_WORDS
e	5b59	CORRIDOR_CENTRE_LAST
e	5b63	TILE_CORRIDOR_FLOOR
e	5b6b	TILE_CORRIDOR_FLOOR
e	5b71	SIDE_WEST
e	5b8c	CORRIDOR_ARM_CELLS
e	5b9a	DOOR_KIND_MASK
e	5ba3	EXIT_BIT_FIRST
e	5ba7	EXIT_BIT_SECOND
e	5bc1	EXIT_BIT_FIFTH
e	5c2d	EXIT_BIT_LAST
e	5be1	PACKED_COLUMN_STEP
e	5bf3	EXIT_POSITIONS
e	5c4c	ROOM_SIZE
e	5c4e	EXIT_POSITIONS
F	5c87
r	AdjoiningDoor	BX:object:TemplateObject*,AL:template_no:b,SF:not_found:bool
p	RoomObject*	SI	door
v	unique:00017000:5ca1	template_no	byte
v	SF+AL+BX:5c86	result	AdjoiningSearch	
v	SF+AL+BX:5cc4	search	AdjoiningDoor	object is first used as the side number
v	AH:5ca9	other_side_cell	byte
v	BP:5cb7	objects_left	int
v	SF:5ca5	not_found	bool
v	unique:00017000:5c87	door_cell	byte
e	5c93	ROOM_INNER
e	5cb7	OBJ_LAST
e	5ca1	ADJOINING_TEMPLATE_TABLE
v	unique:00017000:5ca1	door_template_no	-	second name for a value the decompiler splits off
F	5cc5
r	PickupResult	AL
p	byte	CL	cell_xy
p	HeroRecord*	DI	hero
v	unique:00017000:5cd5	last_entry	byte
v	BX:5cc5	pile_offset	uint
v	BX:5ced	slot	int
v	SI:5cc5	piles	byte*
v	ZF+BX+SI:5cc5	lookup	FloorPileLookup
e	5ced	INVENTORY_LAST
F	5d0d
r	void
p	uint	BX	pile_offset
p	byte*	SI	piles	first pile of the current room
p	byte*	DI	items	first item of the pile
p	uint	BP	entry_offset
v	unique:00009a00:5d0d	counter	byte far*	count of the item, then last_entry of the pile
v	unique:0000a100:5d13	last_entry	byte
v	unique:00015700:5d35	dst_word	byte far*
v	CX:5d2b	tail_size	uint
v	BX:5d1d	removed_bytes	int
v	SI:5d35	tail_src	byte*
v	DI:5d19	tail_dst	byte*
v	CX:5d33	words_left	uint
v	unique:00009a00:5d13	last_entry_ptr	byte far*
v	unique:00013000:5d35	src_word	byte far*
F	5d13
r	void
p	uint	BX	pile_offset
p	byte*	SI	piles	first pile of the current room
p	byte*	DI	items	first item of the pile
p	uint	BP	entry_offset
v	unique:00009a00:5d13	counter	byte far*	last_entry of the pile
v	unique:0000a100:5d13	last_entry	byte
v	unique:00015700:5d35	dst_word	byte far*
v	CX:5d2b	tail_size	uint
v	BX:5d1d	removed_bytes	int
v	SI:5d35	tail_src	byte*
v	DI:5d19	tail_dst	byte*
v	CX:5d33	words_left	uint
v	unique:00013000:5d35	src_word	byte far*
e	5d28	FLOOR_RECORD_HEADER
F	5d41
r	void
v	unique:00013000:5d86	src_word	byte far*
v	unique:00015700:5d86	dst_word	byte far*
v	unique:00017100:5d6d	record_size	-
v	BX:5d5e	record_offset	uint	offset of the record, then words behind it
v	SI:5d7c	next_record	byte*
v	DI:5d86	record	byte*
v	ES:5d46	dst_segment	uint
v	SF+ZF+DH:5d66	search	FloorItemSearch
v	CX:5d84	words_left	uint
e	5d54	FLOOR_STORE_LIMIT
e	5d5a	ITEM_FIRST_QUEST
e	5d5c	ITEM_LAST_QUEST_PLUS_1
e	5d41	SEG_DATA
F	5d93
r	FloorItemSearch	DH:cell_xy:b,ZF:found:bool,SF:not_found:bool
p	byte	AL	first_item
p	byte	AH	end_item	first item number behind the range
p	uint	BX	record_offset
p	byte*	SI	store	floor_items_db
v	CX:5da9	entries_left	int
v	DL:5d94	result_sign	sbyte	0 found, -1 none
v	DH:5d92	pile_cell	byte	undefined when the record has no pile
v	SF+ZF+DH:5dc3	result	FloorItemSearch
v	BP:5d98	pos	uint
v	BP:5daa	previous_pos	uint
e	5d98	FLOOR_RECORD_HEADER
F	5dc4
r	void
p	byte	CL	cell_xy
p	byte	DL	item
p	byte	DH	count
v	unique:00003f00:5dd4	items	byte*
v	unique:00017000:5df6	last_entry	byte
v	unique:00017100:5de8	old_size	int
v	CX:5e09	tail_size	uint
v	BX:5dcd	pile_offset	uint
v	BP:5ddc	entry_offset	uint
v	SI:5e01	tail_src	byte*
v	SI:5e03	src_word	byte*
v	DI:5e06	dst_word	byte*
v	ES:5dd3	dst_segment	uint
v	CF:5de3	more_entries	bool
v	ZF+BX+SI:5dcd	lookup	FloorPileLookup
v	CX:5e0e	words_left	uint
v	DX:5dc4	item_and_count	uint	item in the low byte, count in the high byte
e	5dfe	FLOOR_RECORD_HEADER
F	5e3b
r	FloorPileLookup	SI:piles:byte*,BX:pile_offset:w,ZF:found:bool
p	byte	CL	cell_xy
v	unique:00003f00:5e47	piles	byte*	
v	AX:5e4d	piles_size	uint
v	BX:5e50	pile_offset	uint
v	ZF+BX+SI:5e6a	result	FloorPileLookup
v	ZF:5e68	found	bool
e	5e4d	FLOOR_RECORD_HEADER
F	5e6b
r	void
v	unique:00013000:5ec4	src_word	byte far*
v	unique:00015700:5ec4	buffer_dst	uint far*
v	unique:00015700:5ed8	dst_word	byte far*
v	unique:10000072:5e6b	store_size	word
v	CX:5e90	room_key	int	map_xy and dungeon_level as word
v	CX:5ec2	words_left	uint
v	CX:5ee3	record_size	uint
v	BX:5e98	record_offset	uint	offset, then bytes behind the record
v	SI:5eba	record	byte*
v	SI:5eca	read_pos	byte*
v	DI:5ebe	buffer_pos	uint*
v	DX:5ed0	tail_size	uint	bytes behind the record
v	SI:5ec4	record_src	uint*
v	SI:5edf	buffer_src	uint*
v	unique:00013000:5ed8	tail_word	byte far*
v	unique:00013000:5ee5	back_src	uint far*
v	unique:00015700:5ee5	back_dst	uint far*
v	unique:00017100:5eb4	record_bytes	-
v	CX:5ed6	tail_words	uint
e	5ea9	FLOOR_RECORD_HEADER
e	5eaf	SEG_BACK_BUFFER
e	5eda	SEG_BACK_BUFFER
F	5ee8
r	void
v	unique:00013000:5f11	copy_byte_ptr	byte far*
v	unique:00015700:5f11	copy_word_ptr	uint far*
v	CX:5f0f	words_left	uint
v	DX:5efc	kept_size	uint
v	BX:5efe	record_offset	uint	offset, then words left to copy back
v	SI:5ef2	store_pos	byte*
v	SI:5f0d	record_pos	byte*
v	DI:5ef5	buffer_pos	uint*
v	CX:5f2a	copy_left	uint
v	SI:5f26	buffer_src	uint*
v	unique:00013000:5f2c	back_src	uint far*
v	unique:00015700:5f2c	back_dst	uint far*
e	5eed	SEG_BACK_BUFFER
e	5f00	FLOOR_KEY_WILDERNESS
F	5f2f
r	void
v	unique:00013000:5f54	src_word	byte far*
v	AL:5fc7	ring_or_rows	byte
v	AL:6006	ring_byte	byte
v	AX:6000	src	uint
v	CX:5f54	words_left	int
v	CX:5f6f	panel_rows	uint
v	DX:5f39	copy_words	int	words per plane
v	BX:602f	rows_left	uint
v	DI:5f4e	plane_dst	uint
v	DI:5f54	plane_start	uint
v	ES:5f37	dst_segment	uint
v	CX:6027	clear_left	int
v	DL:6018	rows_now	byte
v	DX:5ff8	rows_shown	uint	rows taken from the ring
v	DI:6027	clear_dst	uint	
v	unique:00015700:5f54	dst_word	byte far*
e	5f34	SEG_BACK_BUFFER
e	5f39	PLAY_AREA_WORDS
e	5f3c	PRESENT_ACTION_BAR
e	5f44	PLAY_AREA_BAR_WORDS
e	5f47	PLANE_BYTES
e	5f58	PLANE2
e	5f66	PLANES_END
e	5f6c	MSG_PANEL_OFFSET
e	5f6f	MSG_PANEL_ROWS
e	5f80	TIMER_MASK
e	5fa9	MSG_RING_WRAP
e	5fbc	MSG_PANEL_OFFSET_ROW2
e	5fcc	MSG_RING_WRAP
e	5fd0	MSG_PANEL_ROWS
e	5fe0	MSG_LINE_DELAY
e	5ffc	MSG_PANEL_ROW
e	5ffe	SCREEN_ROW_BYTES
e	6008	MSG_PANEL_ROWS
e	600d	MSG_PANEL_ROWS
e	6014	MSG_PANEL_OFFSET
e	6021	PLANE_BYTES
e	6027	MSG_PANEL_WORDS
e	6035	PLANES_END
e	5fb5	MSG_ROWS_BEFORE_SCROLL
v	unique:100000c0:5f2f	src_segment	-	second name for a value the decompiler splits off
v	unique:100000c2:5f54	old_timer	-	second name for a value the decompiler splits off
v	unique:100000c3:5f54	old_ring_top	-	second name for a value the decompiler splits off
v	unique:00015700:602a	clear_pos	-	second name for a value the decompiler splits off
v	DI:6011	dst	uint	
F	603c
r	uint	DI
p	byte	DL	rows
p	uint	SI	src	offset in the DS buffer
p	uint	DI	dst
p	uint	ES	dst_segment
v	unique:00013000:604d	src_word	byte far*
v	unique:00015700:604d	dst_word	uint far*
v	CX:604a	words_left	int
v	BX:6055	rows_left	uint
v	SI:604a	src_pos	uint
v	DI:604a	row_dst	uint
v	DI:604d	dst_pos	uint
e	6043	PLANE_BYTES
e	604a	MSG_PANEL_WORDS
e	605b	PLANES_END
e	6066	PLANE3
F	606f
r	void
v	unique:00013000:608e	src_word	byte far*
v	unique:00015700:608e	dst_word	byte far*
v	unique:10000033:606f	src_segment	word
v	CX:6087	words_left	int
v	BX:6079	plane_offset	uint
v	SI:608e	src	uint	
v	DI:608e	dst	uint	
v	CF:6090	more_planes	bool
e	606f	SEG_BACK_BUFFER
e	6079	PLANE3
e	6084	PLANE1
e	6087	PLANE_WORDS
e	6090	PLANE_BYTES
F	6097
r	void
v	unique:00013000:60a8	src_word	uint far*
v	unique:00015700:60a8	dst_word	uint far*
v	CX:60a5	words_left	int
v	SI:60a3	src	uint*
v	DI:60a1	dst	uint*
v	unique:10000015:6097	dst_segment	word	
e	6097	SEG_BACK_BUFFER
e	60a5	SCREEN_WORDS
F	60ab
v	unique:00017000:6117	plane1_bits	-	export: Ghidra does not keep a name for this value
v	unique:00017000:611b	plane2_bits	-	export: Ghidra does not keep a name for this value
v	unique:00017000:611f	plane3_bits	-	export: Ghidra does not keep a name for this value
r	void
v	unique:00013000:60f5	src_word	uint far*
v	unique:00015700:60f5	dst_word	uint far*
v	unique:00017000:6115	plane0	byte
v	unique:00017000:6117	plane1	byte
v	unique:00017000:611b	plane2	byte
v	unique:00017000:611f	plane3	byte
v	AX:60d6	sequencer_word	word	index 2 in the low byte, plane mask in the high byte
v	AH:60eb	plane_mask	byte
v	CX:60f2	words_left	int
v	BX:60dc	planes_left	int
v	SI:60e0	plane_src_or_pixels	uint*	EGA: compose screen; MCGA: pixel destination
v	SI:610d	plane_pos	PlanarBytes*
v	DI:60e2	page_dst	uint*
v	DI:610f	pixel_dst	uint*	two chunky pixels per word
v	unique:00015800:618b	last_pixels	uint*
v	unique:10000152:60c4	flip_state	byte
v	unique:1000019b:60ab	page_segment	-	
F	60b1
v	unique:00017000:6117	plane1_bits	-	export: Ghidra does not keep a name for this value
v	unique:00017000:611b	plane2_bits	-	export: Ghidra does not keep a name for this value
v	unique:00017000:611f	plane3_bits	-	export: Ghidra does not keep a name for this value
r	void
v	unique:00013000:60f5	src_word	uint far*
v	unique:00015700:60f5	dst_word	uint far*
v	unique:00017000:6115	plane0	byte
v	unique:00017000:6117	plane1	byte
v	unique:00017000:611b	plane2	byte
v	unique:00017000:611f	plane3	byte
v	AX:60d6	sequencer_word	word	index 2 in the low byte, plane mask in the high byte
v	AH:60eb	plane_mask	byte
v	CX:60f2	words_left	int
v	BX:60dc	planes_left	int
v	SI:60e0	plane_src_or_pixels	uint*	EGA: compose screen; MCGA: pixel destination
v	SI:610d	plane_pos	PlanarBytes*
v	DI:60e2	page_dst	uint*
v	DI:610f	pixel_dst	uint*	two chunky pixels per word
v	unique:00015800:618b	last_pixels	uint*
v	unique:10000145:61d0	pointer_row	word
v	unique:1000014e:60c4	flip_state	byte
v	unique:10000147:624f	pointer_row_cga	word
v	unique:10000193:60b1	page_segment	-	
e	60b1	VIDEO_FIRST_PLANAR
e	60cc	SEG_BACK_BUFFER
e	60d6	SEQ_MASK_PLANE0
e	60dc	SCREEN_PLANES
e	60f2	PLANE_WORDS
e	6103	SEG_BACK_BUFFER
e	6108	SEG_VGA
e	61b0	PLANE_BYTES
e	61c8	PRESENT_MESSAGE_AREA
e	61d0	MSG_POINTER_ROW
e	61dc	SEG_BACK_BUFFER
e	61e1	SEG_CGA_VIDEO
e	6247	PRESENT_MESSAGE_AREA
e	624f	MSG_POINTER_ROW
e	625b	SEG_BACK_BUFFER
e	6260	SEG_CGA_VIDEO
F	61f9
r	void
p	byte	CH	zero	high byte of the table index
p	PlanarBytes*	SI	src	plane 0, DS=4176
p	uint	DI	dst	CGA offset, ES=b800
p	uint	ES	dst_segment
v	unique:00005e00:6218	plane1_src	byte*
v	unique:00009a00:6224	plane0_src	PlanarBytes far*
v	unique:00015700:622d	dst_word	uint far*
v	CX:622e	bytes_left	int
v	CH:6216	index_high	byte
v	BP:61f9	rows_left	int
e	61f9	PLAY_AREA_ROWS
e	6204	PLAY_AREA_BAR_ROWS
e	620b	SCREEN_ROWS
e	620e	PRESENT_ROWS_CLEAR
e	6214	SCREEN_ROW_BYTES
e	621e	CGA_TABLE_PLANE1
e	6229	CGA_TABLE_PLANE0
e	6230	CGA_BANK_SIZE
e	6234	CGA_BANK_SIZE
e	623a	CGA_ROW_BYTES
e	6218	PLANE1
F	6276
r	void
p	PlanarBytes*	SI	src	plane 0, DS=4176
p	uint	DI	dst	Tandy offset, ES=b800
p	uint	ES	dst_segment
v	AX:62ca	pixels_left	uint	four pixels before the colour remapping
v	CX:6291	bytes_left	int
v	DX:62ce	pixels_right	uint
v	BX:629a	plane3_offset	int
v	BX:62aa	plane2_offset	int
v	BX:62ba	plane1_offset	int
v	BX:62c8	plane0_offset	int
v	BH:6296	index_high	byte
v	BP:6276	rows_left	int
v	DI:6294	dst_pos	uint
v	unique:10000055:6294	dst_next	uint	
e	6276	PLAY_AREA_ROWS
e	6281	PLAY_AREA_BAR_ROWS
e	6288	SCREEN_ROWS
e	628b	PRESENT_ROWS_CLEAR
e	6291	SCREEN_ROW_BYTES
e	629c	TANDY_P3_LEFT
e	62a0	TANDY_P3_RIGHT
e	62ac	TANDY_P2_LEFT
e	62b0	TANDY_P2_RIGHT
e	62bc	TANDY_P1_LEFT
e	62c0	TANDY_P1_RIGHT
e	62ca	TANDY_P0_LEFT
e	62ce	TANDY_P0_RIGHT
e	62d6	TANDY_REMAP
e	62dc	TANDY_REMAP
e	62e3	TANDY_REMAP
e	62e9	TANDY_REMAP
e	62f1	TANDY_BANK_ADVANCE
e	62f5	TANDY_BANKS_END
e	62fb	TANDY_BANK_WRAP
e	6296	PLANE3
e	62a6	PLANE2
e	62b6	PLANE1
F	6303
r	void
p	HeroRecord*	DI	hero
v	unique:10000033:6360	saved_target	word
v	DI:635c	active_hero	HeroRecord*
F	630f
r	void
p	ActionIndex	AX	action
p	HeroRecord*	DI	hero
v	unique:10000036:6360	saved_target	word
v	DI:635c	active_hero	HeroRecord*
v	unique:00017100:6313	action_mode	ActionBits
v	unique:00017100:6316	action_bit	ActionBits
F	632d
r	void
p	ActionIndex	AX	action
p	HeroRecord*	DI	hero
v	unique:1000004a:6360	saved_target	word
v	DI:635c	active_hero	HeroRecord*
v	CX:632d	keep_or_mode	ActionBits	kept bits, then the current action_mode
v	unique:00017100:634f	action_bit	ActionBits
v	unique:00017100:634c	hand_bits	ActionBits
e	6344	PATH_STEPS_NONE
F	6384
r	void
v	unique:1000003e:6384	src_segment	word
v	CX:639e	rows_left	int
v	BX:638e	plane_offset	uint
v	DI:63a1	pos	uint
v	CF:63ab	more_planes	bool
e	6384	SEG_BACK_BUFFER
e	638e	PLANE3
e	6399	PLANE1
e	639e	MASCOT_ROWS
e	63a6	MASCOT_ROW_SKIP
e	63ab	PLANE_BYTES
F	63b2
r	void
v	unique:00012300:6415	frame_byte	sbyte far*
v	AL:63bf	random_or_frame	byte
v	BX:63db	step	uint	
v	BX:6410	part	int
v	SI:6413	part_images	sbyte*	image number of the four moving parts
v	BL:63fc	frame	byte
v	unique:1000005f:63d9	dst_segment	word	
e	63c2	MASCOT_IDLE_CHANCE_MASK
e	63cb	MASCOT_IDLE_COUNT_MASK
e	63cd	MASCOT_FIRST_IDLE
e	63e3	SEG_TILES
e	63ea	MASCOT_SEQUENCES
e	63f6	MASCOT_NO_SEQUENCE
e	6403	SEG_TILES
e	640c	MASCOT_FRAMES
e	6410	MASCOT_LAST_PART
e	6418	MASCOT_PART_BASE_IMAGE
e	6420	MASCOT_IMAGES
e	6423	MASCOT_IMAGE_OFFSETS
e	6429	MASCOT_PART_DIMS
e	642d	MASCOT_PART_OFFSETS
F	643a
r	void
v	BX:6446	object	uint
v	BX:6491	icon	uint	
e	6446	HUD_LAST_FRAME_TILE
e	6451	MASCOT_IMAGES
e	6456	MASCOT_DIMS
e	646d	SEG_TILES
e	6485	FIXED_ICON_X
e	6489	FIXED_ICON_Y
e	649a	SEG_BACK_BUFFER
e	6440	HUD_TILE_COLOURS_NORMAL
F	64a4
r	void
v	unique:10000046:64a4	src_segment	word
v	unique:00015800:64da	save_last	uint*
v	BX:64b1	tile_index	uint	2 x tile
v	CX:64b9	rows_left	int
v	DI:64ae	save	uint*	per row two words of planes 3,2,1,0
v	SI:64bc	screen	PlanarWords*
v	CF:64e1	more_tiles	bool
e	64b1	QUICK_TILE_LAST_INDEX
e	64b9	QUICK_TILE_ROWS
F	64e7
r	void
v	unique:10000046:64e7	dst_segment	word
v	unique:00013100:6522	save_last	uint*
v	BX:64f4	tile_index	uint	2 x tile
v	CX:64fb	rows_left	int
v	DI:64fe	screen	PlanarWords*
v	SI:64f1	save	uint*	per row two words of planes 3,2,1,0
v	CF:6529	more_tiles	bool
e	64f4	QUICK_TILE_LAST_INDEX
e	64fb	QUICK_TILE_ROWS
F	652f
r	void
v	AX:653a	mode_bits	uint	bit7 = ACT_CALL_PARTY, bit6 = ACT_USE_ITEM, bit5 = ACT_ATTACK, bit4 = ACT_USE_OFFHAND
v	AL:6542	mode_bits_low	byte
v	SI:653f	colour_map	ColourMap*
v	BX:653c	tile	int
v	DI:6532	hero	HeroRecord*
e	653c	QUICK_TILE_LAST
e	654e	HUD_QUICK_TILE
e	6559	RALLY_ICON_COLOURS
e	655f	RALLY_ICON_X
e	6562	RALLY_ICON_Y
e	6565	ICON_RALLY
F	656b
r	void
v	unique:00015800:6590	save_last	uint*
v	CX:657f	rows_left	int
v	SI:6582	screen	PlanarWords*	
v	BX:657b	column_index	uint	2 x column
v	DI:6578	save	uint*	per row one word of planes 3,2,1,0
v	SI:6598	column	uint
e	6570	HEALTH_COLUMN_OFFSET
e	657b	HEALTH_COLUMN_LAST_INDEX
e	657f	HEALTH_COLUMN_ROWS
e	6582	PLANE3
e	6587	PLANE2
e	658c	PLANE1
e	6592	HEALTH_ROW_SKIP
e	6598	HEALTH_COLUMN_STEPS
v	unique:1000004e:656b	src_segment	word	
F	65a3
r	void
v	unique:00013100:65c6	save_last	uint*
v	CX:65b7	rows_left	int
v	SI:65a8	save	uint*	per row one word of planes 3,2,1,0
v	BX:65b3	column_index	uint	2 x column
v	DI:65d3	column	uint
v	DI:65ba	screen	PlanarWords*	
e	65b0	HEALTH_COLUMN_OFFSET
e	65b3	HEALTH_COLUMN_LAST_INDEX
e	65b7	HEALTH_COLUMN_ROWS
e	65bb	PLANE3
e	65c1	PLANE2
e	65c7	PLANE1
e	65cd	HEALTH_ROW_SKIP
e	65d3	HEALTH_COLUMN_STEPS
v	unique:1000004e:65a3	dst_segment	word	
F	65dd
r	void
e	65f4	SEG_BACK_BUFFER
F	6605
r	void
v	CX:6613	heroes_left	int
v	DI:6616	hero	HeroRecord*
F	6608
r	void
v	CX:6613	heroes_left	int
v	DI:6616	hero	HeroRecord*
e	6613	HERO_COUNT
F	6625
r	void
p	HeroRecord*	DI	hero
v	unique:00013100:66b4	save_last	uint*
v	unique:00017100:665e	column_pos	word	x and y of the column
v	unique:00017000:6662	old_level_or_y	byte	old level, then old y of the top head
v	AX:66a2	screen	PlanarWords*
v	unique:10000086:6625	dst_segment	word
v	CL:6682	rows_lost	sbyte
v	CL:6665	level_or_y	byte	new level, then new y of the top head
v	CH:6678	zero	byte	high byte of the level
v	CX:662c	level	uint	0 dead, 2-8 by eighths, 9 full
v	DX:66be	rows_left	int
v	DL:666a	column_x	byte
v	BX:6656	hp_or_portrait	uint	hit points, then the portrait number
v	DH:666a	column_y	byte
v	SI:66d7	head	Pixels4*
v	SI:66a8	save	uint*	saved background rows, planes 3,2,1,0
v	CX+AX:66a2	address	PixelAddress
v	unique:00017000:6678	new_y	byte
v	unique:00017000:667c	old_y	byte
v	unique:00017100:6634	hp	uint
v	CX+AX:66d4	head_address	PixelAddress
e	663e	HEALTH_LEVEL_FULL
e	6688	HEALTH_COLUMN_BYTES
e	66a9	PLANE3
e	66af	PLANE2
e	66b5	PLANE1
e	66bb	HEALTH_ROW_SKIP
F	66d4
r	void
p	int	BX	y	pixels
p	int	CX	x	pixels
p	int	DX	head_index	0 = topmost head
p	HeroRecord*	DI	hero
p	uint	ES	dst_segment
v	SI:66d7	head	Pixels4*
v	CX+AX:66d4	address	-	
e	66d7	HEALTH_HEADS
e	66e4	LUCK_LOW
e	66ea	HEAD_IMAGE_BYTES
e	66f3	HEAD_IMAGE_BYTES
e	66f8	HEAD_HALF_OFFSET
e	6700	SEG_TILES
e	6705	HEAD_DIMS
F	670e
r	void
p	uint	CX	level	2-9
p	byte	DL	column_x
p	byte	DH	column_y
p	HeroRecord*	DI	hero
p	uint	ES	dst_segment
v	BX:6725	y	int
v	DX:671b	head_index	int	0 = topmost head
v	DH:6715	zero	byte	high byte of the level
e	6712	HEAD_BOTTOM
e	6725	HEAD_SPACING
F	672c
r	void
v	BX:6731	countdown	uint	3 to 0; the hero is countdown XOR 3
v	AL:6761	hero_or_map	byte	hero index, 0 for the black colour map
v	SI:6738	colour_map	ColourMap*
v	BX:675c	hero_index	uint
v	DI:6761	hero	HeroRecord*
v	BX:6758	hero_countdown	uint	3 to 0; the hero is hero_countdown XOR 3
e	6731	HERO_INDEX_LAST
e	6735	HERO_INDEX_LAST
e	6747	HUD_PORTRAIT_TILE
e	6753	SEG_HERO_SPRITES
e	6758	HERO_INDEX_LAST
e	675c	HERO_INDEX_LAST
e	677b	SPRITE_SET_BYTES
e	6782	PORTRAIT_FRAME
e	6788	PORTRAIT_X_TABLE
e	678d	PORTRAIT_Y_TABLE
F	679e
r	void
v	unique:00017000:67d5	map_index	byte	bit7: no icon
v	BX:67d3	field_or_item	int	offset in HeroRecord, then item x 8
v	CX:67b2	tile_index	uint	2 x tile
v	DI:67a1	hero	HeroRecord*
v	BH:67c2	zero	byte
v	CF:67fc	more_tiles	bool
v	unique:00017100:67ba	field	-	offset in HeroRecord, negative = empty tile
e	67a4	EQUIPMENT_FIELD
e	67ac	QUICK_FIELD_NONE
e	67b2	QUICK_TILE_LAST_INDEX
e	67c8	INVENTORY_FIELD
F	6802
r	void
p	uint	BX	object	0-0f
v	unique:00017100:682a	dims	-	words and rows of the image
v	BX:6821	image_index	int	2 x image
v	CX:6838	parts_left	uint
v	SI:6835	part	HudPart*
e	6802	SEG_TILES
e	6809	HUD_PART_COUNTS
e	680f	HUD_PART_LISTS
e	6823	HUD_IMAGES
e	6826	HUD_IMAGE_OFFSETS
e	682a	HUD_IMAGE_DIMS
F	683b
r	void
p	byte	AH	mirror_flag	bit7 = mirrored
p	byte	BL	y	pixels
p	int	CX	x	pixels
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
F	6845
r	void
v	unique:00017000:6851	hero_class	HeroClass
v	unique:00017000:684e	actions	byte	low byte of action_mode
v	BX:685c	slot	int
v	CX:685a	x	int
v	DI:684b	hero	HeroRecord*
v	SI:6866	colour_map	ColourMap*
v	DX:688a	joints_or_slot	int	joints left, then text number
v	CX:6887	joint_x	int	x of the joint, then of the text
v	BX:68a6	text_index	int
v	SI:68b0	slot_colours	ColourMap*
e	6845	PRESENT_ACTION_BAR
e	6855	SEG_TILES
e	685c	ACTION_SLABS_LAST
e	6862	ACTION_BAR_MASKS
e	6873	ACTION_BAR_Y
e	6875	ACTION_SLAB_DIMS
e	6878	ACTION_SLAB
e	6881	ACTION_SLOT_WIDTH
e	6887	ACTION_JOINT_LAST_X
e	688f	ACTION_BAR_Y
e	6891	ACTION_JOINT_DIMS
e	6894	ACTION_JOINT
e	689c	ACTION_SLOT_WIDTH
e	68a3	ACTION_TEXT_X
e	68a6	ACTION_TEXTS_LAST
e	68ac	ACTION_TEXT_MASKS
e	68d3	ACTION_TEXT_Y
e	68de	ACTION_SLOT_WIDTH
e	68f2	ACT_CLASS_BYTE
e	690d	ACTION_TEXT_Y
e	6866	SLAB_COLOURS_NORMAL
e	686d	SLAB_COLOURS_LIT
e	68b0	ACTION_TEXT_COLOURS_NORMAL
e	68c2	ACTION_TEXT_COLOURS_LIT
e	68c8	ACTION_WORDS
e	68e4	ACTION_TEXT_COLOURS_NORMAL
e	68f7	ACTION_TEXT_COLOURS_LIT
F	6913
r	void
v	DI:692e	hero	HeroRecord*
v	BX:6934	y	int
e	691f	STATUS_STRIP_Y
e	6922	STATUS_STRIP_X
e	6925	STATUS_STRIP_WIDTH
e	6928	MSG_PANEL_ROWS
e	6931	STATUS_ICONS
e	6934	STATUS_STRIP_Y
e	693a	SONG_NONE
e	693e	SONG_MASK
e	694d	STATUS_ICON_COLOURS
e	6952	STATUS_ICON_BYTES
e	6964	STATUS_ICON_BYTES
F	6967
r	int	BX
p	int	BX	y	pixels
p	uint	CX	icon	offset in 1d47
e	696d	STATUS_STRIP_X
e	6970	STATUS_ICON_DIMS
e	6973	SEG_TILES
e	697f	STATUS_ICON_ROWS
F	6983
r	uint	DI
p	uint	AX	number
p	uint	DI	text_pos
v	unique:1000001e:698c	next_char	byte
v	AH:6997	second_char	byte
v	AL:6997	third_char	byte
v	DL:6997	first_char	byte
v	DI:699d	pos	uint
v	AL+AH+DL+DH:6987	digits	DecimalDigits
v	DI:69a4	next_pos	uint
v	DI:69a8	end_pos	uint
v	AL+AH+DL+DH:6997	digit_parts	DecimalDigits
e	698a	BLANK
e	698c	BLANK
F	6997
r	uint	DI
p	uint	AX	number
p	uint	DI	text_pos
v	DI:699d	pos	uint
v	DI:69a4	next_pos	uint
v	DI:69a8	end_pos	uint
v	AL+AH+DL+DH:6997	digits	-	
F	69ab
r	DecimalDigits	DH:thousands:b,DL:hundreds:b,AH:tens:b,AL:units:b
p	uint	AX	number	0-9999
v	DL:69b3	hundreds	byte
v	#7ff45221685:69ab	tens	byte	
v	AL+AH+DL+DH:69ab	digits	-	
e	69ae	ASCII_ZERO
e	69b3	BLANK
e	69b5	ASCII_ZERO
e	69ba	BLANK
F	69bd
r	DecimalDigits	DH:thousands:b,DL:hundreds:b,AH:tens:b,AL:units:b
p	uint	AX	number	0-9999
v	DL:69c1	thousands	byte
v	AX+DL:69d0	tens	DigitSplit
v	AX+DL:69c1	split	DigitSplit
v	AX+DL:69c9	hundreds_split	DigitSplit
F	69da
r	DigitSplit	DL:digit:b,AX:remainder:w
p	uint	AX	value
p	uint	BX	weight
v	CF:69de	not_below	bool
v	DL:69da	digit	sbyte
e	69e4	ASCII_ZERO
F	69e8
r	NumberEnd	DI:text_pos:w,BP:width_left:w
p	uint	AX	value_lo
p	uint	DX	value_hi	14 bits; NUM_BLANK_1, NUM_BLANK_2 in the high byte
p	uint	DI	text_pos
p	uint	BP	width_left
v	unique:00049000:6a2a	high_difference	uint
v	unique:00048c00:6a2a	borrow	-
v	DX:6a2a	rest_hi	uint
v	AL:6a26	digit	byte
v	BP:6a0d	width_after	word
v	BX:6a17	power	ulong*	
v	BP:6a20	width_flags	uint	width left and NUM_DIGIT_PRINTED; NUM_WIDTH_FLAG keeps it from running below 0
v	BP+DI:6a0e	zero_end	NumberEnd
v	CF:6a28	carry	bool
v	BP+DI:6a4e	result	NumberEnd
v	CF:6a2a	not_below	bool
v	CF:6a2f	carry_back	bool
e	69ee	BLANK
e	69fb	BLANK
e	6a0b	ASCII_ZERO
e	6a1c	NUM_WIDTH_FLAG
e	6a20	NUM_WIDTH_MASK
e	6a24	ASCII_BEFORE_ZERO
e	6a34	ASCII_ZERO
e	6a3c	NUM_DIGIT_PRINTED
e	6a47	POWERS_FIRST
F	6a4f
r	HexDigits	DX:text:w,AL:low_digit:b
p	byte	AL	value
v	AL+DX:6a6c	result	HexDigits
v	AL:6a60	nibble	byte
v	DH+AL:6a59	high_digit	HexDigit
F	6a60
r	HexDigit	AL:digit:b,DH:digit_copy:b
p	byte	AL	value	low nibble used
v	DH+AL:6a6c	result	HexDigit
v	AL:6a60	nibble	byte	
e	6a62	HEX_FIRST_LETTER
e	6a66	ASCII_LETTER_GAP
e	6a68	ASCII_ZERO
F	6a6d
r	void
v	unique:00013000:6b51	remap_src	uint far*
v	unique:00015700:6a9a	clear_dst	byte far*
v	unique:00013000:6b6e	pointer_src	uint far*
v	unique:00015700:6b6e	pointer_dst	uint far*
v	unique:00015700:6ab8	node_dst	SpellProgram* far*
v	AX:6a6c	shift_pair	uint	AL the byte, AH its reversal; the start value does not matter
v	unique:00015800:6b3c	third_byte	byte*
v	CX:6a7b	count	int
v	AH:6a80	reversed	byte
v	BL:6a87	next_or_key	byte
v	CX:6ad7	col_or_bits	uint
v	SI:6b23	pointer_row	uint*	CGA pointer: 3 bytes per row
v	BX:6a77	row_or_word	uint	table index, row, or two bytes of the pointer
v	SI:6b6e	tandy_src	uint*
v	SI:6b49	remap_pos	uint*
v	DI:6aa2	prepared_spell	Rune**
v	DI:6a92	pos	byte*
v	DI:6ab2	node_list	SpellProgram**
v	CX+AX:6af6	address	PixelAddress
v	CF:6a77	carry	bool
v	CL:6b06	next_col	byte
v	DX:6ad4	row_or_bits	uint
v	CX:6a97	slots_left	int
v	SI:6aaf	charges	byte*
v	unique:00013500:6b26	two_bytes	uint
v	unique:00015700:6b51	table_word	uint far*
v	CX:6a9f	slots	int
v	unique:10000069:6b2e	second_byte	uint
v	DL:6b0a	next_row	byte
v	unique:00015700:6ac0	node_dst_2	SpellProgram* far*
v	unique:10000067:6a7e	high_bits	uint
v	unique:00017000:6b7a	level_code	byte
v	SI:6b75	initial_item	InitialItem*
v	CX:6ab5	lists_left	int
v	DI:6aba	continuous_list	SpellProgram**
v	unique:00017000:6b27	third_src_byte	byte	third byte of a CGA pointer row
v	CX:6abd	lists_left_2	int	
v	CX:6b1d	pointer_rows_left	int	
v	CX:6b4e	copy_words_left	int	
v	CX:6b6b	tandy_words_left	int	
v	DI:6b20	pointer_out	byte*	
v	DI:6b4b	table_dst	uint*	conversion table, for Tandy the pointer picture
v	DI:6b64	pointer_dst_pos	uint*	
e	6a6d	SEG_BACK_BUFFER
e	6a74	BIT_REVERSE_TABLE
e	6a97	EFFECT_RUNE_WORDS
e	6a9c	PTR_FREE
e	6a9f	MIXED_SPELL_SLOTS
e	6ab5	NODE_LISTS
e	6abd	NODE_LISTS
e	6ac2	PTR_FREE
e	6ad4	ROOM_LAST
e	6ad7	ROOM_LAST
e	6ae5	ROOM_ORIGIN_Y
e	6af2	ROOM_ORIGIN_X
e	6b16	SEG_STACK_DATA
e	6b1d	CGA_POINTER_ROWS
e	6b42	SEG_BACK_BUFFER
e	6b4b	CGA_TABLE_PLANE1
e	6b4e	CGA_TABLE_WORDS
e	6b55	VIDEO_FIRST_PLANAR
e	6b5d	SEG_STACK_DATA
e	6b67	TANDY_POINTER_ODD_OFFSET
e	6b6b	TANDY_POINTER_WORDS
F	6cd0
r	uint	AX
p	uint	AX	bits
p	byte*	BX	table	bit_reverse_table in the code segment
F	6cd7
r	CountedString	BX:text:byte*,CX:length:w,AX:all_ones:w
p	Word	AL	word
v	unique:00017000:6ce0	length	byte
v	CX:6cdc	skip	uint	length of the string before
v	AX+CX+BX:6ce6	result	CountedString	all_ones first counts the index down
v	AX:6ce3	index	uint
v	BX:6cd7	list	byte*
v	BX:6cde	length_pos	byte*
F	6cda
r	CountedString	BX:text:byte*,CX:length:w,AX:all_ones:w
p	byte	AL	index
p	byte*	BX	list
v	unique:00017000:6ce0	length	byte
v	BX:6cde	length_pos	byte*
v	CX:6cdc	skip	uint	length of the string before
v	AX+CX+BX:6ce6	result	CountedString	all_ones first counts the index down
v	AX:6ce3	index_left	uint
F	6ce7
r	TextCursor	DI:text_pos:w,DX:width_left:w
p	byte	AL	item_word
p	uint	DX	width_left
p	uint	DI	text_pos
v	DX+DI:6cf2	cursor	TextCursor
F	6cf7
r	TextCursor	DI:text_pos:w,DX:width_left:w
p	byte	AL	index
p	byte*	BX	list
p	uint	DX	width_left
p	uint	DI	text_pos
v	DX+DI:6cfa	cursor	TextCursor
v	AX+CX+BX:6cf7	string	-	
F	6cfc
r	TextCursor	DI:text_pos:w,DX:width_left:w
p	Word	AL	word
p	uint	DX	width_left
p	uint	DI	text_pos
v	DX+DI:6d04	cursor	TextCursor
F	6d09
r	TextCursor	DI:text_pos:w,DX:width_left:w
p	Word	AL	word
p	uint	DX	width_left
p	uint	DI	text_pos
v	CX:6d17	chars_left	word
v	unique:00009a00:6d0c	char_ptr	byte far*
v	BX:6d0e	text	byte*
v	DX+DI:6d19	cursor	TextCursor
v	AX+CX+BX:6d09	entry	-	
F	6d0c
r	TextCursor	DI:text_pos:w,DX:width_left:w
p	byte*	BX	text
p	uint	CX	length
p	uint	DX	width_left
p	uint	DI	text_pos
v	unique:00009a00:6d0c	char_ptr	byte far*
v	DX+DI:6d19	cursor	TextCursor
F	6d1a
r	TextCursor	DI:text_pos:w,DX:width_left:w
p	int	DX	width_left	width-1
p	byte*	SI	message
p	uint	DI	text_pos
v	unique:00012300:6d1a	code_ptr	byte far*
v	unique:00012800:6d1a	code	byte
v	DX+DI:6d2a	cursor	TextCursor
v	DI:6d93	next_pos	uint
v	DX:6d96	blanks_left	word
v	CF+SI+DX+DI:6d23	step	MessageStep
e	6d1b	MSG_END
e	6d1f	MSG_CODES_FIRST
e	6d31	BLANK
F	6d3a
r	MessageStep	DI:text_pos:w,DX:width_left:w,SI:next:byte*,CF:word_printed:bool
p	byte	AL	code
p	uint	DX	width_left
p	byte*	SI	args
p	uint	DI	text_pos
v	CF+SI+DX+DI:6d7a	back_step	MessageStep
v	CF+SI+DX+DI:6d4a	step	MessageStep
v	CF+SI+DX+DI:6d76	item_step	MessageStep
v	CF+SI+DX+DI:6d81	char_step	MessageStep
v	CF+SI+DI:6d4a	text_result	-	
v	BP+DI:6d51	number_end	NumberEnd
v	DI:6d7d	char_end	uint
v	DX+DI:6d72	cursor	TextCursor
e	6d3a	MSG_NUMBER
e	6d3e	MSG_ITEM_WORD
e	6d42	MSG_GLUE_CHAR
e	6d46	MSG_BACK
e	6d56	MSG_WIDTH_MASK
F	6d5b
r	DigitCursor	DI:text_pos:w,DX:width_left:w,CL:printed:b
p	byte	AL	units
p	byte	AH	tens
p	sbyte	CL	printed	bit7 = a digit was printed
p	uint	DX	width_left
p	uint	DI	text_pos
v	CL+DX+DI:6d5e	cursor	DigitCursor
v	CL:6d6d	digit_printed	byte
v	DI:6d6a	pos	uint
v	DX:6d6f	width	word
v	CL+DX+DI:6d70	digits_cursor	DigitCursor
e	6d66	ASCII_ZERO
e	6d6d	DIGIT_PRINTED
F	6d62
r	DigitCursor	DI:text_pos:w,DX:width_left:w,CL:printed:b
p	byte	AL	digit
p	sbyte	CL	printed	bit7 = a digit was printed
p	uint	DX	width_left
p	uint	DI	text_pos
v	CL+DX+DI:6d70	cursor	DigitCursor
F	6d82
r	TextCursor	DI:text_pos:w,DX:width_left:w
p	int	DX	chars_left	number of characters-1
p	byte*	SI	text
p	uint	DI	text_pos
v	unique:00012300:6d82	code_ptr	TextCode far*
v	unique:00012800:6d82	code	TextCode
v	DX+DI:6d99	end_cursor	TextCursor
v	DX+DI:6da0	cursor	TextCursor
v	CF+SI+DI:6d87	code_result	TextCodeResult
F	6d8c
r	TextCursor	DI:text_pos:w,DX:width_left:w
p	int	DX	blanks_left	number of blanks-1
p	uint	DI	text_pos
v	DX+DI:6d99	cursor	TextCursor
e	6d90	BLANK
F	6da1
r	uint	DI
p	byte*	SI	text
p	uint	DI	text_pos
v	unique:00012300:6da6	code_ptr	TextCode far*
v	unique:00012800:6da6	code	TextCode
v	CF+SI+DI:6dab	code_result	TextCodeResult
F	6da6
r	uint	DI
p	byte*	SI	text
p	uint	DI	text_pos
v	unique:00012300:6da6	code_ptr	TextCode far*
v	unique:00012800:6da6	code	TextCode
v	CF+SI+DI:6dab	code_result	TextCodeResult
F	6db6
r	TextCodeResult	DI:text_pos:w,SI:next:byte*,CF:not_handled:bool
p	TextCode	AL	code
p	byte*	SI	args
p	uint	DI	text_pos
v	unique:00017000:6db6	arg0	byte
v	BP:6db5	leftover_width	uint	BP of the caller; the number printer only counts it down
v	CF+SI+DI:6dca	end_result	TextCodeResult
v	CF+SI+DI:6de4	background_result	TextCodeResult
v	CF+SI+DI:6dd7	colour_result	TextCodeResult
v	CF+SI+DI:6e05	number_result	TextCodeResult
v	CF+SI+DI:6df8	cursor_result	TextCodeResult
v	BP+DI:6e00	number_end	NumberEnd
v	SI:6db8	rest	byte*
F	6e06
r	uint	DI
p	byte	AL	ch
p	uint	DI	text_pos	offset in plane 0
v	unique:00012300:6e37	glyph_ptr	byte far*
v	unique:00012800:6e37	glyph_row	byte
v	AH:6e3a	paper_pixels	byte
v	unique:1000002a:6e06	dst_segment	word
v	CH:6e30	keep_background	byte	ff while the paper is transparent
v	CL:6e62	rows_left	char
v	BL:6e57	plane_bit	byte
v	DX:6e35	colours	uint	ink in the low byte, paper in the high byte
v	BP:6e3e	plane_offset	uint
v	BH:6e46	pixels	byte
v	DI:6e5f	row_pos	uint
v	SI:6e1b	glyph_pos	byte*
v	CF:6e59	more_planes	bool
e	6e0d	GLYPH_ROWS
e	6e3c	PLANE3_BIT
e	6e3e	PLANE3
e	6e59	PLANE_BYTES
e	6e5f	SCREEN_ROW_BYTES
F	6e6f
r	void
p	int	BX	y	pixels
p	int	CX	x	pixels
p	byte*	SI	text	ends at a byte with bit7
v	unique:00012300:6e74	char_ptr	byte far*
e	6e7c	BIG_CHAR_WIDTH
F	6e81
r	void
p	byte	AL	ch
p	int	BX	y	pixels
p	int	CX	x	pixels
v	unique:00013500:6ea0	glyph_row	-
v	unique:00013000:6ea0	glyph_ptr	byte far*
v	SI:6e9b	glyph_pos	byte*
v	DX:6e9d	rows_left	int
v	DI:6e8e	image_pos	byte*
e	6e9d	GLYPH_ROWS
e	6ea6	PIXELS3_BYTES
e	6eac	GLYPH_DIMS
e	6e8e	BIG_CHAR_IMAGE
e	6eaf	BIG_CHAR_IMAGE
F	6ebb
r	void
v	unique:00013000:6f27	plane0_src	uint far*
v	unique:00013000:6ef9	scroll_src_word	uint far*
v	AX:6ef4	rows_left	int
v	unique:00015700:6ef9	scroll_dst_word	uint far*
v	CX:6ef7	words_left	int
v	AX:6f20	mirrored	uint
v	SI:6f12	row_start	PlanarWords*	
v	DI:6ee4	scroll_dst	uint
v	SI:6f1c	left	PlanarWords*	
v	DI:6f1c	right	uint	
v	AX:6f28	mirrored_word	uint
v	CX:6f19	words_in_half	int
v	CX:6eff	words_left_low	int
v	DI:6f01	scroll_dst_low	uint	plane 2
v	unique:00015700:6f01	low_dst_word	uint far*
v	unique:00013000:6f01	low_src_word	uint far*
v	DX:6f0f	mirror_rows_left	int
v	SI:6ee6	scroll_src	uint	
v	SI:6f01	scroll_src_low	uint	plane 2
e	6ebb	SEG_BACK_BUFFER
e	6ec0	SEG_TILES
e	6ec5	SCREEN_ROW_BYTES
e	6eca	CORNER_WALL_TOP
e	6ecd	WALL_ROW_STEP
e	6ed0	CORNER_TOP_LAST_TILE
e	6ed6	CORNER_BOTTOM_OFFSET
e	6ed9	CORNER_WALL_BOTTOM
e	6ede	CORNER_BOTTOM_LAST_TILE
e	6ee6	WALL_SCROLL_SOURCE
e	6eeb	HALF_ROW_WORDS
e	6eee	WALL_SCROLL_SKIP
e	6ef1	WALL_SCROLL_SKIP
e	6ef4	WALL_SCROLL_ROWS
e	6f0a	BIT_REVERSE_TABLE
e	6f0f	MIRROR_LAST_ROW
e	6f16	RIGHT_EDGE_WORD
e	6f19	SCREEN_WIDTH_WORDS
e	6f1c	PLANE2
e	6f23	PLANE2
e	6f34	SCREEN_ROW_BYTES
F	6f3b
r	void
p	int	BX	last_tile	number of tiles in this row-1
p	uint	DX	row_bytes
p	uint*	SI	tile
p	PlanarWords*	DI	dst
p	int	BP	row_step	bytes to the next tile row
p	uint	ES	dst_segment
v	CX:6f3f	rows_left	int
v	unique:00013100:6f57	last_word	uint*
v	SI:6f42	tile_pos	uint*	words of plane 2 and plane 0 in turn
v	BX:6f3d	row_last_tile	int
v	DI:6f42	pos	PlanarWords*
v	DI:6f3d	row_dst	PlanarWords*
e	6f3f	WALL_TILE_ROWS
F	6f76
r	void
v	CX:6f80	rows_left	int
v	unique:10000012:6f93	step_copy	int
v	BX:6f86	line_step	int
v	CX:6f90	columns_left	int
v	DI:6f83	row_cell	uint
v	BP:6f8b	start_offset	uint
v	DI:6fa2	cell	uint
v	DI:6f94	end_or_offset	uint
v	unique:10000018:6f93	next_offset	uint
e	6f76	SEG_BACK_BUFFER
e	6f7b	SEG_TILES
e	6f80	WALLPAPER_ROWS
e	6f83	WALLPAPER_START
e	6f90	WALLPAPER_COLUMNS
e	6f98	WALLPAPER_LAST_ROW_OFFSET
e	6fa9	WALLPAPER_ROW_STEP
e	6f8b	WALLPAPER_LAST_ROW_OFFSET
e	6fad	WALLPAPER_LAST_ROW_OFFSET
e	6f86	ROW_STEP_UP
F	6fb6
r	uint	DI
p	int	BX	line_step	+-40, upwards for flipped cells
p	uint	DI	cell
p	uint	BP	start_offset	first line inside the cell
p	uint	ES	dst_segment
v	unique:00013500:6fc7	plane1_word	uint	first bit plane of the tile
v	unique:00013100:6fdc	second_plane	uint*
v	SI:6fb8	tile_pos	uint*	1d47:9926 wallpaper_tile, 2 planes
v	CX:6fbb	rows_left	int
v	unique:00013500:6fdc	plane1_second	uint
v	DI:6fb6	dst	PlanarWords*	current line of the cell
e	6fb8	WALLPAPER_TILE
e	6fbb	WALLPAPER_TILE_ROWS
F	6ff6
r	void
p	int	AX	x_distance
p	byte	BL	y	pixels
p	byte	BH	y_distance
p	int	CX	x	pixels
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
F	7048
r	void
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
p	PlanarWords*	DI	dst
v	unique:10000010:7054	row_skip	int
v	unique:00013100:7062	plane3_src	uint*
v	CX:7071	words_left	uint
e	7048	SEG_BACK_BUFFER
F	704d
r	void
p	byte	DL	width_words
p	byte	DH	rows
p	Pixels4*	SI	image
p	PlanarWords*	DI	dst
p	uint	ES	dst_segment
v	unique:10000010:7054	row_skip	int
v	unique:00013100:7062	plane3_src	uint*
v	CX:7071	words_left	uint
e	7051	SCREEN_ROW_BYTES
F	707c
r	void
p	byte	BL	y	pixels
p	int	CX	x	pixels
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
v	s-8	carry0	byte	pixels of plane 0 shifted into the next word
v	s-7	carry1	byte
v	s-6	carry2	byte
v	s-5	carry3	byte
v	AL:70a0	next_mask	byte	pixels that belong to the next byte
v	AL:709b	own_mask	byte
v	AX:70d5	plane1_rotated	uint	
v	AL:7107	plane2_low	byte
v	CL:7096	shift	byte	x and 7
v	AH:7156	keep_last	byte
v	CL:70f8	plane3_low	byte
v	CL:70e1	plane1_low	byte
v	CX:70e5	plane1_out	uint
v	CX:70b6	counters	int	words left in the high byte, rows left in the low byte
v	DX:70d7	plane2_rotated	uint	
v	CH:7147	words_left	sbyte
v	BX:70d3	plane0_rotated	uint	
v	BL:70e8	plane0_low	byte
v	SI:70d9	plane3_rotated	uint
v	BX:70ee	plane0_out	uint
v	DI:7183	next_pos	PlanarWords*
v	DI:70c1	pos	PlanarWords*
v	CX+AX:7087	address	PixelAddress
v	AX:7119	keep	uint	pixels of the background that stay
v	CX:7185	rows_and_words	uint
v	CX:70fe	plane3_out	uint	
v	AX:710b	plane2_out	uint	
v	DI:7141	screen_pos	PlanarWords*
v	unique:100000b5:70c1	screen_row	PlanarWords*
e	707e	SEG_BACK_BUFFER
e	70ab	SCREEN_ROW_BYTES
e	70b2	SCREEN_TWO_ROWS
F	718f
r	void
p	byte	BL	y	pixels
p	int	CX	x	pixels
p	uint	SI	icon
e	718f	SEG_TILES
e	71a4	ITEM_ICON_IMAGES
e	7194	ITEM_ICON_Y_ADJUST
e	719a	ITEM_ICON_ENDS
e	719e	ITEM_ICON_OFFSETS
e	71a8	ITEM_ICON_ROW_BYTES
F	71b2
r	void
p	byte	BL	y	pixels
p	int	CX	x	pixels
p	ImageOffset	SI	image	offset in 4a56
e	71b2	SEG_HERO_SPRITES
F	71b7
r	void
p	byte	BL	y	pixels
p	int	CX	x	pixels
p	ImageOffset	SI	image	offset in ES
p	uint	ES	image_segment
e	71bb	SPRITE32_DIMS
F	71c0
r	void
p	byte	BL	y	pixels
p	int	CX	x	pixels
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
e	71c0	DRAW_UPWARD
F	71c8
r	void
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
p	PlanarWords*	DI	dst
v	CH:729c	words_left	sbyte
v	CX:720d	counters	int	words left in the high byte, rows left in the low byte
v	AX:726e	keep	uint	transparent pixels; rows left between the rows
v	unique:100000bb:71c8	dst_segment	word
v	BP+DX+CX+BX:721c	pixels	PlaneWords
v	DI:7218	pos	PlanarWords*
v	CX:72da	rows_and_words	uint
v	DI:7296	screen_pos	PlanarWords*
v	unique:100000c5:7218	screen_row	PlanarWords*
F	71d3
r	ImageOffset	SI
p	byte	BL	y	pixels
p	int	CX	x	pixels
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
v	s-8	carry0	byte	pixels of plane 0 shifted into the next word
v	s-7	carry1	byte
v	s-6	carry2	byte
v	s-5	carry3	byte
v	unique:10000079:71d3	dst_segment	word
v	AL:71f7	next_mask	byte	pixels that belong to the next byte
v	AL:71f2	own_mask	byte
v	AX:722a	plane1_rotated	uint	
v	AL:725c	plane2_low	byte
v	CL:71ed	shift	byte	x and 7
v	AH:72ab	keep_last	byte
v	CL:724d	plane3_low	byte
v	CL:7236	plane1_low	byte
v	CX:723a	plane1_out	uint
v	CX:720d	counters	int	words left in the high byte, rows left in the low byte
v	DX:722c	plane2_rotated	uint	
v	CH:729c	words_left	sbyte
v	BX:7228	plane0_rotated	uint	
v	BL:723d	plane0_low	byte
v	SI:722e	plane3_rotated	uint
v	BX:7243	plane0_out	uint
v	DI:72d8	next_pos	PlanarWords*
v	DI:7218	pos	PlanarWords*
v	BP+DX+CX+BX:721c	pixels	PlaneWords
v	CX+AX:71de	address	PixelAddress
v	AX:726e	keep	uint	pixels of the background that stay
v	CX:72da	rows_and_words	uint
v	CX:7253	plane3_out	uint	
v	AX:7260	plane2_out	uint	
v	DI:7296	screen_pos	PlanarWords*
v	unique:100000c1:7218	screen_row	PlanarWords*
F	71d5
r	void
p	byte	BL	y	pixels
p	byte	BH	upward	0 = downward, DRAW_UPWARD = bottom to top
p	int	CX	x	pixels
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
v	s-8	carry0	byte	pixels of plane 0 shifted into the next word
v	s-7	carry1	byte
v	s-6	carry2	byte
v	s-5	carry3	byte
v	unique:1000007a:71d5	dst_segment	word
v	AL:71f7	next_mask	byte	pixels that belong to the next byte
v	AL:71f2	own_mask	byte
v	AX:722a	plane1_rotated	uint	
v	AL:725c	plane2_low	byte
v	CL:71ed	shift	byte	x and 7
v	AH:72ab	keep_last	byte
v	CL:724d	plane3_low	byte
v	CL:7236	plane1_low	byte
v	CX:723a	plane1_out	uint
v	CX:720d	counters	int	words left in the high byte, rows left in the low byte
v	DX:722c	plane2_rotated	uint	
v	DX:7202	row_back	int	subtracted at the end of a row
v	CH:729c	words_left	sbyte
v	BX:7228	plane0_rotated	uint	
v	BL:723d	plane0_low	byte
v	SI:722e	plane3_rotated	uint
v	BX:7243	plane0_out	uint
v	DI:72d8	next_pos	PlanarWords*
v	DI:7218	pos	PlanarWords*
v	BP+DX+CX+BX:721c	pixels	PlaneWords
v	CX+AX:71de	address	PixelAddress
v	AX:726e	keep	uint	pixels of the background that stay
v	CX:72da	rows_and_words	uint
v	CX:7253	plane3_out	uint	
v	AX:7260	plane2_out	uint	
v	DI:7296	screen_pos	PlanarWords*
v	unique:100000c2:7218	screen_row	PlanarWords*
F	71da
r	void
p	byte	BL	y	pixels
p	byte	BH	upward	0 = downward, DRAW_UPWARD = bottom to top
p	int	CX	x	pixels
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
p	uint	ES	dst_segment
v	s-8	carry0	byte	pixels of plane 0 shifted into the next word
v	s-7	carry1	byte
v	s-6	carry2	byte
v	s-5	carry3	byte
v	AL:71f7	next_mask	byte	pixels that belong to the next byte
v	AL:71f2	own_mask	byte
v	AX:722a	plane1_rotated	uint	
v	AL:725c	plane2_low	byte
v	CL:71ed	shift	byte	x and 7
v	AH:72ab	keep_last	byte
v	CL:724d	plane3_low	byte
v	CL:7236	plane1_low	byte
v	CX:723a	plane1_out	uint
v	CX:720d	counters	int	words left in the high byte, rows left in the low byte
v	DX:722c	plane2_rotated	uint	
v	DX:7202	row_back	int	subtracted at the end of a row
v	CH:729c	words_left	sbyte
v	BX:7228	plane0_rotated	uint	
v	BL:723d	plane0_low	byte
v	SI:722e	plane3_rotated	uint
v	BX:7243	plane0_out	uint
v	DI:72d8	next_pos	PlanarWords*
v	DI:7218	pos	PlanarWords*
v	BP+DX+CX+BX:721c	pixels	PlaneWords
v	CX+AX:71de	address	PixelAddress
v	AX:726e	keep	uint	pixels of the background that stay
v	CX:72da	rows_and_words	uint
v	CX:7253	plane3_out	uint	
v	AX:7260	plane2_out	uint	
v	DI:7296	screen_pos	PlanarWords*
v	unique:100000bc:7218	screen_row	PlanarWords*
e	7202	SCREEN_ROW_BYTES
e	7209	SCREEN_TWO_ROWS
F	72e4
r	void
p	byte	BL	y	pixels
p	int	CX	x	pixels
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
v	s-8	carry0	byte	pixels of plane 0 shifted into the next word
v	s-7	carry1	byte
v	s-6	carry2	byte
v	s-5	carry3	byte
v	unique:10000095:72e4	dst_segment	word
v	AL:7310	next_mask	byte	pixels that belong to the next byte
v	AL:730b	own_mask	byte
v	AX:7363	plane2_reversed	uint	
v	AL:73b0	plane2_low	byte
v	AH:73ff	keep_last	byte
v	AX:737e	plane1_rotated	uint	
v	CL:738a	plane1_low	byte
v	CL:7306	shift	byte	x and 7
v	CX:7326	counters	int	words left in the high byte, rows left in the low byte
v	CL:73a1	plane3_low	byte
v	DX:7380	plane2_rotated	uint	
v	CH:73f0	words_left	sbyte
v	BX:737c	plane0_rotated	uint	
v	BL:7391	plane0_low	byte
v	SI:7382	plane3_rotated	uint	
v	SI:733f	src	Pixels3*
v	DI:742c	next_pos	PlanarWords*
v	DI:733f	pos	PlanarWords*
v	BP+DX+CX+BX:7343	pixels	PlaneWords
v	CX+AX:72f7	address	PixelAddress
v	AX:73c2	keep	uint	pixels of the background that stay
v	AX:736d	plane3_reversed	uint
v	CX:743f	rows_and_words	uint
v	CX:73a7	plane3_out	uint	
v	BX:7397	plane0_out	uint	
v	AX:7359	plane1_reversed	uint
v	AX:734f	plane0_reversed	uint
v	CX:738e	plane1_out	uint	
v	AX:73b4	plane2_out	uint	
v	DI:73ea	screen_pos	PlanarWords*
v	unique:100000dd:733f	screen_row	PlanarWords*
e	72e4	DRAW_UPWARD
F	72ec
r	void
p	byte	BL	y	pixels
p	int	CX	x	pixels
p	byte	DL	width_words
p	byte	DH	rows
p	ImageOffset	SI	image
v	s-8	carry0	byte	pixels of plane 0 shifted into the next word
v	s-7	carry1	byte
v	s-6	carry2	byte
v	s-5	carry3	byte
v	unique:10000094:72ec	dst_segment	word
v	AL:7310	next_mask	byte	pixels that belong to the next byte
v	AL:730b	own_mask	byte
v	AX:7363	plane2_reversed	uint	
v	AL:73b0	plane2_low	byte
v	AH:73ff	keep_last	byte
v	AX:737e	plane1_rotated	uint	
v	CL:738a	plane1_low	byte
v	CL:7306	shift	byte	x and 7
v	CX:7326	counters	int	words left in the high byte, rows left in the low byte
v	CL:73a1	plane3_low	byte
v	DX:7380	plane2_rotated	uint	
v	CH:73f0	words_left	sbyte
v	BX:737c	plane0_rotated	uint	
v	BL:7391	plane0_low	byte
v	SI:7382	plane3_rotated	uint	
v	SI:733f	src	Pixels3*
v	DI:742c	next_pos	PlanarWords*
v	DI:733f	pos	PlanarWords*
v	BP+DX+CX+BX:7343	pixels	PlaneWords
v	CX+AX:72f7	address	PixelAddress
v	AX:73c2	keep	uint	pixels of the background that stay
v	AX:736d	plane3_reversed	uint
v	CX:743f	rows_and_words	uint
v	CX:73a7	plane3_out	uint	
v	BX:7397	plane0_out	uint	
v	AX:7359	plane1_reversed	uint
v	AX:734f	plane0_reversed	uint
v	CX:738e	plane1_out	uint	
v	AX:73b4	plane2_out	uint	
v	DI:73ea	screen_pos	PlanarWords*
v	unique:100000dc:733f	screen_row	PlanarWords*
e	731b	SCREEN_ROW_BYTES
e	7322	SCREEN_TWO_ROWS
e	7348	BIT_REVERSE_TABLE
F	7449
r	PlaneWords	BX:plane0:w,CX:plane1:w,DX:plane2:w,BP:plane3:w
p	Pixels3*	SI	src
v	DX+CX:74a1	planes12	Planes12
v	DX+BX:7493	planes02	Planes02
v	DX+CX+BX:74ad	planes012	Planes012
v	BP+DX+CX+BX:74b0	result	PlaneWords
v	CX+BX:7470	planes01	Planes01
v	AX:745b	pixels	uint	source colours 2-3, colour 2, then the pixels of plane 2
v	CX:7449	plane1	uint
v	DX:745d	plane2	uint
v	DX:7459	colour_mask	uint	pixels of one source colour
v	BP:744d	plane3	uint
v	DI:7461	colour3	uint
v	AX:7481	plane2_pixels	uint
v	AX:74a9	plane2_source	uint
v	AX:748f	colour_pixels	uint
v	unique:00017100:7473	source_word	uint
F	74b1
r	PlaneWords	BX:plane0:w,CX:plane1:w,DX:plane2:w,BP:plane3:w
p	uint	BX	plane0
p	uint	CX	plane1
p	uint	DX	plane2
p	uint	BP	plane3
v	BP+DX+CX+BX:74e1	result	PlaneWords
v	AX:74c3	outline	uint
e	74b5	OUTLINE_UNCHANGED
F	74e3
r	Planes01	BX:plane0:w,CX:plane1:w
p	uint	AX	mask	pixels of this colour
p	uint	BX	plane0
p	uint	CX	plane1
v	CX+BX:74e7	result	Planes01
F	74e8
r	Planes012	BX:plane0:w,CX:plane1:w,DX:plane2:w
p	uint	AX	mask	pixels of this colour
p	uint	BX	plane0
p	uint	CX	plane1
p	uint	DX	plane2
v	DX+CX+BX:74ee	result	Planes012
F	74ea
r	Planes12	CX:plane1:w,DX:plane2:w
p	uint	AX	mask	pixels of this colour
p	uint	CX	plane1
p	uint	DX	plane2
v	DX+CX:74ee	result	Planes12
F	74ec
r	uint	CX
p	uint	AX	mask	pixels of this colour
p	uint	CX	plane1
F	74ef
r	Planes02	BX:plane0:w,DX:plane2:w
p	uint	AX	mask	pixels of this colour
p	uint	BX	plane0
p	uint	DX	plane2
v	DX+BX:74f3	result	Planes02
