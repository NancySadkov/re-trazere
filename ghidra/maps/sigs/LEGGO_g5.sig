# towns, shops, overland map, files, PAC decompression (96c8-ca2f)
F	96c8
r	void
v	unique:10000037:96ec	next_slot	-	
v	SS:96c7	stack_segment	-	
v	unique:10000012:96d5	buttons	-
F	96fc
r	void
v	BL:971a	slot	-	
v	unique:10000009:96fc	click_x	-	
v	DI:9710	hero	-	
F	9720
r	TownKeyResult	AL:command:TownCommand,SF:unknown:bool
p	ScanCode	AL	key	
v	SF+AL:9731	found	-	
v	SF+AL:972c	not_found	-	
v	BX:9720	index	-	
F	9732
r	void
F	9736
r	void
F	973a
r	void
F	973e
r	void
F	9742
r	void
v	unique:10000006:9742	pointer_row	-	
F	9754
r	void
p	TownCommand	AL	command	negative values are ignored
F	9758
r	void
p	ScanCode	AL	key	
v	unique:10000120:a16d	experience_low	-	
v	unique:00009a00:a173	number_at	-	
v	unique:00014a00:a24b	dst_at	-	
v	unique:00012300:a24b	src_at	-	
v	unique:00017000:a5bb	item	-	
v	unique:00015700:ac55	entry_at	-	
v	unique:00080a00:a1a9	training_price	-	
v	unique:00048c00:ab29	difference	-	
v	DX+DI:ac7f	cursor	-	
v	AL:adfd	byte_value	-	
v	AL:ac7f	song_word	-	
v	AX:aa30	amount	-	
v	AX:9a0c	text_pos	-	
v	CX:abda	index	-	
v	AX:ae04	site	uint	
v	DL:aaef	state_high	-	
v	CX:ac5e	new_state	-	
v	DX:ae00	count	-	
v	DX:9757	stale_dx	-	
v	BX:ace3	option	-	
v	BX:ab48	borrow	-	
v	BH:ab2c	zero	-	
v	BP:a5ca	category	-	
v	SI:9db0	text	-	
v	SI:9a7e	src	-	
v	DI:9757	stale_di	-	
v	SI:a1c5	field	-	
v	DI:9c90	druid_answer	-	
v	DI:980f	dst	-	
v	DI:9de1	garrison	-	
v	DI:9dcb	army	-	
v	DI:a5a7	hero	-	
v	CF:9a46	matched	-	
v	SF+DI+CX+SI:c4b2	nearby	-	
v	AX+CX+BX:b369	found_word	-	
v	DI+BX+AX:a60b	offer	-	
v	ZF+BP:a1cb	typed_common	-	
v	SF+BP+BX+CX:aacc	place	-	
v	SF+BP+BX+AX:9d9a	crystal	-	
v	ZF+BP:a1f0	typed_rest	-	
v	CF+AL:9fa0	page_start	-	
v	SI+SF+ZF:9bc0	riddle	-	
v	unique:00012300:a258	copy_src	-	
v	unique:00009a00:9b33	gold_at	-	
v	unique:00014a00:a275	copy_dst	-	
v	unique:00048c00:aa3f	missing_high	-	
v	unique:00014a00:a260	word_src	-	
v	unique:00014a00:a296	word_dst	-	
v	BP:a1cb	typed_length	-	
v	BP:a1f0	answer_length	-	
v	DI:c4b2	party_mob	-	
v	unique:00015700:9815	word_dst_2	-	
v	unique:00012300:a275	word_src_2	-	
v	AX:abe0	visited_site	-	
v	SF+AL:9758	key_result	-	
v	unique:00014a00:a27e	last_word_at	-	
v	unique:00012300:a296	rest_src	-	
v	unique:00014a00:a2a4	fill_at	-	
v	unique:00013000:9815	pair_src	-	second name for a value the decompiler splits off
v	unique:100002af:a2a6	buttons	-	
v	=QVar2	rumour_stage	-	export: the key of this value changes as soon as its name is stored
v	=SVar1	steed	-	export: the key of this value changes as soon as its name is stored
F	975b
r	void
p	TownCommand	AL	command	
p	bool	SF	no_command	set by the caller together with AL
v	DI:975a	stale_di	-	
v	DX:975a	stale_dx	-	
v	unique:1000011e:a16d	experience_low	-	
v	unique:00009a00:a173	number_at	-	
v	unique:00014a00:a24b	dst_at	-	
v	unique:00012300:a24b	src_at	-	
v	unique:00017000:a5bb	item	-	
v	unique:00015700:ac55	entry_at	-	
v	unique:00080a00:a1a9	training_price	-	
v	unique:00048c00:ab29	difference	-	
v	DX+DI:ac7f	cursor	-	
v	AL:adfd	byte_value	-	
v	AL:ac7f	song_word	-	
v	AX:aa30	amount	-	
v	AX:9a0c	text_pos	-	
v	CX:abda	index	-	
v	AX:ae04	site	uint	
v	DL:aaef	state_high	-	
v	CX:ac5e	new_state	-	
v	DX:ae00	count	-	
v	BX:ace3	option	-	
v	BX:ab48	borrow	-	
v	BH:ab2c	zero	-	
v	BP:a5ca	category	-	
v	SI:9db0	text	-	
v	SI:9a7e	src	-	
v	SI:a1c5	field	-	
v	DI:9c90	druid_answer	-	
v	DI:980f	dst	-	
v	DI:9de1	garrison	-	
v	DI:9dcb	army	-	
v	DI:a5a7	hero	-	
v	CF:9a46	matched	-	
v	SF+DI+CX+SI:c4b2	nearby	-	
v	AX+CX+BX:b369	found_word	-	
v	DI+BX+AX:a60b	offer	-	
v	ZF+BP:a1cb	typed_common	-	
v	SF+BP+BX+CX:aacc	place	-	
v	SF+BP+BX+AX:9d9a	crystal	-	
v	ZF+BP:a1f0	typed_rest	-	
v	CF+AL:9fa0	page_start	-	
v	SI+SF+ZF:9bc0	riddle	-	
v	unique:00012300:a258	copy_src	-	
v	unique:00009a00:9b33	gold_at	-	
v	unique:00014a00:a275	copy_dst	-	
v	unique:00048c00:aa3f	missing_high	-	
v	unique:00014a00:a260	word_src	-	
v	unique:00014a00:a296	word_dst	-	
v	BP:a1cb	typed_length	-	
v	BP:a1f0	answer_length	-	
v	DI:c4b2	party_mob	-	
v	unique:00015700:9815	word_dst_2	-	
v	unique:00012300:a275	word_src_2	-	
v	AX:abe0	visited_site	-	
v	unique:00014a00:a27e	last_word_at	-	
v	unique:00012300:a296	rest_src	-	
v	unique:00014a00:a2a4	fill_at	-	
v	unique:00013000:9815	pair_src	-	second name for a value the decompiler splits off
v	=QVar2	rumour_stage	-	export: the key of this value changes as soon as its name is stored
v	=SVar1	steed	-	export: the key of this value changes as soon as its name is stored
e	9b8d	SCENE_PICTURE_DIMS
e	9d37	ITEM_ORNATE_KEY
e	aac9	CORPSE_FIRST
F	9770
r	PartyLevel	AL:monster_level:b,AH:average:b
v	AX:9796	result	-	
v	AL:977f	level_sum	-	
v	CX:977a	heroes_left	-	
v	AX:9794	doubled	-	
v	DI:9777	hero	HeroRecord*	
F	97e8
r	void
v	AL+DX:97f2	digits	-	
F	9805
r	void
p	uint	CX	last_level	number of levels - 1
p	byte	DL	level_bonus	added to the monster level
p	DungeonId	BX	dungeon	
p	byte*	SI	tilesets	4 monster sprite file numbers per level
v	unique:00015700:9815	dst_at	-	
v	unique:00013000:9815	src_at	-	
v	unique:00017000:9830	byte_value	-	
v	DI:980f	dst	-	
v	CX:9813	words_left	-	
v	AH+AL:9805	party_level	-	
F	9875
r	void
p	uint	BX	exit_side	0-3 N,E,S,W
v	unique:00015700:98a0	word_at	-	
v	unique:00009a00:995e	door_at	-	
v	unique:00017000:9948	door_cell	-	
v	unique:00015700:98c7	dst_at	-	
v	CX:9897	count	-	
v	unique:00017100:98b2	record	-	
v	CH:98ee	zero	-	
v	CX:994b	objects_left	-	
v	BL:98e6	map_yx	-	
v	DI:989d	src	-	
v	SI:9933	door	-	
v	AL+DX:990a	digits	-	
v	DI:98c1	dst	-	
v	unique:00013000:98c7	copy_src	-	
v	unique:00015700:98cf	copy_dst	-	
v	BX:9944	object	-	
v	unique:00013500:98df	room_word	-	
v	unique:00013000:98cf	word_src	-	
v	unique:00015700:98d7	word_dst	-	
v	unique:00013000:98d7	word_src_2	-	
v	unique:00013000:98df	room_word_at	-	
F	9890
r	void
v	unique:00015700:98a0	word_at	-	
v	unique:00009a00:995e	door_at	-	
v	unique:00017000:9948	door_cell	-	
v	unique:00015700:98c7	dst_at	-	
v	CX:9897	count	-	
v	unique:00017100:98b2	record	-	
v	CH:98ee	zero	-	
v	CX:994b	objects_left	-	
v	BL:98e6	map_yx	-	
v	DI:989d	src	-	
v	SI:9933	door	-	
v	AL+DX:990a	digits	-	
v	DI:98c1	dst	-	
v	unique:00013000:98c7	copy_src	-	
v	unique:00015700:98cf	copy_dst	-	
v	BX:9944	object	-	
v	unique:00013500:98df	room_word	-	
v	unique:00013000:98cf	word_src	-	
v	unique:00015700:98d7	word_dst	-	
v	unique:00013000:98d7	word_src_2	-	
v	unique:00013000:98df	room_word_at	-	
F	997d
r	void
v	unique:00015700:99ac	dst_at	-	
v	unique:00013000:99ac	src_at	-	
v	DL:99cc	row	-	
v	CX:99a9	count	-	
v	SI:99a6	src	-	
v	DH:99ca	column	-	
v	SI:99fa	dst	-	
v	unique:00015700:99b4	copy_dst	-	
v	unique:00013000:99b4	copy_src	-	
v	unique:00015700:99bc	word_dst	-	
v	unique:00013000:99bc	word_src	-	
v	unique:00015700:99c5	clear_dst	-	
F	9aaa
r	void
v	unique:1000002f:9adc	buttons	-	
v	unique:1000002d:9ae2	key	-	
v	unique:10000032:9ab1	ticks_left	-	
v	unique:10000033:9ac8	frame_ticks	-	
F	9bf3
r	RiddleResult	ZF:cancelled:bool,SF:correct:bool,SI:typed:char*
p	char*	SI	question	
p	char*	DI	answer	lower case word ended by 0; first byte FFh = do not check
v	BX:9c05	index	-	
v	AL:9bf2	checked	-	
v	SI:9c1e	typed_text	-	
v	SI+SF+ZF:9a02	unchecked	-	
v	DI:9bfb	text_pos	-	
v	SI+SF+ZF:9c40	result	-	
v	ZF+BP:9c1a	typed	-	
v	ZF:9c2b	matched	-	
F	9c41
r	bool	ZF
p	char*	SI	typed	
p	char*	DI	word	lower case, ended by 0
v	unique:00009a00:9c52	letter	-	
v	unique:00003500:9c58	typed_letter	-	
v	BX:9c41	pos	-	
F	9e32
r	void
p	uint	AX	state	new menu_state
p	char*	SI	text	
v	DI:9e31	stale_di	-	
F	9e3b
r	void
p	TownCommand	AL	command	
p	uint	CX	state	menu_state
v	unique:00017100:9ee2	gold_low	-	
v	unique:00017000:9ea4	price	-	
v	unique:10000069:9e3b	chosen_steed	-	
v	unique:00048c00:9eec	borrow	-	
v	unique:00017100:9ee8	donation	-	
v	unique:00017100:9ee5	gold_high	-	
v	DI:9e3a	stale_di	-	
v	CX:9efe	men	-	
v	AH:9e3a	stale_ah	-	
v	AX:9ecd	donation_index	-	
v	AX+CX+BX:b369	found_word	-	
v	DI:9edf	hero	-	
v	unique:00048c00:9eb3	horse_borrow	-	
F	9f8a
r	void
p	uint	DX	page	1-based
v	unique:1000003c:9fb1	known	-	
v	DX+DI:9fe7	cursor	-	
v	DI:9fb1	text_pos	-	
v	DI:9f89	stale_di	-	
v	BX:9fc7	rune_offset	-	
v	CX:9fc9	lines_left	-	
v	CF+AL:9fa0	page_start	-	
F	9ff9
r	RunePageStart	AL:first_rune:Rune,CF:more_pages:bool
p	uint	DX	page	1-based
v	CX:a006	lines_left	-	
v	CF+AL:a032	result	-	
v	CF:a013	more	-	
v	BX:9ff9	rune_offset	-	
v	CF:a025	lines_full	-	
F	a033
r	void
p	uint	AX	command	TownCommand
p	uint	CX	state	menu_state
v	unique:10000077:a0e6	rune	-	
v	unique:00048c00:a0f9	borrow	-	
v	DI:a032	stale_di	-	
v	BX:a068	rune_offset	-	
v	DX:a044	page_or_text	-	
v	CH:a03d	page_now	-	
v	AX+CX+BX:b369	found_word	-	
v	DI:a0e6	hero	-	
F	a2b2
r	TextInput	BP:length:uint,ZF:cancelled:bool
p	uint	CX	max_length	
p	TextField*	SI	field	
v	unique:10000051:a2c5	buttons	-	
v	unique:1000004e:a2f9	key	-	
v	BL:a344	character	-	
v	DL:a366	lower_case	-	
v	ZF+BP:a325	cancelled_result	-	
v	BP:a31d	length	-	
v	ZF+BP:a36e	entered_result	-	
v	BP:a32a	new_length	-	
v	DI:a2b1	stale_di	-	
v	unique:10000052:a2d1	clicked	-	
v	unique:10000053:a317	click_state	-	
F	a36f
r	void
v	DI:a36e	stale_di	-	
v	AX:a445	hero_index	-	
e	a3a5	RECLOTHE_FRAME_DIMS
F	a3b9
r	void
p	TownCommand	AL	command	
p	uint	CX	state	menu_state
v	unique:00015700:a42e	dst_at	-	
v	unique:00013000:a42e	src_at	-	
v	AL:a4c3	roll	-	
v	AL:a4ad	byte_value	-	
v	AL:a404	set_index	-	
v	DX:a497	gold_high	-	
v	CH:a3c0	state_high	-	
v	CX:a4aa	count	-	
v	AX:a4ce	amount	-	
v	DI:a47b	trainee	HeroTrainingView*	
v	SI:a414	src	-	
v	BL:a3c2	page_left	-	
v	DX+DI:a4f3	cursor	-	
v	AX+CX+BX:b369	found_word	-	
v	DI:a4e8	text_pos	-	
v	DI:a480	payer	-	
v	unique:00009a00:a4bc	attribute_base_at	-	
v	DI:a41e	dst	-	
v	unique:100000b5:a3b9	hero_index	-
F	a61a
r	SellOffer	AX:price:uint,BX:slot:uint,DI:hero:HeroRecord*
v	unique:1000003f:a61a	slot_state	-	
v	unique:00017000:a62f	item	-	
v	AX:a64f	price	-	
v	AX:a632	seed	-	
v	SI:a655	stock_offset	-	
v	BX:a61f	slot_or_price	-	
v	CF:a65d	more	-	
v	DI:a62a	hero	-	
F	a669
r	uint	AX
p	uint	BX	item	Item number
v	unique:10000015:a69d	thirty_second_low	-	
v	unique:00017100:a67d	base_price	-	
v	AX:a66b	seed	-	
v	AL:a672	day_roll	-	
v	DX:a69f	price_fraction	-	
v	AX:a674	steps_left	-	
v	CF:a69f	borrow	-	
v	SI:a68d	surcharge	-	
F	a6aa
r	void
p	TownCommand	AL	command	
p	uint	CX	state	menu_state
v	CX:a7af	lines_left	-	
v	CL:a6b8	page	-	
v	AX:a7b2	index	-	
v	AX:a6eb	entry_or_gold	-	
v	DI:a6a9	stale_di	-	
v	SI:a791	text	-	
v	BX:a7da	item_offset	-	
v	CH:a6b1	state_or_item	-	
v	AX+CX+BX:a7ee	found_word	-	
v	DI+BX+AX:a73b	offer	-	
v	DI:a79e	text_pos	-	
v	DI:a6fb	hero	-	
v	DX+DI:a7f7	cursor	-	
v	unique:00048c00:a70b	borrow	-	
v	unique:00017100:a73e	gold_high	-	
v	unique:00017000:a6f7	item	-	
F	a775
r	void
v	unique:00017000:a80b	second_word	-	
v	unique:00017000:a7ba	stock_item	-	
v	BX:a7da	item_offset	-	
v	CX:a7af	lines_left	-	
v	AX:a7b2	entry	-	
v	DX+DI:a7f7	cursor	-	
v	AX+CX+BX:a7ee	found_word	-	
v	DI:a79e	text_pos	-	
v	DI:a774	stale_di	-	
v	SI:a791	text	-	
F	a844
r	void
v	unique:00015700:a8cb	entry_at	-	
v	AL:a888	roll	-	
v	unique:00017100:a881	price_cap	-	
v	AX:a845	price	-	
v	CX:a885	count	-	
v	BX:a8bc	stock_offset	-	
v	BX:a875	stage	uint	
v	DI:a972	entry	-	
v	BP:a891	category	-	
v	CF:a8c4	more	-	
v	ES:a85f	data_segment	-	
v	unique:00015700:a98b	price_at	-	
v	#7df3fdeccf8:a88d	item_number	-	second name for a value the decompiler splits off
e	a867	ITEM_DAGGER
F	a8d5
r	void
v	unique:00015700:a967	entry_at	-	
v	AL:a919	roll	-	
v	unique:00017100:a912	price_cap	-	
v	AX:a8d6	price	-	
v	CX:a916	count	-	
v	AX:a91e	item_index	-	
v	BP:a937	category	-	
v	BX:a90d	stage	uint	
v	ES:a8f0	data_segment	-	
v	DI:a972	entry	-	
v	CF:a960	more	-	
v	unique:00015700:a98b	price_at	-	
e	a8f8	ITEM_HORN
e	a8fe	ITEM_MIXING_BOWL
F	a9ea
r	uint	AX
v	AX:a9f1	seed	-	
v	AL:a9f4	surcharge	-	
F	ae40
v	DL:ae88	menu_index	-	export: Ghidra does not keep a name for this value
r	void
p	uint	BX	slot	0 the site itself, 1-4 its shops
v	unique:00015700:af95	map_at	-	
v	unique:00017000:afa1	item	-	
v	DX:ae81	index	-	
v	BL:aeef	y_or_icon	-	
v	BL:ae8d	mirror_y	-	
v	SI:af8b	shown_slot	-	
v	BP:ae3f	stale_bp	-	
v	DI:af74	screen_x	-	
v	DI:aedf	slot_index	-	
v	DI:af88	map_dst	-	
v	DI:af78	hero	-	
v	DX+DI:af6e	cursor	-	
v	AL:aff8	hero_index	byte	
F	ae73
v	DL:ae88	menu_index	-	export: Ghidra does not keep a name for this value
r	void
v	unique:00017000:afa1	item	-	
v	unique:00015700:af95	map_at	-	
v	DX:ae81	index	-	
v	BL:ae8d	mirror_y	-	
v	BP:ae72	stale_bp	-	
v	BL:aeef	y_or_icon	-	
v	DI:aedf	slot_index	-	
v	SI:af8b	shown_slot	-	
v	DI:af78	hero	-	
v	DI:af74	screen_x	-	
v	DX+DI:af6e	cursor	-	
v	DI:af88	map_dst	-	
v	AL:aff8	hero_index	byte	
e	ae9f	SLOT_CORNER_DIMS
e	aece	SLOT_CORNER_DIMS
F	af14
r	void
v	unique:00015700:af95	map_at	-	
v	AL:afcd	icon	-	
v	unique:00017000:afa1	item	-	
v	CX:af92	index	-	
v	BP:af13	stale_bp	-	
v	SI:af8b	shown_slot	-	
v	BP:af9a	slot_index	-	
v	DI:af74	screen_x	-	
v	DI:af13	stale_di	-	
v	DI:af88	map_dst	-	
v	DI:af78	hero	-	
v	DX+DI:af6e	cursor	-	
v	AL:aff8	hero_index	byte	
F	b00d
r	uint	CX
p	byte	AL	hero_index	
p	uint	CX	x	
v	DI:b010	hero	-	
e	b04c	TOWN_PORTRAIT_DIMS
F	b05b
r	void
v	unique:00017100:b078	name_words	-	
v	unique:00017000:b067	held	-	
v	BX:b083	text_index	-	
v	AH:b086	second_word	-	
v	DI:b05b	hero	-	
F	b097
r	void
v	unique:00012300:b0bc	command_at	-	
v	unique:00009a00:b244	gold_at	-	
v	unique:00014a00:b0bc	line_at	-	
v	unique:00012300:b127	shop_at	-	
v	DX+DI:b1bd	reagent_cursor	-	
v	DX+DI:b12b	shop_cursor	-	
v	AL:b1a5	byte_value	-	
v	unique:1000015e:b097	scene	-	
v	AX:b1dc	stage_or_gold	-	
v	AX:b0d4	site	uint	
v	DX:b096	stale_dx	-	
v	CX:b0b9	count	-	
v	BP:b22e	staff_owner	-	
v	BL:b178	stage	-	
v	SI:b108	shop	-	
v	SI:b0b2	command	-	
v	DI:b0b6	hero_or_line	-	
v	CF:b1a5	sold_here	-	
v	DI:b0fd	text_pos	-	
v	SF+BP+BX+AX:b2b7	crystal	-	
v	SF+BP+BX+CX:b281	place	-	
F	b09a
r	void
v	unique:00012300:b0bc	command_at	-	
v	unique:00009a00:b244	gold_at	-	
v	unique:00014a00:b0bc	line_at	-	
v	unique:00012300:b127	shop_at	-	
v	unique:1000014c:b09a	scene	-	
v	DX+DI:b12b	cursor	-	
v	AX:b0d4	site	uint	
v	AL:b1a5	byte_value	-	
v	CX:b0b9	count	-	
v	AX:b1dc	stage_or_gold	-	
v	BL:b178	stage	-	
v	DX:b099	stale_dx	-	
v	SI:b0b2	command	-	
v	BP:b22e	staff_owner	-	
v	SI:b108	shop	-	
v	DI:b0fd	text_pos_2	-	
v	SF+BP+BX+CX:b281	place	-	
v	CF:b1a5	sold_here	-	
v	SF+BP+BX+AX:b2b7	crystal	-	
v	DI:b0b6	hero_or_line	-	
F	b2c5
r	PowerCrystalPlace	AX:item:uint,BX:slot:uint,BP:hero:HeroRecord*,SF:missing:bool
v	SF+BP+BX+AX:b2d9	result	-	
v	SF+BP+BX+CX:b2cf	place	-	
v	DX:b2c5	crystal	-	
F	b2da
r	PartyItemPlace	CX:hero_index:uint,BX:slot:uint,BP:hero:HeroRecord*,SF:missing:bool
p	Item	AL	item	
v	BX:b2e2	slot	-	
v	CX:b2df	heroes_left	-	
v	SI:b2dc	hero	HeroRecord*	
F	b2fa
r	void
p	byte far*	ES:DI	colours	6 logical colours
v	BX:b303	index	-	
F	b312
r	void
F	b329
r	uint	AX
v	BX:b33b	place_sum	-	
v	AL:b34a	roll	-	
v	BX:b341	rounds	-	
F	b352
r	void
v	AX+CX+BX:b369	found_word	-	
v	DI:b351	stale_di	-	
e	b354	W_NO_CREDIT
F	b358
r	void
p	Word	AL	word	
p	byte	CL	row	
p	byte	CH	colour	
v	AX+CX+BX:b369	found_word	-	
v	DI:b357	stale_di	-	
F	b37e
r	void
p	byte	AL	word	index into item_word_list
p	byte	CL	row	
p	byte	CH	colour	
v	AX+CX+BX:b38d	found_word	-	
v	DI:b37d	stale_di	-	
F	b3a0
r	void
p	SceneId	BX	scene	
v	unique:00013000:b3d7	src_at	-	
v	CX:b3d4	count	-	
v	unique:00015700:b3d7	dst_at	-	
v	DI:b3d1	dst	-	
v	SI:b3d7	colours_src	-	
F	b3b3
r	void
p	SceneId	BX	scene	
p	uint	SI	border_offset	in segment 29f4
p	uint	DI	colour_index_base	
v	unique:00013000:b3d7	src_at	-	
v	CX:b3d4	count	-	
v	unique:00015700:b3d7	dst_at	-	
v	DI:b3d1	dst	-	
v	SI:b3d7	colours_src	-	
e	b3e4	FRAME_CORNER_DIMS
e	b3fd	FRAME_EDGE_H_DIMS
e	b409	FRAME_EDGE_H_DIMS
e	b426	FRAME_EDGE_V_DIMS
e	b430	FRAME_EDGE_V_DIMS
e	b449	SCENE_RIGHT_IMAGE_DIMS
F	b455
r	void
p	SceneId	BX	scene	bits 0-3 become current_scene
p	uint	SI	packed_offset	in save_block_segment
v	unique:00011600:b48a	list_offset	-	
v	unique:1000002b:b46f	scene_segment	-	
v	unique:00013000:b491	entry_at	-	
v	AX:b48d	initial_animation	-	
v	AL:b492	animation_high	-	
F	b4a0
r	void
p	uint	AX	animation	0-31
v	unique:00017000:b4c4	animation_bit	-	
v	unique:00009a00:b517	active_at	-	
v	BX:b4e1	mask_index	-	
v	unique:00017100:b4d6	table_offset	-	
v	DI:b503	free_entry	ActiveAnim*	
F	b522
r	void
v	unique:00017100:b572	table_offset	-	
v	unique:00017100:b545	chance_offset	-	
v	unique:00017100:b5ce	pictures_offset	-	
v	AL:b537	animation	-	
v	AX:b58a	frame	-	
v	AL:b54d	chance_roll	-	
v	DX:b60b	script_or_dims	-	
v	CX:b5bd	anim_id	-	
v	SI:b559	entry	ActiveAnim*	
v	BP:b55c	kept_entry	ActiveAnim*	
v	DI:b5f3	frame_rect	SceneFrameRect*	
v	DI:b5b9	script_pos	-	
v	CX+AX:b60f	pixel	-	
v	ES:b566	data_segment	-	
v	unique:100000ad:b537	scene_segment	-	
v	unique:100000c7:b55e	loop_segment	-	
e	b531	SCENE_PICTURE_DIMS
F	b63b
r	void
v	CX:b674	mobs_left	-	
v	DI:b671	mob	MapMob*	
F	b68c
r	void
v	AX:b6cd	last_two_shops	-	
v	unique:00017000:b6ad	type	-	
v	BX:b6dc	set_offset	-	
v	CX:b6c8	first_two_shops	-	
v	DI:b69c	site	-	
v	SI:b6a3	shops_offset	-	
F	b6f7
r	void
v	unique:00015700:b724	dst_at	-	
v	unique:00013000:b724	src_at	-	
v	CX:b721	words_left	-	
v	unique:1000006c:b70f	packed_segment	-	
v	SI:b71f	src	uint
v	CX:b726	picture_bytes	-	
v	DI:b738	dst	uint	
v	unique:00015700:b738	copy_dst	-	
v	unique:00013000:b738	copy_src	-	
F	b765
r	void
v	unique:00013000:b7d2	src_at	-	
v	unique:00078d00:b808	palette_call	-	
v	unique:00015700:b7d2	dst_at	-	
v	CX:b7cf	words_left	-	
v	SI:b7c2	src	uint
v	BX:b7cc	planes_left	-	
v	DI:b7c9	dst	-	
v	#10016a5907e:b84b	dac_call	-	
v	unique:1000004f:b7b4	saved_segment	-	
e	b7fc	PALETTE_COLOURS
e	b811	PALETTE_BLOCK
e	b823	PALETTE_HIGH_DAC
e	b826	PALETTE_BLOCK
e	b836	VIDEO_EGA_FIRST
F	b860
r	void
v	unique:00014a00:b87e	dst_at	-	
v	unique:00012300:b875	road_at	-	
v	AH:b873	blocked	-	
v	unique:1000001c:b860	work_segment	-	
v	SI:b86a	road_bits	-	
v	CX:b870	cells_left	-	
v	DI:b86d	dst	uint	
F	b882
v	unique:10000277:b88e	saved_segment	-	export: Ghidra does not keep a name for this value
r	void
v	unique:10000058:b8e9	key	-	
v	unique:00017100:b917	node_y	-	
v	unique:00015700:b8ae	dst_at	-	
v	unique:00013000:b8ae	src_at	-	
v	CX:b8ab	words_left	-	
v	unique:1000005f:b94b	ticks_left	-	
v	unique:1000005b:b888	buttons	-	
v	DI:b8a6	dst	uint
v	SI:b89e	src	uint
v	BX:b8a8	planes_left	-	
v	DX:b8b7	node	-	
v	SS:b881	stack_segment	-	
v	ES:b8a4	dst_segment	-	
v	unique:1000005c:b8f6	clicked	-	
v	unique:1000005d:b945	click_state	-	
v	DX:b8fe	clicked_node	-
#	
F	b956
r	void
v	unique:10000005:b956	key	-	
F	b969
r	void
v	AL:b97e	countdown	-	
F	b9b2
r	void
p	char*	SI	text	control string (print_control_string)
v	unique:00015700:b9f7	dst_at	-	
v	unique:00013000:b9f7	src_at	-	
v	CX:b9f4	words_left	-	
v	AX:b9ee	planes_left	-	
v	DX:b9e5	last_row	-	
v	DL:b9c8	rows_used	-	
v	SI:b9e8	src	uint	
v	DX:b9ff	rows_left	-	
v	DI:b9f4	dst	uint	
v	SI:b9f4	plane_src	uint	
v	DI:b9f4	dst_next	-	second name for a value the decompiler splits off
F	b9b6
r	void
p	byte*	SI	message	word token text (print_message)
v	unique:00015700:b9f7	dst_at	-	
v	unique:00013000:b9f7	src_at	-	
v	CX:b9f4	words_left	-	
v	AX:b9ee	planes_left	-	
v	DX:b9e5	last_row	-	
v	DL:b9c8	rows_used	-	
v	SI:b9e8	src	uint	
v	DX:b9ff	rows_left	-	
v	DI:b9f4	dst	uint	
v	SI:b9f4	plane_src	uint	
v	DI:b9f4	dst_next	-	second name for a value the decompiler splits off
F	ba54
r	void
v	CF:ba60	expired	-	
v	unique:10000015:ba7e	row_offset	-	
F	ba8b
r	void
v	unique:00009a00:bb89	garrison_at	-	
v	unique:00009a00:baa9	timer_at	-	
v	unique:00017100:bb2a	garrison	-	
v	unique:00017100:bb01	node_y	-	
v	DL:bbc0	attackers_low	-	
v	CX:ba93	mobs_left	-	
v	DX:bba2	men	-	
v	DX:bb72	garrison_left	-	
v	BL:baf5	men_or_node	-	
v	SF+DX+BX:bb35	round	-	
F	bc04
r	SiegeRound	BX:garrison:int,DX:attackers:int,SF:attackers_destroyed:bool
p	int	BX	garrison	
p	int	DX	attackers	
p	MapMob*	DI	mob	
v	AX:bc17	attack_roll	-	
v	AX:bc0a	defence_roll	-	
v	SF+DX+BX:bc2a	result	-	
v	DX:bc1e	attackers_left	-	
F	bc2b
r	uint	AX
v	AL:bc45	roll	-	
v	BX:bc48	rounds	-	
F	bc2e
r	uint	AX
p	byte	AL	day	
v	AL:bc45	roll	-	
v	BX:bc48	rounds	-	
F	bc4f
r	void
v	AX:bc56	direction	-	
v	unique:00017100:bca9	node_xy	-	
v	AH:bcad	node_y_high	-	
v	AX:bc6f	phase	-	
v	BX:bc7e	picture	-	
v	BL:bc9d	node_yx	-	
v	BX:bca7	node_offset	-	
F	bccb
r	void
v	AL:bd47	growth	-	
v	CX:bcf4	men_or_mob	-	
v	AX:bce1	dice	-	
v	BX:bcfa	site_kind	-	
v	DH:bcee	high_byte	-	
v	SI:bcdb	index	-	
F	bd58
r	void
v	unique:00017000:bddf	keep_node	-	
v	AL:bdf5	node_yx	-	
v	unique:10000053:bd58	work_segment	-	
v	AX:be0a	node_coordinate	-	
v	AX:bd89	offset	-	
v	DX:be4b	men	-	
v	DX:be48	wanted	-	
v	BX:bd74	keep_offset	-	
v	BX:bd70	keep	-	
v	BP:bdac	priority	-	
v	BH:bdae	zero	-	
v	SI:be03	value	-	
v	SI:bd6a	keep_index	-	
v	DI:bd8e	patrol	MapMob*	
v	unique:00017100:be05	node_x	-	
v	DX:bdd6	dest_cell	GridXY	
v	DX:bdf0	keep_cell	GridXY	
F	be8e
r	FreeArmySlot	CX:slot:uint,DI:army:MapMob*,ZF:is_first:bool,SF:none_free:bool
v	CX:bea0	slot	-	
v	CX:be91	slots_left	-	
v	DI:be8e	army	MapMob*	
F	bea4
r	void
v	AX:bec5	rounds_left	-	
v	SF+ZF+DI+CX:bec8	free_slot	-	
F	bee5
r	byte	DH
p	byte	DH	nothing_spawned	returned unchanged when no army appears, else 0
p	uint	ES	work_segment	
v	unique:00080400:bf1c	level	-	
v	unique:00017100:bf95	node_coordinate	-	
v	AX:bf40	site_cell	GridXY	
v	unique:10000024:bfd3	byte_value	-	
v	AX:bfbf	random_cell	GridXY	
v	AL:bf88	node_or_roll	-	
v	AX:bfda	dice	-	
v	AX:bf23	slot_or_strength	-	
v	BX:bf5d	node_offset	-	
v	CX:bf9c	coordinate	-	
v	SI:beed	site	-	
v	BP:beff	men	-	
v	SF+ZF+DI+CX:bee5	free_slot_result	-	
v	DI:bee5	army	-	
v	unique:00017000:bf2f	site_node_xy	-	
F	bfea
r	void
v	AX:c074	dest_cell	GridXY	
v	AL:c038	roll	-	
v	CX:bff2	mobs_left	-	
v	AX:c03b	target_site	-	
v	SI:c055	site_offset	-	
F	c084
r	void
p	MapMob*	DI	mob	
v	DL:c260	wait_or_strength	-	
v	BL:c220	node	-	
v	DX:c11a	distance	-	
v	BX:c08d	site_or_value	-	
v	BX:c087	smaller	-	
v	BP:c1ba	offset	-	
v	unique:00017100:c0d0	node_coordinate	-	
v	unique:00085f00:c0f2	route_low	-	
v	unique:00017100:c0ed	route_last	-	
v	AX:c097	new_cell	-	
v	AL:c093	new_x	-	
v	unique:10000230:c0b6	work_segment	-	
v	#27fc31b89f3:c097	new_y	-	
F	c26f
v	SI:c2cf	queue_pos	-	export: Ghidra does not keep a name for this value
r	byte	CH
p	MapMob*	DI	mob	
v	unique:00013000:c295	src_at	-	
v	unique:00017100:c273	start	-	
v	unique:00015700:c295	dst_at	-	
v	unique:00085f00:c2fb	shifted	-	
v	unique:00017100:c276	goal	-	
v	unique:100002f9:c2cf	other_start	-	
v	unique:100002df:c26f	work_segment	-	
v	AX:c2f3	route2	-	
v	AL:c2c4	first_direction	-	
v	CX:c2f2	steps	-	
v	CX:c292	node	-	
v	DH:c34e	distance	-	
v	DX:c2f7	route0	-	
v	BX:c310	direction	-	
v	BX:c297	avoid	-	
v	BP:c2f5	route1	-	
v	BH:c2ec	zero	-	
v	SI:c2ab	queue_head	uint	
v	SI:c28f	src	uint	
v	DI:c28c	dst	uint	
v	DI:c2cf	queue_tail	-	
v	ZF+DI:c2d9	expansion	-	
v	CF:c327	carry	-	
v	unique:00085f00:c329	padded	-	
v	#3fadfe6ae7:c2cf	next_start	-	
F	c271
v	SI:c2cf	queue_pos	-	export: Ghidra does not keep a name for this value
r	byte	CH
p	byte	BL	avoid_cell	y*16+x, 0 none
p	MapMob*	DI	mob	
v	unique:00013000:c295	src_at	-	
v	unique:00017100:c273	start	-	
v	unique:00015700:c295	dst_at	-	
v	unique:00085f00:c2fb	shifted	-	
v	unique:00017100:c276	goal	-	
v	unique:100002f5:c2cf	other_start	-	
v	unique:100002db:c271	work_segment	-	
v	AX:c2f3	route2	-	
v	AL:c2c4	first_direction	-	
v	CX:c2f2	steps	-	
v	CX:c292	node	-	
v	DH:c34e	distance	-	
v	DX:c2f7	route0	-	
v	BH:c2ec	zero	-	
v	BX:c310	direction	-	
v	SI:c28f	src	uint	
v	BP:c2f5	route1	-	
v	SI:c2ab	queue_head	uint	
v	DI:c2cf	queue_tail	-	
v	DI:c28c	dst	uint	
v	CF:c327	carry	-	
v	ZF+DI:c2d9	expansion	-	
v	unique:00085f00:c329	padded	-	
v	#3fadfe6ae7:c2cf	next_start	-	
F	c359
r	RouteExpansion	DI:queue_tail:uint,ZF:goal_reached:bool
p	uint	AX	cell	low byte x, high byte y
p	byte	CL	goal_cell	y*16+x
p	byte	DL	first_direction	
p	byte	BH	zero	always 0
p	uint far*	ES:DI	queue_tail	
v	AH:c360	y	-	
v	unique:00017000:c36c	roads	-	
v	DX:c3ae	new_node	-	
v	DL:c38f	new_x	-	
v	BX:c37c	road	-	
v	DH:c398	new_y	-	
v	BH:c3ae	zero_high	-	
v	BX:c3d0	direction	-	
v	ZF+DI:c3dc	result	-	
v	ZF:c3d7	reached	-	
v	DI:c359	queue_end	-	
v	ES:c359	queue_segment	-	
F	c3dd
r	void
v	CX:c3e2	mobs_left	-	
v	AX:c414	smaller	-	
v	BX:c416	target_x	-	
v	CX:c414	mob_x	-	
v	SF+DL:c41e	direction	-	
v	DI:c3e5	mob	-	
F	c43e
r	void
v	AL:c468	byte_value	-	
v	unique:00015700:c4a3	dst_at	-	
v	CX:c453	army_index	-	
v	AX:c4c4	reserve	-	
v	DI:c49a	dst	-	
v	BX:c48a	count	-	
v	DI:c4b2	party	-	
v	SF+DI+CX+SI:c43e	nearby	-	
v	CF:c4a5	load_failed	-	
v	AH+AL:c44e	party_level	-	
F	c4e7
r	NearbyArmy	SI:army:MapMob*,CX:slots_left:uint,DI:party:MapMob*,SF:found:bool
v	CX:c4e6	slots_left	-	
v	AX:c50f	distance_x	-	
v	BP:c518	distance_y	-	
v	SF+DI+CX+SI:c52b	result	-	
v	SF:c4fb	near	-	
v	SI:c4e6	army	-	
F	c52c
r	void
v	SI:c547	picture	uint	
v	DI:c531	site	-	
F	c5a8
r	void
p	uint	DX	node	low byte x, high byte y; 0 none
v	DL:c5b5	cell	-	
v	unique:00017100:c5dc	garrison	-	
v	DI:c5a7	stale_di	-	
v	BX:c5bb	site	-	
e	c587	W_ST
e	c594	W_DJINUARY
e	c5ea	W_BARELY
F	c618
r	uint	DX
v	unique:1000001b:c61a	map_y	-	
v	unique:10000019:c62a	map_x	-	
v	AL:c65a	node_x	-	
v	unique:10000029:c618	hitmap_segment	-	
v	AX:c63e	planes	-	
v	AL:c661	node_y	-	
v	DX:c618	mask_or_node	-	
F	c667
r	byte	AL
p	uint	BX	pixel_mask	
p	uint far*	ES:SI	planes	4 plane words
v	CX:c66b	mask	-	
v	ZF:c66d	pixel	-	
v	SI:c667	plane_words	-	
v	ES:c667	plane_segment	-	
F	c68d
r	void
v	unique:00013000:c6c4	entry_at	-	
v	unique:10000025:c6cd	mob_index	-	
v	unique:00015700:c6ad	entry_dst	-	
v	AX:c6cb	picture	-	
v	AL:c6d8	keep_index	-	
v	CX:c69d	count	-	
v	AX:c6ef	mob_offset	-	
v	SI:c6bb	entry	-	
v	SI:c697	mob_or_pictures	-	
v	DI:c69a	list_end	-	
e	c701	MOB_PICTURE_DIMS
F	c712
r	void
v	AL:c718	byte_value	-	
v	CL:c73a	column	-	
v	SI:c737	pictures	-	
F	c752
r	void
p	byte	AL	flicker_frame	
p	byte	CL	column	byte offset in the sky bar
v	SI:c751	pictures	-	
e	c770	SKY_PART_DIMS
F	c785
r	void
p	uint	AX	minutes	
v	AX:c790	minute	-	
F	c7a5
r	void
F	c82b
r	DosOpenResult	BX:handle:uint,CF:failed:bool
p	char*	DX	name	
v	unique:00078d00:c82e	dos_call	-	
v	CF+BX:c832	result	-	
v	AX:c82e	dos_handle	-	
v	CF:c82e	dos_failed	-	
F	c833
r	bool	CF
p	uint	BX	handle	
p	uint	CX	byte_count	
p	uint	DX	buffer	
v	unique:00078d00:c835	dos_call	-	
v	CF:c835	dos_failed	-	
v	AL:c832	stale_al	-	
F	c838
r	bool	CF
p	uint	BX	handle	
v	AL:c837	stale_al	-	
v	CF:c83a	dos_failed	-	
v	unique:00078d00:c83a	dos_call	-	
F	c840
r	bool	CF
p	char*	DX	name	
p	uint	BP	dest_offset	in save_block_segment
v	CF:c84a	failed	-	
F	c84c
r	bool	CF
p	char*	DX	name	
v	unique:00078d00:c893	bios_call	-	
v	CX:c853	delay_or_count	-	
v	unique:1000001d:c880	segment_bits	-	
v	AX:c880	segment_or_status	-	
v	CF:c87c	read_failed	-	
v	CF:c883	close_failed	-	
v	DH:c86e	name_or_buffer_high	-	
v	CF+BX:c86e	opened	-	
F	c84f
r	bool	CF
p	uint	AX	dest_segment	
p	char*	DX	name	
v	unique:00078d00:c893	bios_call	-	
v	DH:c86e	name_or_buffer_high	-	
v	unique:1000001d:c880	segment_bits	-	
v	CF:c883	close_failed	-	
v	CF+BX:c86e	opened	-	
v	CF:c87c	read_failed	-	
v	CX:c853	delay_or_count	-	
F	c853
r	bool	CF
p	char*	DX	name	
p	byte far*	ES:BP	dest	
v	unique:00078d00:c893	bios_call	-	
v	unique:10000025:c880	segment_bits	-	
v	AX:c880	segment_or_status	-	
v	CF:c87c	read_failed	-	
v	CF:c883	close_failed	-	
v	DH:c86e	name_or_buffer_high	-	
v	CF+BX:c86e	opened	-	
v	CX:c853	delay_or_count	-	
F	c8c6
r	bool	CF
v	CF:c8ed	failed	-	
v	AL+DX:c8e1	digits	-	
F	c8d7
r	LoadedScene	BP:next_offset:uint,CF:failed:bool
p	byte	BL	scene_file	number in the file name
v	CF:c8ed	failed	-	
v	AL+DX:c8e1	digits	-	
v	BP:c8f3	next_offset	-	
v	CF+BP:c8f7	result	-	
F	c8da
r	LoadedScene	BP:next_offset:uint,CF:failed:bool
p	byte	BL	scene_file	number in the file name
p	uint	BP	dest_offset	in save_block_segment
v	AL+DX:c8e1	digits	-	
v	CF+BP:c8f7	result	-	
v	CF:c8ed	failed	-	
F	c8f8
r	bool	CF
v	CX:c93d	slots_left	-	
v	unique:00012300:c945	shop_at	-	
v	DI:c931	loaded_page	-	
v	CF:c95c	failed	-	
v	SI:c92d	shop	-	
v	CF+BP:c90c	loaded	-	
F	c95e
r	void
p	char*	DX	name	
p	byte far*	ES:DI	dest	
F	c96f
r	void
p	uint	SI	packed_offset	in save_block_segment
p	byte far*	ES:DI	dest	
F	c976
v	unique:00012300:c9a8	code_ptr	-	export: Ghidra does not keep a name for this value
r	void
p	byte far*	ES:DI	dest	
v	unique:00012400:c988	count_low	-	
v	unique:00012300:c9a1	code_src	-	
v	s-6	dst_offset	-	
v	AX:c99b	pair_count	-	
v	unique:00014a00:c9a1	dst_at	-	
v	unique:00012800:c97d	header	-	
v	DX:c98e	codes_left	-	
v	CX:c9a1	bytes_left	-	
v	ES:c9ba	dest_segment	-	
v	ES:c994	table_segment	-	
v	DI:c9a3	dst	uint	
v	DI:c9aa	table_dst	uint	
v	DI:c9a1	length_or_code_dst	-	
v	unique:00014a00:c9a8	first_dst	-	
v	unique:00014a00:c9a8	byte_dst	-	second name for a value the decompiler splits off
F	c97d
v	unique:00012300:c9a1	code_ptr	-	export: Ghidra does not keep a name for this value
r	void
p	uint	SI	packed	in DS, which is not the data segment
p	byte far*	ES:DI	dest	
v	unique:00012300:c9a1	code_src	-	
v	unique:00012400:c988	count_low	-	
v	s-6	dst_offset	-	
v	AX:c99b	pair_count	-	
v	unique:00012800:c97d	header	-	
v	unique:00014a00:c9a1	dst_at	-	
v	DI:c9a3	dst	uint	
v	CX:c9a1	bytes_left	-	
v	DX:c98e	codes_left	-	
v	ES:c994	table_segment	-	
v	ES:c9ba	dest_segment	-	
v	DI:c9aa	table_dst	uint	
v	DI:c9a1	length_or_code_dst	-	
v	unique:00014a00:c9a8	first_dst	-	
v	#79f2a05427b:c9b9	dest_at	-	
v	unique:00014a00:c9a8	byte_dst	-	second name for a value the decompiler splits off
F	c9c5
r	uint	DI
p	uint	AX	symbol	high byte 0
p	uint	DX	last_pair	
p	byte far*	ES:DI	dest	
v	unique:00017000:c9c9	lookup	-	
v	AX:c9dc	first_symbol	-	
v	DI:c9e0	new_dest	-	
v	ES:c9e0	dest_segment	-	
v	BH:c9c9	symbol_high	-	
F	c9e8
r	uint	DI
p	uint	AX	symbol	high byte 0
p	uint	BP	pair_limit	
p	byte far*	ES:DI	dest	
v	unique:00017000:c9c9	lookup	-	
v	AL:c9e9	symbol_low	-	
v	DI:c9e0	new_dest	-	
v	ES:c9e0	dest_segment	-	
v	BH:c9c9	symbol_high	-	
v	BP:c9e8	pair_or_symbol	-	
F	c9fa
r	void
p	uint	BX	last_code	
p	byte*	SI	codes	
p	uint	ES	table_segment	
v	CX:c9fe	words_left	-	
v	BX:ca10	symbol	-	
v	unique:00015700:ca03	dst_at	-	
v	DI:c9fb	dst	uint	
e	96d2	STACK_TOP
e	970c	DS_VISIBLE_SLOTS
e	977a	HEROES
e	9782	HERO_RECORD_BYTES
e	97ba	QUEST_STAGE_MASK
e	97dd	DS_SITE_SHOPS_MINUS_1
e	9897	MAP_LEVEL_CELLS
e	98c4	LEVEL_BITMAP_WORDS
e	98cc	LEVEL_BITMAP_WORDS
e	98d4	TEMPLATE_EXIT_WORDS
e	98dc	PLACED_ROOMS_MAX
e	994b	TEMPLATE_OBJECTS
e	99a9	LEVEL_BITMAP_WORDS
e	99b1	LEVEL_BITMAP_WORDS
e	99b9	TEMPLATE_EXIT_WORDS
e	99c2	PLACED_ROOMS_MAX
e	99c7	PLACED_ROOMS_MAX
e	9a19	RESERVE_ARMY_AVOIDED
e	9a32	RESERVE_ARMY_AVOIDED
e	9a57	MENU_WINDOW_X
e	9a5a	MENU_WINDOW_Y
e	9a5d	MENU_WINDOW_WIDTH
e	9a60	MENU_WINDOW_HEIGHT
e	9a6a	MENU_TITLE_COLOUR
e	9a74	MENU_TEXT_COLOUR
e	9a81	RESERVE_ARMY_AVOIDED
e	9aab	FRAME_TICKS_TOWN
e	9ad0	FRAME_TICKS_TOWN
e	9b21	ITEM_ORNATE_KEY
e	9b33	KING_REWARD
e	9b44	QUEST_FAGRANC_LEVEL_2
e	9b4a	MENU_TOP
e	9b64	QUEST_KILL_KING
e	9b7f	SCENE_HDR_PICTURES
e	9b86	KING_GUARDS_FRAME
e	9b8a	SCENE_PICTURE_OFFSET
e	9c05	ANSWER_LAST
e	9c08	BLANK
e	9c17	ANSWER_MAX
e	9c45	ASCII_LOWER_CASE
e	9c4d	ANSWER_LAST
e	9c5c	ASCII_LOWER_CASE
e	9d2e	QUEST_STAGE_MASK
e	9d76	MENU_MESSAGE
e	9db3	ITEM_CHAOS_CRYSTAL
e	9dc2	QUEST_STAGE_MASK
e	9dcb	DS_ARMY_MOBS
e	9dd1	ARMY_COUNT
e	9dd4	MOB_STRENGTH_FIELD
e	9dd9	MOB_STRENGTH_FIELD
e	9ddc	MOB_BYTES
e	9de1	DS_SITE_GARRISON
e	9de7	SITES_WITH_GARRISON
e	9df1	SITE_TYPE_MASK
e	9df4	KEEP_GARRISON_RECLAIMED
e	9df7	SITE_TYPE_KEEP
e	9e0a	MENU_MESSAGE
e	9e85	OFFERED_HORSE_WORD
e	9e89	MENU_TEXT_COLOUR
e	9eb6	NO_CREDIT_ROW
e	9efa	DS_SITE_GARRISON
e	9f02	GARRISON_LIMIT
e	9f0b	DS_SITE_GARRISON
e	9f3c	MENU_MESSAGE
e	9f50	DS_ITEM_FLAGS
e	9f54	ITEM_TYPE_MASK
e	9f56	ITEM_TYPE_SPELL
e	9f65	DS_ITEM_PARAM
e	9f69	ITEM_PARAM_NUMBER
e	9f6c	RUNE_ITEM_WORD
e	9f7d	ALL_KNOWN
e	9fa5	MENU_PAGE_HAS_NO_NEXT
e	9fb7	MENU_FIRST_ROW
e	9fbb	ASCII_ZERO
e	9fc9	MENU_LINES
e	9ff3	RUNES_X2
e	a006	MENU_LINES
e	a013	RUNES_X2
e	a01c	MENU_LINES
e	a02d	RUNES_X2
e	a033	CMD_ESCAPE
e	a047	CMD_PAGE_UP
e	a058	CMD_PAGE_DOWN
e	a060	CMD_6
e	a07a	RUNES_X2
e	a0ad	MENU_TEXT_COLOUR
e	a0d2	MENU_MESSAGE
e	a0d9	CMD_NO
e	a0de	CMD_YES
e	a13f	CMD_1
e	a192	WORD_FIRST_HERO
e	a197	CHAR_PERIOD
e	a1a6	TRAINING_PRICE_PER_LEVEL
e	a1c8	COMMON_NAME_MAX
e	a1e3	NAME_TEXT_BYTES
e	a1ed	REST_NAME_MAX
e	a20e	NAMES_TOTAL_MAX
e	a218	HOME_NAME_MAX
e	a238	WORD_FIRST_HERO
e	a24d	NAME_TEXT_BYTES
e	a267	HOME_NAME_WORD
e	a277	HOME_NAME_MAX
e	a283	ITEM_WORD_CORPSE_FIRST
e	a298	ASCII_QUOTE
e	a29a	ASCII_S
e	a29d	COMMON_NAME_MAX
e	a2ba	BLANK
e	a2e1	FRAME_TICKS_TOWN
e	a30c	CHAR_RETURN
e	a32b	BLANK
e	a33a	ASCII_A
e	a33f	ASCII_Z_PLUS_1
e	a344	ASCII_LOWER_CASE
e	a384	MENU_GUILD_RECLOTHE
e	a39b	RECLOTHE_FRAME_IMAGE
e	a3a0	RECLOTHE_Y
e	a3a2	RECLOTHE_FRAME_LEFT_X
e	a3b1	RECLOTHE_FRAME_RIGHT_X
e	a3fe	MISC_ALTERNATE_PICTURE
e	a414	HERO_CLOTHES_MAPS
e	a430	RECLOTHE_HERO_X
e	a436	RECLOTHE_HERO_SIZE
e	a450	SPRITE_SET_BYTES
e	a455	RECLOTHE_POSE
e	a45a	RECLOTHE_Y
e	a45c	RECLOTHE_HERO_X
e	a488	TRAINING_PRICE_PER_LEVEL
e	a49a	NO_CREDIT_ROW
e	a4bc	HERO_ATTRIBUTE_BASE_FIELD
e	a4c9	TRAINING_HP_BASE
e	a4d1	HP_LIMIT_PLUS_1
e	a4d6	HP_LIMIT
e	a4f0	WORD_FIRST_HERO
e	a4f6	CHAR_PERIOD
e	a4fc	TEXT_TWO_ROWS
e	a50a	TEXT_ROW_BYTES
e	a516	CHAR_COMMA
e	a57e	DS_ITEM_FLAGS
e	a582	ITEM_TYPE_MASK
e	a584	ITEM_TYPE_SPELL
e	a5db	DS_ITEM_FLAGS
e	a5df	ITEM_TYPE_MASK
e	a5e1	ITEM_TYPE_SPELL
e	a710	INVENTORY_LAST
e	a756	EQUIP_SLOT_LAST
e	a775	MENU_SHOP_LIST
e	a7a4	MENU_FIRST_ROW
e	a7a8	ASCII_ZERO
e	a7af	MENU_LINES
e	a7de	DS_ITEM_WORD1
e	a7e8	ITEM_WORDS_WIDTH
e	a7f1	ITEM_WORDS_FIT
e	a7fe	BLANK
e	a80b	DS_ITEM_WORD2
e	a833	CHAR_PERIOD
e	a875	QUEST_STAGE_MASK
e	a878	QUEST_STAGE_BYTE_LAST
e	a87d	QUEST_STAGE_BYTE_LAST
e	a885	STOCK_TRIES
e	a8ac	DS_ITEM_FLAGS
e	a8b0	ITEM_TYPE_MASK
e	a8b3	ITEM_TYPE_SPELL
e	a908	QUEST_STAGE_BYTE_LAST
e	a90d	QUEST_STAGE_BYTE_LAST
e	a916	STOCK_TRIES
e	a928	ITEM_MIXING_BOWL_NO
e	a948	DS_ITEM_FLAGS
e	a94c	ITEM_TYPE_MASK
e	a94f	ITEM_TYPE_SPELL
e	a99b	CMD_6
e	a9a4	DS_SITE_REAGENTS
e	a9d5	WORD_FIRST_REAGENT
e	a9d9	MENU_TEXT_COLOUR
e	aa02	CMD_ESCAPE
e	aa07	CMD_5
e	aa21	REAGENT_STOCK
e	aa27	REAGENT_LIMIT_PLUS_1
e	aa4d	REAGENT_STOCK
e	aa66	CMD_4
e	aa71	INVENTORY_LAST
e	aa83	HEALING_POTION_PRICE
e	aac4	HEROES
e	aae1	HERO_HP_MAX_FIELD
e	aae4	HERO_HP_FIELD
e	aaeb	HERO_RECORD_BYTES
e	aafa	MENU_MESSAGE
e	ab64	LUCK_LIMIT
e	ab69	LUCK_LIMIT
e	ab73	MENU_MESSAGE
e	ab84	WORD_FIRST_HERO
e	aba3	MENU_TAVERN_DRINK
e	abe0	SITE_ROLL_MASK
e	abe3	SITES_ORDINARY
e	abe7	SITES_ORDINARY
e	abef	SITE_TYPE_MASK
e	abf2	SITE_TYPE_KEEP
e	abff	MENU_TAVERN_DONE
e	ac05	SITE_NAME_WORD
e	ac15	MENU_TAVERN_DONE
e	ac1b	ALL_SONGS
e	ac52	SONG_TITLE_WORD
e	ac5e	MENU_TAVERN_SONGS
e	ac84	TEXT_ROW_BYTES
e	ac8d	MELODY_LINE_2
e	aca7	TEXT_ROW_BYTES
e	ad18	MENU_TEXT_COLOUR
e	ad23	MENU_TEXT_COLOUR
e	ad31	SONG_TITLE_WORD
e	ad4b	SONG_STAT_WORD
e	ad51	CHAR_PERIOD
e	ad56	CMD_NO
e	ad5a	CMD_YES
e	ad6a	SONG_PRICE
e	ad70	NO_CREDIT_ROW
e	ad8f	CMD_NO
e	ad96	CMD_YES
e	ada6	BARKEEP_PRICE
e	adbd	MENU_TAVERN_DONE
e	ae04	SITE_ROLL_MASK
e	ae07	SITES_ORDINARY
e	ae0c	SITES_ORDINARY
e	ae1b	SITE_TYPE_MASK
e	ae1e	SITE_TYPE_KEEP
e	ae2b	SITE_NAME_WORD
e	ae31	QUEST_FLAG_RUMOUR_HEARD
e	ae4b	SCENE_SLOT_BYTES
e	ae61	MENU_WINDOW_X
e	ae64	MENU_WINDOW_Y
e	ae67	MENU_WINDOW_WIDTH
e	ae6a	MENU_WINDOW_HEIGHT
e	ae79	SLOT_CORNER_IMAGE
e	ae81	TOWN_SLOTS_LAST
e	ae86	TOWN_SLOT_ROW2_Y
e	ae8d	SLOT_SIZE
e	ae93	SLOT_SIZE
e	ae9a	SLOT_MIRROR_X
e	ae9d	SLOT_MIRROR_Y
e	aeaa	SLOT_CORNER_IMAGE_BUTTONS
e	aeb2	TOWN_SLOT_ROW2_Y
e	aeb9	SLOT_SIZE
e	aebf	SLOT_SIZE
e	aec5	TOWN_BUTTONS_X
e	aec9	SLOT_MIRROR_X
e	aecc	SLOT_MIRROR_Y
e	aed9	COMMAND_ICON_COLOURS
e	aee4	TOWN_COMMANDS_X
e	aee7	TOWN_COMMANDS_Y
e	aeef	TOWN_COMMAND_SPACING
e	aef8	TOWN_COMMAND_SPACING
e	af14	TOWN_ITEMS_WIDTH
e	af17	TOWN_BAR_HEIGHT
e	af1d	TOWN_ITEMS_Y
e	af24	TOWN_ITEMS_FRAME_WIDTH
e	af27	TOWN_BAR_FRAME_HEIGHT
e	af2d	TOWN_ITEMS_FRAME_Y
e	af34	TOWN_NAME_WIDTH
e	af37	TOWN_BAR_HEIGHT
e	af3a	TOWN_NAME_X
e	af3d	TOWN_NAME_Y
e	af44	TOWN_NAME_FRAME_WIDTH
e	af47	TOWN_BAR_FRAME_HEIGHT
e	af4a	TOWN_NAME_FRAME_X
e	af4d	TOWN_NAME_FRAME_Y
e	af61	WORD_FIRST_HERO
e	af6b	HERO_NAME_WIDTH_LAST
e	af88	DS_VISIBLE_SLOTS
e	af92	TOWN_ITEMS_SHOWN
e	af9c	TOWN_ITEMS_SHOWN
e	afab	OUTLINE_HELD
e	afc0	DS_ITEM_COLOUR_MAP
e	afcf	ITEM_ICON_SPRITE_BYTES
e	afd3	ITEM_ICON_SPRITES
e	afd8	TOWN_ITEM_ICONS_Y
e	afe3	TOWN_ITEM_SPACING
e	afe7	INVENTORY_SLOTS
e	aff5	TOWN_PORTRAITS_X
e	b013	TOWN_PORTRAIT_Y
e	b015	TOWN_BAR_HEIGHT
e	b035	MISC_ALTERNATE_PICTURE
e	b03d	TOWN_PORTRAIT_BYTES
e	b042	TOWN_PORTRAIT_IMAGES
e	b04f	TOWN_PORTRAIT_Y
e	b057	TOWN_PORTRAIT_SPACING
e	b061	TXT_ITEM_WORD
e	b078	DS_ITEM_WORD1
e	b07f	TXT_ITEM_WORD
e	b08e	EQUIPPED_NAME_WIDTH_LAST
e	b091	EQUIPPED_NAME_TEXT
e	b0a4	MENU_TOP
e	b0c1	MENU_FIRST_ROW
e	b0c5	ASCII_ZERO
e	b0c9	SHOP_NAME_SCENE_OFFSET
e	b0cc	SITES_TOTAL
e	b0d4	SITE_NAME_WORD
e	b0d9	MENU_TITLE_COLOUR
e	b0e3	MENU_TEXT_COLOUR
e	b108	DS_SITE_SHOPS
e	b10c	SCENE_SLOTS_AFTER_SITE
e	b129	SHOP_NAME_WORD
e	b136	SITE_TYPE_BALENHALM
e	b14b	QUEST_STAGE_MASK
e	b163	QUEST_FLAG_SEWER_OFFERED
e	b19e	DS_SITE_REAGENTS
e	b1b9	WORD_FIRST_HERO
e	b1dc	QUEST_STAGE_MASK
e	b244	ANCIENT_REWARD
e	b26c	MENU_MESSAGE
e	b278	QUEST_STAGE_MASK
e	b2aa	DS_SITE_GARRISON
e	b2cc	ITEM_SERPENT_CRYSTAL
e	b2e2	INVENTORY_LAST
e	b2ed	HERO_RECORD_BYTES
e	b315	MENU_TEXT_WIDTH
e	b318	MENU_TEXT_HEIGHT
e	b31b	MENU_TEXT_X
e	b31e	MENU_TEXT_Y
e	b356	MENU_WARNING_COLOUR
e	b36c	MENU_PANEL_COLUMNS
e	b372	MENU_PANEL_COLUMN
e	b390	MENU_PANEL_COLUMNS
e	b396	MENU_PANEL_COLUMN
e	b3a1	SCENE_BORDER_OUTER
e	b3a4	SCENE_COLOUR_OUTER
e	b3ab	SCENE_BORDER_INNER
e	b3b0	SCENE_COLOUR_INNER
e	b3bd	SCENE_BORDER_COLOURS
e	b3d1	DS_SCENE_COLOUR_MAP
e	b3d9	DS_SCENE_COLOUR_MAP
e	b3e7	SCENE_RIGHT_X
e	b3ea	SCENE_BOTTOM_Y
e	b3f2	SCENE_BORDER_EDGE_H
e	b407	SCENE_BOTTOM_Y
e	b412	SCENE_BORDER_STEP
e	b41a	SCENE_BORDER_EDGE_V_STEP
e	b433	SCENE_RIGHT_X
e	b43c	SCENE_BORDER_STEP
e	b446	SCENE_RIGHT_IMAGE
e	b44c	SCENE_RIGHT_X
e	b44f	SCENE_RIGHT_IMAGE_Y
e	b45f	SCENE_MASK
e	b48a	SCENE_HDR_INITIAL
e	b4a8	ANIMATION_MASK
e	b4d6	SCENE_HDR_EXCLUSIONS
e	b4ee	SCENE_HDR_SCRIPTS
e	b4fe	ANIMATION_END
e	b527	SCENE_HDR_PICTURES
e	b52e	SCENE_PICTURE_OFFSET
e	b53c	ANIMATION_MASK
e	b545	SCENE_HDR_START_CHANCE
e	b572	SCENE_HDR_SCRIPTS
e	b58e	ANIMATION_END
e	b594	ANIMATION_MASK
e	b5b2	ANIMATION_MASK
e	b5ce	SCENE_HDR_PICTURES
e	b5eb	SCENE_HDR_FRAME_RECTS
e	b60b	DIMS_MINUS_1_FIX
e	b643	DS_PARTY_MOB
e	b646	PARTY_START_CELL_X
e	b64a	PARTY_START_CELL_Y
e	b64e	PARTY_START_X
e	b652	PARTY_START_X
e	b657	PARTY_START_Y
e	b65c	PARTY_START_Y
e	b66d	MOB_STRENGTH_MAX
e	b671	MOB_BYTES
e	b674	MOBS_WITHOUT_PARTY
e	b67b	MOB_BYTES
e	b686	DS_LEVEL_VISITED
e	b69c	SITE_LAST
e	b6a5	DS_SITE_SHOPS
e	b6a9	DS_SITE_SHOPS_3
e	b6b3	SITE_TYPE_MASK
e	b6c8	SCENES_TAVERN_APOTHECARY
e	b6cd	SCENES_GUILD_ARTIFICER
e	b6d0	SCENES_BLACKSMITH_TAVERN
e	b6d3	SITE_TYPE_TREIHADWYL
e	b6eb	DS_SITE_SHOPS
e	b6ef	DS_SITE_SHOPS_3
e	b717	PACKED_ROADS
e	b721	WORLD_COMMON_WORDS
e	b726	WORLD_PICTURE_BYTES
e	b733	WORLD_PICTURE_BYTES_CGA
e	b77f	PACKED_HITMAP
e	b787	PACKED_ROADS
e	b78a	WORK_ROADS
e	b790	PACKED_OVERLAND_GFX
e	b793	WORK_SUN
e	b799	PACKED_MAP_PICTURE
e	b79e	SEG_BACK_BUFFER
e	b7a8	OVERLAND_WINDOW_Y
e	b7ab	OVERLAND_WINDOW_WIDTH
e	b7ae	OVERLAND_WINDOW_HEIGHT
e	b7b1	DS_OVERLAND_WINDOW_COLOURS
e	b7cf	OVERLAND_MAP_WORDS
e	b7d4	OVERLAND_PLANE_REST
e	b804	OVERLAND_PALETTE_DAC
e	b819	OVERLAND_PALETTE_DAC
e	b82e	OVERLAND_PALETTE_DAC_HIGH
e	b847	MAP_PALETTE_TABLE
e	b86a	WORK_ROADS
e	b86d	WORK_NO_ROAD
e	b870	GRID_CELLS
e	b882	STACK_TOP
e	b88e	OVERLAND_FRAME_TICKS
e	b8a1	SEG_BACK_BUFFER
e	b8ab	OVERLAND_MAP_WORDS
e	b8b0	OVERLAND_PLANE_REST
e	b917	WORK_NODE_Y
e	b91e	MAP_NODE_NOT_ON_MAP
e	b923	DS_PARTY_MOB
e	b984	DEFEAT_COUNTDOWN
e	b99e	FORCED_DISK_MENU
e	b9c3	OVERLAND_MSG_LINES
e	b9d1	OVERLAND_MSG_TEXT
e	b9d8	TEXT_ROW_BYTES
e	b9f4	OVERLAND_MSG_WORDS
e	ba05	PLANE_BYTES
e	ba09	PLANE_BYTES
e	ba1f	OVERLAND_MSG_LINES
e	ba25	OVERLAND_MSG_TEXT
e	ba2d	OVERLAND_MSG_COLOUR
e	ba33	OVERLAND_MSG_PAPER
e	ba41	MSG_FIRST_FRAMES
e	ba4e	OVERLAND_MSG_WIDTH_LAST
e	ba70	MSG_NEXT_FRAMES
e	ba79	OVERLAND_MSG_BOTTOM_Y
e	ba80	OVERLAND_MSG_WIDTH
e	ba86	OVERLAND_MSG_PAPER
e	ba90	DS_PARTY_MOB
e	ba93	MOB_COUNT
e	babf	SITE_LAST_GARRISON
e	bac2	DS_PARTY_MOB
e	bac8	SITE_LAST
e	bacb	DS_SITE_NODE
e	bae1	DS_SITE_GARRISON
e	baec	DS_SITE_NODE
e	bb01	WORK_NODE_Y
e	bb0b	WORK_NODE_X
e	bb20	DS_ARMY_MOBS
e	bb2a	DS_SITE_GARRISON
e	bb45	DS_SITE_GARRISON
e	bb4d	DS_SITE_AID_REQUESTED
e	bb54	DS_PATROL_MOBS
e	bb57	MOB_BYTES
e	bb63	SITE_NAME_WORD
e	bb78	DS_SITE_GARRISON
e	bb89	DS_SITE_GARRISON
e	bb9a	DS_SITE_GARRISON
e	bbb3	DS_SITE_GARRISON
e	bbca	SITE_TYPE_MASK
e	bbcd	SITE_TYPE_KEEP
e	bbd4	DS_SITE_AID_REQUESTED
e	bbdb	DS_SITE_GARRISON
e	bbeb	SITE_NAME_WORD
e	bbf9	MOB_BYTES
e	bc04	SIEGE_ROUND_FRAMES
e	bc8b	UNSHRINE_PICTURE_BYTES
e	bc8f	WORK_UNSHRINE_PICTURES
e	bca9	WORK_NODE_Y
e	bcaf	MAP_NODE_NOT_ON_MAP
e	bcb7	WORK_NODE_X
e	bcdb	SITE_LAST_GARRISON
e	bce8	DS_SITE_GARRISON
e	bcfa	SITE_TYPE_MASK
e	bd09	SITE_TYPE_KEEP_X2
e	bd0e	DS_SITE_AID_REQUESTED
e	bd15	SITE_TYPE_KEEP_X2
e	bd21	DS_SITE_AID_REQUESTED
e	bd2a	DS_SITE_GARRISON
e	bd31	DS_PATROL_MOBS
e	bd34	MOBS_WITHOUT_PARTY
e	bd3c	MOB_STRENGTH_FIELD
e	bd41	DS_ARMY_MOBS
e	bd4d	MOB_STRENGTH_MAX
e	bd4f	MOB_STRENGTH_FIELD
e	bd52	MOB_BYTES
e	bd5c	DISPATCH_FRAME_MASK
e	bd76	DS_SITE_GARRISON
e	bd87	MOB_BYTES
e	bd8b	DS_PATROL_MOBS
e	bd96	MOB_BYTES
e	bdb8	DS_SITE_AID_REQUESTED
e	bdc7	DS_SITE_NODE
e	bddf	DS_SITE_NODE
e	be05	WORK_NODE_X
e	be11	WORK_NODE_Y
e	be2d	DS_SITE_GARRISON
e	be39	SITE_TYPE_MASK
e	be42	GARRISON_TARGET_LIMIT
e	be48	GARRISON_TARGET_KEEP
e	be59	PATROL_EXTRA_MEN
e	be60	DS_SITE_GARRISON
e	be6a	DS_SITE_AID_REQUESTED
e	be71	DS_SITE_GARRISON
e	be7b	DS_SITE_GARRISON
e	be82	DS_SITE_AID_REQUESTED
e	be8e	DS_ARMY_MOBS
e	be91	ARMY_COUNT
e	be9a	MOB_BYTES
e	bebc	SPAWN_FRAME_MASK
e	beed	SITE_LAST_SPAWN
e	bef4	DS_SITE_GARRISON
e	beff	GARRISON_MEN_MASK
e	bf0c	DS_SITE_GARRISON
e	bf0c	GARRISON_ENEMY
e	bf12	DS_SITE_AID_REQUESTED
e	bf2a	MOB_STRENGTH_MAX
e	bf2f	DS_SITE_NODE
e	bf5f	WORK_NODE_X
e	bf6b	WORK_NODE_Y
e	bf95	WORK_NODE_Y
e	bfa7	WORK_NODE_X
e	bff2	MOB_COUNT
e	c03b	SITE_ROLL_MASK
e	c03e	SITE_ROLL_LIMIT
e	c048	DS_SITE_GARRISON
e	c050	SITE_LAST_GARRISON
e	c055	SITE_LAST_SPAWN_X2
e	c058	DS_SITE_GARRISON
e	c065	DS_SITE_NODE
e	c08d	DIRECTION_MASK
e	c0a7	SITE_LAST
e	c0aa	DS_SITE_NODE
e	c0d0	WORK_NODE_X
e	c0da	WORK_NODE_Y
e	c15b	DS_SITE_GARRISON
e	c15b	GARRISON_ENEMY
e	c166	DS_ARMY_MOBS
e	c174	PATROL_ARRIVAL_FRAMES
e	c176	DS_PARTY_MOB
e	c189	PARTY_ARRIVAL_FRAMES
e	c195	DS_PATROL_MOBS
e	c19b	SIEGE_ROUND_FRAMES
e	c1a2	MOB_BYTES
e	c1b4	SITE_NAME_WORD
e	c1df	SIEGE_ROUND_FRAMES
e	c1e9	SITE_NAME_WORD
e	c205	DS_ARMY_MOBS
e	c20d	DS_PATROL_MOBS
e	c243	TAKEOVER_FRAMES
e	c24b	DS_SITE_GARRISON
e	c256	DS_SITE_GARRISON
e	c25a	DS_SITE_GARRISON
e	c25a	GARRISON_ENEMY
e	c265	MOB_STRENGTH_MAX
e	c28c	WORK_VISITED
e	c28f	WORK_NO_ROAD
e	c292	GRID_WORDS
e	c299	WORK_VISITED
e	c2ab	WORK_QUEUE_A
e	c2ae	WORK_QUEUE_B
e	c2c7	DIRECTION_MASK
e	c2e7	MOB_ROUTE_MAX
e	c30b	WORK_VISITED
e	c310	DIRECTION_MASK
e	c322	MOB_ROUTE_MAX
e	c36c	WORK_ROADS
e	c384	DIRECTION_MASK
e	c393	GRID_SIZE
e	c39c	GRID_SIZE
e	c3b2	WORK_VISITED
e	c3bb	ROUTE_VISITED_BACK
e	c3be	WORK_VISITED
e	c3d0	DIRECTION_MASK
e	c3e2	MOB_COUNT
e	c3f7	MOB_ACCUMULATOR_MASK
e	c423	DIRECTION_MASK
e	c46e	BATTLE_ROOM_FIRST
e	c47a	BATTLE_ROOM_FIRST
e	c480	BATTLE_ENTRY_CELL
e	c4a0	MAP_LEVEL_CELLS
e	c4b5	MOB_STRENGTH_MAX
e	c4be	RESERVE_SPENT
e	c4c4	MOB_STRENGTH_MAX
e	c4ee	DS_PARTY_MOB
e	c500	ARMY_MOBS_FROM_PARTY
e	c504	ARMY_COUNT
e	c520	ENCOUNTER_DISTANCE
e	c525	MOB_BYTES
e	c531	SITE_LAST_GARRISON
e	c547	WORK_SITE_MARKERS
e	c551	MARKER_BYTES
e	c556	DS_SITE_GARRISON
e	c55e	ENEMY_MARKER_STEP
e	c578	WEEKDAY_NAME_WORD
e	c59c	YEAR_BASE
e	c5a2	OVERLAND_MSG_WIDTH_LAST
e	c5bb	SITE_LAST
e	c5be	DS_SITE_NODE
e	c5c9	SITE_NAME_WORD
e	c5dc	DS_SITE_GARRISON
e	c5e4	WORD_DASH
e	c5ec	GARRISON_LIGHTLY
e	c5f3	GARRISON_WELL
e	c5fa	GARRISON_HEAVILY
e	c612	OVERLAND_MSG_WIDTH_LAST
e	c61f	HITMAP_BOTTOM
e	c625	HITMAP_TOP
e	c632	HITMAP_ROW_BYTES
e	c63b	HITMAP_BLOCK_MASK
e	c697	DS_PARTY_MOB
e	c69d	MOB_COUNT
e	c6a0	MOB_STRENGTH_FIELD
e	c6a9	MOB_COUNT
e	c6af	MOB_BYTES
e	c6c8	WORK_PARTY_PICTURES
e	c6d1	WORK_PATROL_PICTURES
e	c6de	WORK_ARMY_PICTURES
e	c6e7	MOB_PICTURE_BYTES
e	c6ed	MOB_BYTES
e	c6f3	DS_PARTY_MOB
e	c6f7	DS_PARTY_MOB_Y
e	c6fb	MOB_PICTURE_DY
e	c737	WORK_SUN
e	c744	SKY_LEFT_COLUMNS
e	c746	SUNRISE_HOUR
e	c74d	WORK_SUN
e	c752	SUNRISE_HOUR
e	c759	SUNSET_HOUR
e	c760	WORK_MOON
e	c769	SKY_FRAME_BYTES
e	c773	SKY_BAR_OFFSET
e	c792	MINUTES_PER_HOUR
e	c797	MINUTES_PER_HOUR
e	c7a9	UNSHRINE_HOUR
e	c7b7	UNSHRINE_FADING
e	c7bd	HOURS_PER_DAY
e	c7fa	EVIL_LEVEL_MAX
e	c805	EVIL_BASE_LIMIT
e	c80c	EVIL_BASE_STEP
e	c81a	MONTHS_PER_YEAR
e	c84c	SEG_BACK_BUFFER
e	c853	OPEN_DELAY_LOOPS
e	c878	FRAME_BYTES
e	c8cb	SCENE_MASK
e	c8f3	SCENE_SLOT_BYTES
e	c905	SCENE_MASK
e	c92d	DS_SITE_SHOPS
e	c93d	SCENE_SLOTS_AFTER_SITE
e	c984	PAC_PAIR_COUNT_MASK
e	c991	SEG_STACK_DATA
e	c99c	PAC_CODES
e	c9a3	PAC_SECONDS
e	c9aa	PAC_FIRSTS
e	c9c9	PAC_LOOKUP
e	c9dc	PAC_FIRSTS
e	c9e4	PAC_SECONDS
e	c9ef	PAC_CODES
e	c9fb	PAC_LOOKUP
e	c9fe	PAC_LOOKUP_WORDS
e	ca05	PAC_LOOKUP
F	13c7
r	void
v	unique:1000004b:145b	ticks_left	-	
v	SF+DX:143d	hit	-	
F	1997
r	void
v	DX:199f	area_index	-	
F	951f
r	void
v	unique:10000036:951f	ticks_left	-	
v	unique:10000037:9586	frame_ticks	-	
v	SF+DX:9574	region	-
v	unique:10000033:9527	buttons	-
v	unique:10000034:9566	clicked	-
F	96d2
r	void
v	unique:10000034:96ec	next_slot	-	
v	unique:1000000f:96d5	buttons	-
v	SS:96d1	stack_segment	-
F	9a28
r	void
v	CL:c4c6	strength	-	
v	CF:9a46	load_failed	-	
v	AX:c4c4	men_left	-	
v	SF+DI+CX+SI:c4b2	nearby	-
v	unique:1000004b:9a6c	steed	-
v	DI:c4b2	party	-
v	DI:9a27	text_pos	-
F	9a40
r	void
v	CL:c4c6	strength	-	
v	CF:9a46	load_failed	-	
v	AX:c4c4	men_left	-	
v	SF+DI+CX+SI:c4b2	nearby	-
v	unique:10000046:9a6c	steed	-
v	DI:c4b2	party	-
v	DI:9a3f	text_pos	-
e	9a66	W_ENEMY_BANNER
F	b88e
r	void
v	unique:10000057:b94b	ticks_left	-	
v	BX:b8a8	planes_left	-	
v	CX:b8ab	words_left	-	
v	unique:00013000:b8ae	src_ptr	-	
v	SI:b89e	src	uint
v	DI:b8a6	dst	uint
v	unique:00015700:b8ae	dst_ptr	-	
v	ES:b8a4	dst_segment	-	
v	unique:00017100:b917	node_word	-	
v	unique:10000067:b88e	src_segment	-	
v	unique:10000054:b8f6	clicked	-
v	unique:10000052:b8e9	key	-
v	DX:b8fe	clicked_node	-
v	unique:10000055:b945	click_state	-
F	1b79
r	void
F	19d2
r	void
F	1f3c
r	void
F	986f
r	void
