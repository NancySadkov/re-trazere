F	0000
r	void
F	00e5
r	void
F	01f1
r	void
F	01f3
r	void
F	0233
r	void
F	0273
r	void
F	0376
r	void
F	038d
r	void
F	03ab
r	void
p	byte	AL	state
F	03df
r	void
p	byte	BL	frame	wanted frame 0-7
F	03f8
v	SI:40d	delta_pos	-	export: Ghidra does not keep a name for this value
r	void
p	byte	AL	backward	0 = forward
p	byte	BH	first_frame	always 0
F	0442
r	byte*	SI
F	0473
r	void
F	0483
r	void
p	word*	SI	src	planes one after the other
p	uint	DI	screen_offset
p	uint	BX	size	high byte: height in rows, low byte: width in bytes (the ..._SIZE constants)
v	unique:00013000:516	src_last	-	second name for a value the decompiler splits off
F	0554
r	void
p	uint	BX	class_index
F	058f
r	void
F	05bb
r	void
F	05e7
r	void
F	05ec
r	void
F	0759
r	void
v	BP:77b	first_length	-	second name for a value the decompiler splits off
F	0900
r	void
F	0904
r	void
F	0908
r	void
F	090c
r	void
F	0941
r	void
F	094b
r	void
F	0a5d
r	void
F	0ad8
r	void
F	0ae8
r	void
F	0b0e
r	void
F	0b2d
r	void
F	0b68
r	void
F	0bc8
r	void
F	0cd2
r	void
F	0d28
r	void
F	0d3e
r	void
F	0dc9
r	void
F	0ddf
v	unique:00013100:dfc	saved_last	-	export: Ghidra does not keep a name for this value
r	void
F	0e09
r	void
F	0e81
v	unique:00013100:e9d	saved_last	-	export: Ghidra does not keep a name for this value
r	void
F	0eac
r	void
F	0ee2
v	unique:1000006b:f8c	row_next	-	export: Ghidra does not keep a name for this value
r	void
v	AX:f09	screen_next	-	second name for a value the decompiler splits off
F	0fbf
r	void
F	0fea
r	void
F	1062
r	void
F	1068
r	void
F	118d
r	void
F	128f
r	void
F	06d5
v	unique:00015700:708	dest_word	-	export: Ghidra does not keep a name for this value
r	void
p	uint	DI	dest_offset	0 or 2000h in segment 5c29
F	0803
r	EditResult	ZF:cancelled:bool,BP:length:w
p	EditField*	SI	field
p	uint	CX	max_length
p	int	DX	extra_fields
F	08b8
r	void
p	int	DX	extra_fields
F	0aca
r	byte	AL
p	byte	AH	stat
F	0eba
r	void
p	uint	ES	page_segment
p	CursorBackground*	SI	saved
F	1141
r	HotAreaHit	DX:index:sw,SF:none:bool
p	HotArea*	SI	areas	tested from the last to the first
p	int	DX	last_index
F	1171
r	PixelAddress	AX:offset:w,CX:bit:w
p	uint	CX	x
p	uint	BX	y
F	11df
r	void
p	byte*	SI	packed
p	byte far*	ES:DI	dest
v	DI:11fe	table_pos	-	count byte, then the write pointer into the depacker tables
F	1227
r	uint	DI
p	uint	AX	symbol	high byte 0
p	uint	DX	last_pair	number of pairs - 1
p	byte far*	ES:DI	dest
F	124a
r	uint	DI
p	uint	AX	symbol	high byte 0
p	uint	BP	pair_limit	only pairs below this one are used
p	byte far*	ES:DI	dest
F	125c
r	void
p	byte*	SI	codes
p	uint	BX	last_pair	number of pairs - 1
p	uint	ES	table_segment
v	unique:00015700:1265	clear_word	-	second name for a value the decompiler splits off
F	13a0
r	TextCursor	SI:next:byte*,DI:text_pos:w
p	byte*	SI	text
p	uint	DI	text_pos
F	13a5
r	TextCursor	SI:next:byte*,DI:text_pos:w
p	byte*	SI	text
p	uint	DI	text_pos
F	13b5
r	TextCodeResult	DI:text_pos:w,SI:next:byte*,CF:not_handled:bool
p	TextCode	AL	code
p	byte*	SI	args
p	uint	DI	text_pos
F	146c
r	uint	DI
p	byte	AL	ch
p	uint	DI	text_pos
F	150d
r	uint	DI
p	ulong	DX:AX	value	bits 31/30: print a leading space / minus sign
p	uint	DI	text_pos
# locals
F	0442
v	unique:00009a00:458	dest_read	-
v	unique:00013500:44f	xor_word	-
v	unique:00015700:45b	dest_write	-
v	AH:452	skip_count	-	high byte of xor_word: bytes to skip when the low byte is 0
v	SI:44f	delta_ptr	-
v	SI:46f	next_delta	-
v	DI:44c	dest	-
v	DS:442	delta_segment	word
v	unique:00009a00:45e	dest_read_byte	-
v	unique:00014a00:461	dest_write_byte	-
v	unique:00012300:462	skip_src	-
F	13b5
v	unique:00017000:13b5	first_arg	-
v	CF+SI+DI:13c9	result_unknown	-
v	CF+SI+DI:13d6	result_colour	-
v	CF+SI+DI:13e3	result_background	-
v	CF+SI+DI:13f7	result_cursor	-
v	CF+SI+DI:1404	result_number	-
F	11df
v	unique:00012300:1203	packed_src	-
v	unique:00012400:11ea	count_low_ptr	-
v	unique:00012800:11df	header_high	-	bit 7: another block follows
v	unique:00014a00:1203	table_store	-
v	AX:11fd	table_bytes	-
v	AX:121b	symbol	-
v	CX:1203	bytes_left	-
v	DX:11f0	symbols_left	-
v	BX:11e6	last_pair	-
v	unique:00012300:120a	table_src	-
v	unique:00014a00:120a	table_store_2	-
v	DI:121c	dest_offset_di	-
v	unique:00012300:1211	table_src_3	-
v	unique:00014a00:1211	table_store_3	-
v	unique:00012300:121b	symbol_src	-
F	1227
v	unique:00017000:122b	lookup_code	-	0 = plain byte, FFh = search, else 80h + pair number
v	AX:123e	first_symbol	-
v	BX:1234	pair_index	-
v	BH:122b	symbol_high	byte	always 0
v	DI:1242	dest_offset	-
F	124a
v	unique:00017000:122b	lookup_code	-	0 = plain byte, FFh = search, else 80h + pair number
v	BH:122b	symbol_high	byte	always 0
v	DI:1242	dest_offset	-
v	AL:124b	symbol_low	-
v	BP:124a	pair	-	
F	125c
v	CX:1260	words_left	-
v	BX:1272	code_value	-
v	DI:125d	clear_ptr	uint	
F	0000
v	unique:00012300:8e	flags_src	-
v	unique:00013000:af	stats_src	-
v	unique:00013000:c6	names_src	-
v	unique:00014a00:8e	flags_store	-
v	unique:00015700:af	block_store	word far*
v	CX:8b	items_left	-	entries, or words of one ClassStats
v	SI:88	flags_ptr	-
v	SI:a9	stats_ptr	-
v	SI:be	names_ptr	-
v	DI:a5	block_ptr	word*
v	unique:00015700:bc	names_store	word far*
v	DI:c6	save_ptr	word*	write pointer into the save block
v	unique:00013000:bc	names_load	-
v	unique:00015700:c6	names_store_2	-
v	unique:10000068:2b	boot_options	-	BL = video type, BH = locator type
v	unique:00078d00:e3	software_int	-
v	DI:81	block_flags_ptr	-	
v	ES:b4	video_or_segment	-	video type and locator word, later the save block segment
v	AX:92	class_number	-
v	SS:ffff	entry_stack_segment	-	SS as set by the EXE header (1a78); only SP is loaded
F	00e5
v	unique:0000a100:194	other_flags	-
v	unique:10000075:1a3	scancode	-
v	unique:10000079:f5	buttons	-
v	unique:1000008b:110	scroll_state	-
v	AL:199	stats_changed	-
v	SF+DX:1cc	hit	-
v	unique:10000076:1ae	scancode_2	-
v	unique:1000007a:1bb	buttons_2	-
v	unique:1000007b:1db	buttons_3	-	
F	01f3
v	AX:209	scroll_position	-
v	BL:204	shown_class	-
F	0233
v	AX:249	scroll_position	-
v	BL:244	shown_class	-
F	0273
v	unique:00013000:353	strip_src	word far*
v	unique:00015700:353	dest_store	-
v	CX:353	words_left	-
v	DX:359	rows_left	-
v	SI:28c	strip_ptr	uint
v	DI:28e	dest_ptr	uint	plane start in the draw page or back buffer
v	DI:351	row_ptr	uint
v	DI:330	plane_dest_ptr	uint	planes 1-3 on EGA/VGA
v	unique:00013000:2c7	strip_src_2	-
v	unique:00015700:2c7	far_word_ptr	-	export: Ghidra does not keep a name for this value (destinations and sources of the plane copies)
v	unique:00015700:2eb	dest_word	-	export: Ghidra does not keep a name for this value (planes 1-3)
v	DI:30d	plane_ptr	-	export: Ghidra does not keep a name for this value (planes 1 and 2)
F	0376
v	unique:10000012:38c	next_state	-
F	038d
v	unique:00017000:3c2	old_choice	-	bit 7 = first animation of this class
v	AL:3e2	backward	-
v	BL:3df	state	-
v	BX:3be	class_index	-
F	03df
v	AL:3e2	backward	-
F	03f8
v	SI:40d	back_ptr	-
v	SI:412	delta_ptr	-
v	DS:403	delta_segment	word
F	0483
v	unique:00013000:533	src_read	-	
v	unique:00015700:4b6	ega_store	-	
v	unique:00015700:533	buffer_store	-	
v	CX:4b6	ega_words_left	-
v	CX:533	count_left	-	rows on EGA/VGA, words on CGA/Tandy
v	DX:537	rows_or_skip	-	bytes to the next row on EGA/VGA, rows left on CGA/Tandy
v	BL:49d	width	-	bytes, on EGA/VGA later words
v	DI:4b8	ega_ptr	uint	
v	DI:535	buffer_ptr	uint	
v	unique:00013000:4b6	ega_src	-
v	unique:00015700:4d7	ega_store_2	-
v	DI:4d9	ega_ptr_2	uint	
v	unique:00015700:4f8	ega_store_3	-
v	DI:4fa	ega_ptr_3	uint	
v	unique:00013000:4d7	ega_src_2	-	
v	unique:00015700:516	ega_store_4	-	
v	unique:00013000:4f8	ega_src_3	-	
v	BH:489	height	-
F	0554
v	unique:00015700:57e	clear_store	-
v	CX:57b	words_left	-
v	DI:578	clear_ptr	-
v	BX:554	animation_index	-	
F	058f
v	unique:1000000e:5a6	buttons	-
F	05bb
v	unique:1000000e:5d2	buttons	-
F	05e7
v	unique:00013000:69d	left_src	word far*
v	unique:00013000:6a3	word_src	-
v	unique:00015700:69d	joined_store	word far*
v	unique:00015700:6b7	copy_store	-
v	unique:1000004d:604	buttons	-
v	AX:6c1	shifted_word	-
v	CX:69b	count_left	-
v	BX:695	outer_left	-	rows, then shifted copies
v	SI:688	left_ptr	uint	
v	SI:6ac	copy_ptr	uint	right half, then the strip to copy or shift
v	SI:6be	shift_src	uint	
v	DI:693	joined_ptr	uint	
v	DI:6ae	shift_dest	uint	
v	unique:00013000:6b7	copy_src	-
v	unique:00015700:6a3	joined_store_2	-
v	BP:68b	right_ptr	uint	
v	DI:6be	store_ptr	-	
F	05ec
v	unique:00013000:69d	left_src	word far*
v	unique:00013000:6a3	word_src	-
v	unique:00015700:69d	joined_store	word far*
v	unique:00015700:6b7	copy_store	-
v	unique:1000004d:604	buttons	-
v	AX:6c1	shifted_word	-
v	CX:69b	count_left	-
v	BX:695	outer_left	-	rows, then shifted copies
v	SI:688	left_ptr	uint	
v	SI:6ac	copy_ptr	uint	right half, then the strip to copy or shift
v	SI:6be	shift_src	uint	
v	DI:693	joined_ptr	uint	
v	DI:6ae	shift_dest	uint	
v	unique:00013000:6b7	copy_src	-
v	unique:00015700:6a3	joined_store_2	-
v	BP:68b	right_ptr	uint	
v	DI:6be	store_ptr	uint	
F	06d5
v	unique:00013000:708	window_src	-
v	unique:00015700:708	strip_store	-	
v	unique:1000004d:6d5	page_segment	-	
v	AX:6e7	read_map_word	-	GC index 4 and plane number; on CGA/Tandy the back buffer segment
v	AH:6f9	plane_number	-
v	CX:708	words_left	-
v	BX:6ed	outer_left	-	planes on EGA/VGA, rows on CGA/Tandy
v	BP:703	inner_left	-	rows on EGA/VGA, words on CGA/Tandy
v	SI:720	window_ptr	uint	
v	SI:730	row_ptr	uint	
v	SI:700	ega_window_ptr	uint	
F	0759
v	unique:00012300:7d9	char_src	-
v	unique:00012800:7d9	ch	-	80h or more ends the text
v	CX:78a	max_length	-
v	BP:77b	common_length	-
v	SI:7d6	text_ptr	-
v	DI:7d4	name_ptr	-
v	DI:7f3	name_end	-
v	BP+ZF:77b	edited	-	export: Ghidra does not keep a name for this value
v	BP+ZF:7bb	edited_from	-
v	unique:00012800:7e2	next_ch	-
v	unique:00014a00:7da	name_store	-
v	unique:00012800:7f9	from_ch	-
v	unique:00012300:7e2	text_src	-
v	unique:00012300:7f9	from_src	-
v	unique:00014a00:7fa	from_store	-
F	0803
v	BP:89e	length	-
v	unique:1000003f:84f	scancode	-
v	unique:10000042:813	buttons	-
v	unique:1000007b:805	fill_index	-
v	BL:897	ch	-
v	BP+ZF:875	result	-
v	unique:10000043:845	buttons_2	-
v	unique:10000044:86d	buttons_3	-	
F	08b8
v	DI:8b7	leftover_text_pos	-	left over DI; the string starts with TXT_CURSOR
v	DI+SI:8ca	cursor	-
F	0900
v	unique:10000050:91f	buttons	-
v	AL:9ce	strength_bonus	-
v	AX:a36	hits	-
v	AH:9cb	stat_value	-
v	CX:98d	stats_left	-
v	DX:990	number_flags	uint	NUM_ bits of the printed number
v	DX:9b5	total	-	table offset in the loop, then base value of attack and defence
v	BP:990	entry_offset	-	byte offset of the current entry in stat_number_text
v	DI:976	text_pos	-
v	DI:97f	stat_ptr	-
v	DI+SI:95c	cursor	-
v	DX:a34	hits_flags	uint	NUM_ bits of the hit points
F	0904
v	unique:1000004c:91f	buttons	-
v	AL:9ce	strength_bonus	-
v	AX:a36	hits	-
v	AH:9cb	stat_value	-
v	CX:98d	stats_left	-
v	DX:990	number_flags	uint	NUM_ bits of the printed number
v	DX:9b5	total	-	table offset in the loop, then base value of attack and defence
v	BP:990	entry_offset	-	byte offset of the current entry in stat_number_text
v	DI:976	text_pos	-
v	DI:97f	stat_ptr	-
v	DI+SI:95c	cursor	-
v	DX:a34	hits_flags	uint	NUM_ bits of the hit points
F	0908
v	unique:1000004c:91f	buttons	-
v	AL:9ce	strength_bonus	-
v	AX:a36	hits	-
v	AH:9cb	stat_value	-
v	CX:98d	stats_left	-
v	DX:990	number_flags	uint	NUM_ bits of the printed number
v	DX:9b5	total	-	table offset in the loop, then base value of attack and defence
v	BP:990	entry_offset	-	byte offset of the current entry in stat_number_text
v	DI:976	text_pos	-
v	DI:97f	stat_ptr	-
v	DI+SI:95c	cursor	-
v	DX:a34	hits_flags	uint	NUM_ bits of the hit points
F	090c
v	unique:1000004c:91f	buttons	-
v	AL:9ce	strength_bonus	-
v	AX:a36	hits	-
v	AH:9cb	stat_value	-
v	CX:98d	stats_left	-
v	DX:990	number_flags	uint	NUM_ bits of the printed number
v	DX:9b5	total	-	table offset in the loop, then base value of attack and defence
v	BP:990	entry_offset	-	byte offset of the current entry in stat_number_text
v	DI:976	text_pos	-
v	DI:97f	stat_ptr	-
v	DI+SI:95c	cursor	-
v	DX:a34	hits_flags	uint	NUM_ bits of the hit points
F	0941
v	AL:9ce	strength_bonus	-
v	AX:a36	hits	-
v	AH:9cb	stat_value	-
v	CX:98d	stats_left	-
v	DX:990	number_flags	uint	NUM_ bits of the printed number
v	DX:9b5	total	-	table offset in the loop, then base value of attack and defence
v	BP:990	entry_offset	-	byte offset of the current entry in stat_number_text
v	DI:940	leftover_text_pos	-	left over DI; the string starts with TXT_CURSOR
v	DI:976	text_pos	-
v	DI:97f	stat_ptr	-
v	DI+SI:95c	cursor	-
v	DX:a34	hits_flags	uint	NUM_ bits of the hit points
F	094b
v	AL:9ce	strength_bonus	-
v	AX:a36	hits	-
v	AH:9cb	stat_value	-
v	CX:98d	stats_left	-
v	DX:990	number_flags	NumberFlags	NUM_ bits of the printed number
v	DX:9b5	total	-	table offset in the loop, then base value of attack and defence
v	BP:990	entry_offset	-	byte offset of the current entry in stat_number_text
v	DI:94a	leftover_text_pos	-	left over DI; the string starts with TXT_CURSOR
v	DI:976	text_pos	-
v	DI:97f	stat_ptr	-
v	DI+SI:95c	cursor	-
v	DX:a34	hits_flags	NumberFlags	NUM_ bits of the hit points
F	0a5d
v	unique:00013000:a7f	base_src	word far*
v	unique:00013500:a7f	stat_pair	word
v	unique:00015700:a7f	stats_store	-
v	unique:00017000:a6a	choice_bits	-
v	AL:ac1	average	-
v	AX:a8a	modifier_sum	-
v	AX:ab9	magnitude	-
v	CX:a7c	count_left	-
v	BX:a9e	chosen_count	-
v	SI:a7a	base_ptr	word*
v	SI:a84	modifier_ptr	-
v	DI:a74	stats_ptr	-
v	ZF:a8e	earth_chosen	-
F	0aca
v	AL:ad5	bonus	-
F	0ae8
v	unique:00017000:af3	choice_bits	-
v	BX:af9	element	-
F	0b0e
v	AL:b1e	icon_frame	-
v	BX:b13	element	-
v	DI:b32	screen_offset	-
F	0b2d
v	BX:b35	element	-
v	DI:b32	screen_offset	-
F	0b68
v	SI:b73	src	-	
F	0bc8
v	unique:10000088:c02	buttons	-
v	unique:1000008c:c1f	held_and_previous	word	low byte: keys held now, high byte: at the last call
v	AL:c72	direction_bits	-
v	AL:cb3	fire_down	-
v	AX:ca9	key_pair	-
v	AH:cc5	new_click	-
v	CX:bd3	mouse_x	-
v	CX:c1c	speed	-	low byte pixels per step, high byte calls since the last increase
v	CX:c42	step	-
v	CH:c30	calls_held	-
v	DX:bd3	mouse_y	-
v	DX:c76	moves_word	-	low byte counts the directions, high byte copied to pointer_speed
v	BL:bd3	mouse_buttons	-
v	BL:bf7	held_keys	-
v	CF:c5b	carry_out	-
v	unique:10000089:cb9	buttons_2	-
v	unique:00078d00:bd3	software_int	-
F	0cd2
v	AL:cd5	scancode	byte	
v	AH:cf6	direction_bit	-
v	BH:d07	held_keys	-
v	DI:ced	key_ptr	byte*	in the code segment
v	CF:cf6	last_key	-
F	0d28
v	unique:00017100:d94	pixels	-
v	CX:d8b	rows_left	-
v	BP:d79	image_ptr	TandyCursorRow*	cursor picture in segment 1a78: 80 bytes of colour, 80 bytes of mask
v	SI:d94	screen_ptr	uint	
v	SI:dc6	next_screen_ptr	uint	
v	DI:d88	save_ptr	word*	
v	SS:d27	cursor_segment	word
v	unique:00017100:d9f	pixels_2	-
v	unique:00017000:dac	pixels_3	-	
v	unique:00015800:da2	save_tail	-
F	0d3e
v	unique:00017100:d94	pixels	-
v	CX:d8b	rows_left	-
v	BP:d79	image_ptr	TandyCursorRow*	row of cursor_tandy_images (segment 1a78): colour, mask 50h further; odd X uses the copy CURSOR_TANDY_PHASE_BYTES further
v	SI:d94	screen_ptr	uint	
v	SI:dc6	next_screen_ptr	uint	
v	DI:d88	save_ptr	-
v	unique:00017100:d9f	pixels_2	-
v	unique:00017000:dac	pixels_3	-	
v	unique:00015800:da2	save_tail	-	
F	0dc9
v	CX:df8	rows_left	-
v	SI:dec	saved_ptr	word*
v	DI:dfb	screen_ptr	uint	
v	DI:e06	next_ptr	uint	last saved byte of the row, then next screen row
v	unique:00013100:dfc	saved_last	-	export: Ghidra does not keep a name for this value
F	0ddf
v	CX:df8	rows_left	-
v	SI:dec	saved_ptr	word*
v	DI:dfb	screen_ptr	uint	
v	DI:e06	next_ptr	uint	last saved byte of the row, then next screen row
v	unique:00013100:dfc	row_tail_src	-	
F	0e09
v	unique:00015800:e5d	save_tail	-
v	unique:00017100:e5b	pixels	-
v	AX:e4e	image_ptr	CgaCursorRow*	
v	CX:e52	rows_left	-
v	SI:e75	screen_ptr	uint	
v	DI:e3c	save_ptr	-
v	CX+AX:e2f	address	-
v	unique:10000034:e09	pointer_row	-	
v	unique:10000032:e66	pixels_2	-	
F	0e81
v	unique:00013100:e9d	saved_tail	-
v	CX:e94	rows_left	-
v	SI:e8e	saved_ptr	word*
v	DI:ea1	screen_ptr	uint	
F	0eac
v	unique:00013000:ed8	saved_src	word far*
v	unique:00013500:ebf	cursor_start	word*
v	AX:eb5	page_segment	-
v	AH:edd	plane_mask	-
v	CX:ed3	rows_left	-
v	SI:ed8	saved_ptr	word*
v	DI:ed8	screen_ptr	word*
v	CF:edd	last_plane	-
F	0eba
v	unique:00013000:ed8	saved_src	word far*
v	unique:00013500:ebf	cursor_start	word*
v	AH:edd	plane_mask	-
v	CX:ed3	rows_left	-
v	SI:ed8	saved_ptr	word*
v	DI:ed8	screen_ptr	word*
v	CF:edd	last_plane	-
F	0ee2
v	unique:00009200:f52	image_src	-
v	unique:00015700:f23	save_store	word far*
v	unique:00093600:f92	image_shift	-
v	unique:1000007b:ee2	save_record	-	
v	AX:eff	page_segment	-
v	AX:f09	row_ptr	word*
v	AX:f5a	shifted_bits	-
v	AH:f2d	read_plane	-
v	AH:fa5	plane_mask	-	in the mask pass the bit shift
v	BX:f20	rows_left	-
v	BP:f77	image_ptr	uint	
v	SI:f23	screen_src	word*
v	DI:f23	dest_ptr	word*
v	CF:fa5	last_plane	-
v	CX+AX:f09	address	-	export: Ghidra does not keep a name for this value
v	unique:00009200:f8c	colour_src	-
v	SI:f7f	draw_ptr	word*
v	BP:f52	mask_ptr	uint	
F	0fbf
v	unique:10000023:104f	crtc_port	-
v	AL:1057	crtc_status	-
v	DX:1054	status_port	word
F	0fea
v	unique:1000004e:fef	crtc_port	-
v	AL:ff7	crtc_status	-
v	DX:1054	status_port	word
v	unique:10000050:104f	crtc_port_2	-
F	1062
v	unique:10000064:10c1	record_or_port	-	cursor_save_ptr of the old page, then the CRTC port
v	unique:10000088:10f4	page_low	byte	
v	AL:10c9	crtc_status	-
v	AX:10d8	new_record_or_port	-	the other cursor save record, then the CRTC port
v	BH:10fa	start_high	byte
v	CF:1068	delay_was_zero	-
v	unique:10000066:1112	crtc_port	-	
F	1068
v	unique:1000005e:108e	record_or_port	-	cursor_save_ptr of the old page, or the CRTC port
v	unique:10000085:10f4	page_low	byte	
v	AL:1096	crtc_status	-
v	AX:10d8	new_record_or_port	-	the other cursor save record, then the CRTC port
v	BH:10fa	start_high	byte
v	CF:1068	delay_was_zero	-
v	unique:10000060:10c1	record_or_port_2	-	cursor_save_ptr of the old page, then the CRTC port
v	unique:10000062:1112	crtc_port	-	
F	1141
v	SF+DX:1170	hit	-
v	SI:1155	area	-
F	118d
v	unique:00013000:11dc	tandy_src	word far*
v	unique:00013500:11a5	image_word	-
v	unique:00015700:11dc	tandy_store	word far*
v	unique:00017000:11a6	image_byte	-
v	unique:10000027:11ad	first_byte	-
v	CX:119c	items_left	-
v	SI:11a2	image_ptr	-
v	DI:119f	shifted_ptr	uint	on Tandy the source pointer
v	DI:11d2	copy_ptr	uint	
v	SI:11dc	shifted_tail	uint	
v	unique:00015800:11bb	shifted_tail_ptr	-	
F	128f
v	unique:00005e00:12f4	plane1_src	byte*
v	unique:00009a00:1300	plane0_src	byte far*
v	unique:00013000:12c7	ega_src	word far*
v	unique:00015700:12c7	ega_store	word far*
v	unique:00015700:1309	cga_store	-
v	AX:12a9	map_mask_word	-
v	AX:1367	left_pixels	-
v	AH:12bd	map_mask	-
v	CX:12c4	units_left	-	words or bytes of the plane or row
v	CH:12f2	count_high	byte	always 0
v	DX:136b	right_pixels	-
v	BX:12af	outer_left	-	planes or rows
v	SI:12b2	src_ptr	word*
v	SI:12eb	planar_ptr	byte*
v	DI:12b4	page_ptr	word*
v	DI:12e7	cga_ptr	uint	
v	DI:1329	tandy_row_ptr	uint	
v	DI:1331	tandy_ptr	uint	
v	SI:1327	tandy_planar_ptr	byte*
v	BH:1333	index_high	byte	always 0
F	13a0
v	unique:00012300:13a5	char_ptr	-
v	unique:00012800:13a5	code	-
v	DI+SI:13af	cursor	-
v	CF+SI+DI:13aa	control	-
F	13a5
v	unique:00012300:13a5	char_ptr	-
v	unique:00012800:13a5	code	-
v	DI+SI:13af	cursor	-
v	CF+SI+DI:13aa	control	-
F	146c
v	unique:00012300:1496	glyph_src	-
v	unique:00012800:1435	glyph_bits	-
v	unique:10000063:146c	page_segment	-
v	unique:10000065:146c	buffer_segment	-
v	AX:1487	glyph_ptr	-
v	AH:1438	inverse_bits	-
v	CL:1460	rows_left	-
v	CX:1493	ega_rows_left	-
v	CH:142e	mask_or_glyph	-	EGA: glyph row; CGA/Tandy: ~text_opaque
v	DX:1433	colours	-	DL = text colour, DH = background
v	DX:14a6	port	-
v	DX:14d4	index_or_data_port	-
v	BL:1455	plane_bit	-
v	BH:1444	pixels	-
v	BP:143c	plane_offset	-
v	DI:145d	row_pos	-
v	DI:14f6	ega_row_ptr	-
v	CF:1457	more_planes	-
v	unique:00012300:1435	planar_glyph_src	-
F	150d
v	unique:00048c00:154f	borrow	-
v	unique:00049000:154f	high_difference	-
v	AL:154b	ch	-
v	CX:154d	value_low	-
v	DX:154f	value_high	-
v	BX:153c	power_ptr	-
v	BP:150c	width_left	-	left over BP; only the digit-printed bit has an effect here
v	BP:1545	width_and_flag	-	bit 15 = a digit was printed
v	DI:1533	end_pos	-
v	CF:154d	carry_out	-
# constants
e	0006	INT9_VECTOR_OFFSET
e	0016	OFF_KEYBOARD_ISR
e	001b	SEG_CODE
e	0021	STACK_TOP
e	003a	SEG_PICTURE
e	0042	SEG_BACKGROUND
e	004f	EGA_PAGE_TOGGLE
e	005e	EGA_PAGE_TOGGLE
e	0079	OFF_BIOS_COMM
e	0083	SEG_DATA
e	0088	DS_CLASS_FLAGS
e	008b	CLASS_COUNT
e	0092	SLOT_RUNEMASTER
e	00a5	DS_CLASS_BASE_STATS
e	00ac	STATS_WORDS
e	00b9	STATS_ALL_WORDS
e	00c1	NAME_RECORD_BYTES
e	00c8	TXT_CURSOR
e	00d0	INT9_VECTOR_OFFSET
e	00e5	SEG_DATA
e	00ea	UI_NOT_SCROLLING
e	0110	SEG_DATA
e	0115	UI_SCROLLING
e	011c	DELAY_SCROLL
e	0134	ANIM_SCROLL_BACK_END
e	0139	SCROLL_STEPS
e	0152	SEG_DATA
e	0162	DS_CLASS_FLAGS
e	016a	ANIM_IDLE_MALE
e	016c	CHOICE_FEMALE
e	0171	ANIM_IDLE_FEMALE
e	017a	DELAY_IDLE
e	018c	SEG_DATA
e	01a3	KEY_ESC
e	01b2	KEY_KP_MINUS
e	01b6	SEG_DATA
e	01c6	HOTSPOT_TABLE_WORDS
e	01d5	DS_HOTSPOT_HANDLERS
e	01f3	SEG_DATA
e	0200	ANIM_BACKWARD
e	0206	CLASS_MASK
e	0209	ANIM_POSITION_MASK
e	020c	SCROLL_STEPS
e	0210	SCROLL_LAST_STEP
e	0216	NAME_BANNER_FRAME_BYTES
e	021c	NAME_BANNER_CLASS_BYTES
e	0225	SEG_NAME_BANNERS
e	022a	NAME_BANNER_SCREEN_POS
e	022d	NAME_BANNER_SIZE
e	0233	SEG_DATA
e	0240	ANIM_BACKWARD
e	0246	CLASS_MASK
e	0249	ANIM_POSITION_MASK
e	024c	SCROLL_STEPS
e	0250	SCROLL_LAST_STEP
e	0256	WEAPON_FRAME_BYTES
e	025c	WEAPON_CLASS_BYTES
e	0265	SEG_WEAPONS
e	026a	WEAPON_SCREEN_POS
e	026d	WEAPON_SIZE
e	0278	ANIM_POSITION_MASK
e	027f	SCROLL_STRIP_BYTES
e	028e	SCROLL_WINDOW_POS
e	0291	SEG_SCROLL_STRIPS
e	0296	VIDEO_FIRST_PLANAR
e	02a6	SCROLL_WINDOW_SKIP
e	02b1	SEQ_MAP_MASK_PLANE0
e	02bf	SCROLL_WINDOW_ROWS
e	02c3	SCROLL_WINDOW_WORDS
e	02e3	SCROLL_WINDOW_ROWS
e	02e7	SCROLL_WINDOW_WORDS
e	0307	SCROLL_WINDOW_ROWS
e	030b	SCROLL_WINDOW_WORDS
e	032b	SCROLL_WINDOW_ROWS
e	032e	SCROLL_WINDOW_WORDS
e	0341	SCROLL_WINDOW_SKIP
e	035d	PLANE_BYTES
e	0361	PLANE2_OFFSET
e	0367	FRAME_BYTES
e	0382	ANIM_BACKWARD
e	039d	ANIM_BACKWARD
e	03a4	ANIM_BACKWARD
e	03a9	ANIM_IDLE
e	03b2	PORTRAIT_LAST_FRAME
e	03b7	SEG_DATA
e	03bc	ANIM_IDLE_FEMALE
e	03c2	DS_CLASS_FLAGS
e	03c6	NOT_FIRST_ANIMATION
e	03cb	CHOICE_FIRST_ANIMATION
e	03d8	ANIM_IDLE_MALE
e	03df	PORTRAIT_LAST_FRAME
e	042c	PORTRAIT_LAST_FRAME
e	0447	SEG_DATA
e	0473	PORTRAIT_SCREEN_POS
e	0476	PORTRAIT_SIZE
e	047c	SEG_DATA
e	0483	VIDEO_FIRST_PLANAR
e	0493	SEQ_MAP_MASK_PLANE0
e	0496	SCREEN_ROW_BYTES
e	0523	SCREEN_ROW_BYTES
e	053b	PLANE_BYTES
e	053f	PLANE2_OFFSET
e	0545	FRAME_BYTES
e	0554	CLASS_MASK
e	0557	SEG_DATA
e	055c	CHOICE_FIRST_ANIMATION
e	0564	CLASS_COUNT
e	0569	DS_PORTRAIT_SEGMENTS
e	057b	PORTRAIT_WORDS
e	059b	ANIM_IDLE_MALE
e	05a0	ANIM_MORPH_TO_MALE
e	05ac	SEG_DATA
e	05b5	NOT_FEMALE
e	05c7	ANIM_IDLE_FEMALE
e	05d8	SEG_DATA
e	05e1	CHOICE_FEMALE
e	05ef	UI_SCROLLING
e	061f	SCROLL_WINDOW_BYTES
e	062f	CLASS_MASK
e	0644	SEG_DATA
e	064f	ANIM_IDLE_MALE
e	0651	CHOICE_FEMALE
e	0658	ANIM_IDLE_FEMALE
e	0668	SEG_DATA
e	067d	ANIM_SCROLL_BACK_START
e	0683	SEG_BACKGROUND
e	068b	SCROLL_WINDOW_BYTES
e	068e	SEG_SCROLL_STRIPS
e	0695	SCROLL_STRIP_ROWS
e	0698	SCROLL_WINDOW_WORDS
e	06ae	SCROLL_STRIP_BYTES
e	06b4	SCROLL_STRIP_WORDS
e	06d5	VIDEO_FIRST_PLANAR
e	06e2	SEG_BACKGROUND
e	06e7	GC_READ_PLANE0
e	06ed	SCREEN_PLANES
e	0700	SCROLL_WINDOW_POS
e	0703	SCROLL_WINDOW_ROWS
e	0706	SCROLL_WINDOW_WORDS
e	070a	SCROLL_WINDOW_SKIP
e	071b	SEG_BACKGROUND
e	0720	SCROLL_WINDOW_POS
e	0723	SCROLL_WINDOW_SKIP
e	073a	PLANE_BYTES
e	073e	FRAME_BYTES
e	0744	PLANE2_OFFSET
e	074a	FRAME_BYTES
e	0759	SEG_DATA
e	0769	UI_BUSY
e	0775	NAME_COMMON_MAX
e	0787	NAME_COMMON_REST_MAX
e	078c	NAME_REST_LIMIT
e	0791	NAME_REST_MAX
e	07a8	NAME_TOTAL_MAX
e	07ad	NAME_FROM_LIMIT
e	07b2	NAME_FROM_MAX
e	07d0	NAME_RECORD_BYTES
e	07e8	TXT_CURSOR
e	07ec	NAME_FROM_COL
e	07ef	NAME_FROM_ROW
e	0805	TXT_END
e	082f	DELAY_IDLE
e	0862	CTYPE_ENTER
e	087b	TXT_END
e	088d	CHAR_UPPER_A
e	0892	CHAR_AFTER_Z
e	0897	ASCII_CASE_BIT
e	0910	SEG_DATA
e	0915	UI_BUSY
e	092b	DS_ELEMENT_BIT_MASKS
e	092f	DS_CLASS_FLAGS
e	0935	DS_ELEMENT_ICON_FRAME
e	093d	DS_ELEMENT_ICON_FRAME
e	0941	SEG_DATA
e	0954	SEG_DATA
e	095f	TEXT_COLOUR_STATS
e	096a	NAME_RECORD_BYTES
e	0974	CHAR_SPACE
e	0982	ARMOUR_CLASS_BASE
e	098a	STAT_NUMBER_VALUE_OFF
e	098d	STATS_SHOWN
e	0997	NEEDS_NO_SPACE
e	099b	NUM_LEADING_SPACE
e	09a1	NUM_MINUS
e	09b5	ATTACK_BASE_RUNEMASTER
e	09cb	BERSERKER_STRENGTH_BONUS
e	0a03	DEFENCE_BASE_RUNEMASTER
e	0a40	HITS_NEED_NO_SPACE
e	0a45	NUM_LEADING_SPACE
e	0a4e	TEXT_COLOUR_STATS
e	0a5d	SEG_DATA
e	0a6a	DS_CLASS_FLAGS
e	0a77	DS_CLASS_BASE_STATS
e	0a7c	STATS_WORDS
e	0a87	STAT_COUNT
e	0a8e	CHOICE_EARTH
e	0a96	CHOICE_FIRE
e	0a9f	CHOICE_AIR
e	0aa8	CHOICE_WATER
e	0acc	STAT_BONUS_BASE
e	0ad8	SEG_STATS_PANEL
e	0adf	STATS_PANEL_POS
e	0ae2	STATS_PANEL_SIZE
e	0ae8	SEG_DATA
e	0af3	DS_CLASS_FLAGS
e	0af9	ELEMENT_LAST
e	0afc	DS_ELEMENT_ICON_FRAME
e	0b00	DS_ELEMENT_BIT_MASKS
e	0b06	DS_ELEMENT_ICON_FRAME
e	0b0e	SEG_DATA
e	0b13	ELEMENT_LAST
e	0b16	DS_ELEMENT_ICON_FRAME
e	0b20	ELEMENT_ICON_FRAMES
e	0b24	ELEMENT_ICON_LOOP_FRAME
e	0b26	DS_ELEMENT_ICON_FRAME
e	0b2d	SEG_DATA
e	0b32	ELEMENT_ICON_POS
e	0b38	DS_ELEMENT_ICON_FRAME
e	0b41	ELEMENT_ICON_FRAME_BYTES
e	0b47	ELEMENT_ICON_BYTES
e	0b50	SEG_ELEMENT_ICONS
e	0b55	ELEMENT_ICON_SIZE
e	0b62	ELEMENT_COUNT
e	0b68	SEG_DATA
e	0b75	CHOICE_FEMALE
e	0b7c	GENDER_ICON_BYTES
e	0b7f	SEG_GENDER_ICONS
e	0b84	GENDER_ICON_POS
e	0b87	GENDER_ICON_SIZE
e	0bd7	POINTER_MAX_X
e	0bdd	POINTER_MAX_X
e	0be0	POINTER_MAX_Y
e	0be6	POINTER_MAX_Y
e	0c1c	POINTER_MIN_STEP
e	0c32	POINTER_SPEEDUP_FRAMES
e	0c39	POINTER_MAX_STEP
e	0c46	DIR_FIRE_KP5
e	0c69	POINTER_MAX_Y
e	0c7b	POINTER_MAX_X
e	0c86	POINTER_MAX_X
e	0c8c	POINTER_MAX_X
e	0ca9	DIR_FIRE_KP5
e	0caf	DIR_FIRE_CTRL
e	0cd7	KBD_EXTENDED_PREFIX
e	0cdf	KEY_LSHIFT
e	0ce9	SCANCODE_MASK
e	0ceb	DIR_FIRE_KP5
e	0ced	CS_POINTER_KEYS
e	0d18	KBD_ACK_BIT
e	0d20	PIC_EOI
e	0d28	VIDEO_FIRST_PLANAR
e	0d3e	SEG_CGA_VIDEO
e	0d43	SEG_DATA
e	0d62	SCREEN_ROW_BYTES
e	0d6c	CGA_BANK_BYTES
e	0d79	CURSOR_IMAGE_OFF_TANDY
e	0d81	CURSOR_TANDY_PHASE_BYTES
e	0d85	DS_CURSOR_SAVE_A
e	0d8b	CURSOR_ROWS
e	0d8e	CGA_BANK_BYTES
e	0d91	TANDY_BANKS_BYTES
e	0dc2	TANDY_BANKS_REWIND
e	0dc9	VIDEO_FIRST_PLANAR
e	0ddf	SEG_DATA
e	0de4	SEG_CGA_VIDEO
e	0de9	DS_CURSOR_SAVE_A
e	0def	CURSOR_TANDY_BANK_STEP
e	0df2	TANDY_BANKS_BYTES
e	0df5	TANDY_BANKS_REWIND
e	0df8	CURSOR_ROWS
e	0e09	SEG_CGA_VIDEO
e	0e0e	SEG_DATA
e	0e32	DS_CURSOR_SAVE_A
e	0e52	CURSOR_ROWS
e	0e58	CGA_BANK_BYTES
e	0e7b	CGA_ROW_BYTES
e	0e81	SEG_DATA
e	0e86	SEG_CGA_VIDEO
e	0e8b	DS_CURSOR_SAVE_A
e	0e91	CGA_BANK_BYTES
e	0e94	CURSOR_ROWS
e	0e9a	CGA_ROW_BYTES
e	0eb5	EGA_PAGE_TOGGLE
e	0eba	SEG_DATA
e	0ec5	SEQ_MAP_MASK_PLANE3
e	0ec8	CURSOR_ROW_SKIP
e	0ed3	CURSOR_ROWS
e	0eff	EGA_PAGE_TOGGLE
e	0f04	SEG_DATA
e	0f0f	CURSOR_ROW_SKIP
e	0f15	GC_READ_PLANE3
e	0f20	CURSOR_ROWS
e	0f29	CURSOR_SCREEN_BYTES
e	0f31	GC_FUNCTION_AND
e	0f3c	SEQ_PORT_LOW
e	0f3e	SEQ_MAP_MASK_ALL
e	0f49	CURSOR_MASK_OFF_EGA
e	0f4c	SCREEN_ROW_BYTES
e	0f4f	CURSOR_ROWS
e	0f66	CURSOR_SCREEN_BYTES
e	0f6a	GC_PORT_LOW
e	0f6c	GC_FUNCTION_OR
e	0f77	CURSOR_IMAGE_OFF_EGA
e	0f7a	SEQ_PORT_LOW
e	0f7c	SEQ_MAP_MASK_PLANE3
e	0f89	CURSOR_ROWS
e	0f99	SCREEN_ROW_BYTES
e	0f9f	CURSOR_SCREEN_BYTES
e	0fa9	GC_FUNCTION_REPLACE
e	0fac	GC_PORT_LOW
e	0fb3	SEQ_PORT_LOW
e	0fea	SEG_BIOS_DATA
e	0ff4	CRTC_TO_STATUS_PORT
e	0ff8	STATUS_VERTICAL_RETRACE
e	103e	SEG_DATA
e	104a	SEG_BIOS_DATA
e	1054	CRTC_TO_STATUS_PORT
e	1058	STATUS_VERTICAL_RETRACE
e	105d	STATUS_VERTICAL_RETRACE
e	1076	VIDEO_FIRST_PLANAR
e	1089	SEG_BIOS_DATA
e	1093	CRTC_TO_STATUS_PORT
e	1097	STATUS_VERTICAL_RETRACE
e	10bc	SEG_BIOS_DATA
e	10c6	CRTC_TO_STATUS_PORT
e	10ca	STATUS_VERTICAL_RETRACE
e	10d8	DS_CURSOR_SAVE_A
e	10e2	DS_CURSOR_SAVE_B
e	10eb	EGA_PAGE_TOGGLE
e	10f4	EGA_PAGE_TOGGLE
e	10fc	EGA_PAGE_TOGGLE
e	1104	EGA_PAGE1_START_WORD
e	1107	EGA_PAGE_TOGGLE
e	110d	SEG_BIOS_DATA
e	1117	CRTC_REG_START_HIGH
e	1133	CRTC_TO_STATUS_PORT
e	1137	STATUS_VERTICAL_RETRACE
e	1168	HOT_AREA_BYTES
e	1195	SEG_CURSOR
e	119c	CURSOR_CGA_ROWS
e	119f	CURSOR_CGA_IMAGE_BYTES
e	11c3	VIDEO_FIRST_PLANAR
e	11cb	SEG_CURSOR
e	11d5	CURSOR_IMAGE_OFF_TANDY
e	11d9	CURSOR_TANDY_WORDS
e	11e6	PAC_PAIR_COUNT_MASK
e	11f3	SEG_CURSOR
e	11fe	PAC_CODES_OFF
e	1205	PAC_SECOND_OFF
e	120c	PAC_FIRST_OFF
e	122b	PAC_LOOKUP_OFF
e	123e	PAC_FIRST_OFF
e	1246	PAC_SECOND_OFF
e	1251	PAC_CODES_OFF
e	125d	PAC_LOOKUP_OFF
e	1260	PAC_LOOKUP_WORDS
e	1267	PAC_LOOKUP_OFF
e	126e	PAC_LOOKUP_PAIR
e	128f	VIDEO_FIRST_PLANAR
e	129f	SEG_PICTURE
e	12a9	SEQ_MAP_MASK_PLANE0
e	12af	SCREEN_PLANES
e	12c4	PLANE_WORDS
e	12dd	SEG_PICTURE
e	12e2	SEG_CGA_VIDEO
e	12ed	SCREEN_ROWS
e	12f0	SCREEN_ROW_BYTES
e	12fa	CGA_PLANE1_TABLE
e	1305	CGA_PLANE0_TABLE
e	130c	CGA_BANK_BYTES
e	1310	CGA_BANK_BYTES
e	1316	CGA_ROW_BYTES
e	131d	SEG_PICTURE
e	1322	SEG_CGA_VIDEO
e	132b	SCREEN_ROWS
e	132e	SCREEN_ROW_BYTES
e	1339	TANDY_PLANE3_LEFT
e	133d	TANDY_PLANE3_RIGHT
e	1349	TANDY_PLANE2_LEFT
e	134d	TANDY_PLANE2_RIGHT
e	1359	TANDY_PLANE1_LEFT
e	135d	TANDY_PLANE1_RIGHT
e	1367	TANDY_PLANE0_LEFT
e	136b	TANDY_PLANE0_RIGHT
e	1373	TANDY_COLOR_REMAP
e	1379	TANDY_COLOR_REMAP
e	1380	TANDY_COLOR_REMAP
e	1386	TANDY_COLOR_REMAP
e	138e	TANDY_BANK_STEP
e	1392	TANDY_BANKS_BYTES
e	1398	TANDY_BANKS_REWIND
e	13a0	SEG_DATA
e	13cb	SEG_DATA
e	13d8	SEG_DATA
e	140b	GLYPH_ROWS
e	1416	DS_FONT
e	1420	SEG_DATA
e	143c	PLANE3_OFFSET
e	1457	PLANE_BYTES
e	145d	SCREEN_ROW_BYTES
e	146c	VIDEO_FIRST_PLANAR
e	1487	DS_FONT
e	148c	SEG_DATA
e	1491	VGA_PORT_HIGH
e	1493	GLYPH_ROWS
e	14a1	GC_PORT_LOW
e	14a3	GC_REG_FUNCTION
e	14aa	SEQ_PORT_LOW
e	14ac	SEQ_REG_MAP_MASK
e	14b0	ALL_PLANES
e	14b7	SEQ_REG_MAP_MASK
e	14c6	SEQ_PORT_LOW
e	14c8	SEQ_REG_MAP_MASK
e	14cc	ALL_PLANES
e	14cf	GC_PORT_LOW
e	14d1	GC_REG_FUNCTION
e	14d5	GC_FUNCTION_VALUE_AND
e	14e0	GC_REG_FUNCTION
e	14e4	GC_FUNCTION_VALUE_OR
e	14e7	SEQ_PORT_LOW
e	14e9	SEQ_REG_MAP_MASK
e	14f6	SCREEN_ROW_BYTES
e	14fb	GC_PORT_LOW
e	14fd	GC_FUNCTION_REPLACE
e	150d	NUM_LEADING_SPACE
e	1513	CHAR_SPACE
e	151a	NUM_MINUS
e	1520	CHAR_MINUS
e	1527	NUM_VALUE_MASK
e	1530	CHAR_0
e	1537	SEG_DATA
e	153c	DS_LARGEST_POWER
e	1541	NUM_WIDTH_GUARD
e	1545	NUM_WIDTH_MASK
e	1549	CHAR_BEFORE_0
e	1559	CHAR_0
e	1561	NUM_DIGIT_PRINTED
e	156c	DS_POWERS_OF_TEN
e	034b	SCROLL_WINDOW_SIZE
e	072a	SCROLL_WINDOW_SIZE
e	03c6	DS_CLASS_FLAGS
e	055c	DS_CLASS_FLAGS
e	05b5	DS_CLASS_FLAGS
e	05e1	DS_CLASS_FLAGS
e	0651	DS_CLASS_FLAGS
e	0b75	DS_CLASS_FLAGS
e	06bb	SCROLL_SHIFT_BYTES
e	06cd	SCROLL_SHIFT_BYTES
e	00a9	DS_WORK_STATS
e	097f	DS_WORK_STATS
e	09b0	DS_WORK_STATS
e	0a74	DS_WORK_STATS
e	0a81	DS_WORK_STATS
e	0e29	CGA_ROW_PAIR_MASK
e	0d5e	TANDY_ROW_GROUP_MASK
e	12f4	PLANE1_OFFSET
e	1333	PLANE3_OFFSET
e	1343	PLANE2_OFFSET
e	1353	PLANE1_OFFSET
F	0273
v	=wVar4	page_segment	-	export: Ghidra does not keep a name for this value
v	=wVar5	buffer_segment	-	export: Ghidra does not keep a name for this value
v	=puVar3	plane_store	-	export: Ghidra does not keep a name for this value
F	0483
v	=wVar1	page_segment	-	export: Ghidra does not keep a name for this value
v	=wVar2	buffer_segment	-	export: Ghidra does not keep a name for this value
F	05e7
v	=pbVar1	next_store_ptr	-	export: Ghidra does not keep a name for this value
F	05ec
v	=pbVar1	next_store_ptr	-	export: Ghidra does not keep a name for this value
F	06d5
v	=puVar2	copy_store	-	export: Ghidra does not keep a name for this value
v	=puVar1	copy_src	-	export: Ghidra does not keep a name for this value
F	128f
v	=wVar1	page_segment	-	export: Ghidra does not keep a name for this value
v	=uVar2	next_tandy_ptr	-	export: Ghidra does not keep a name for this value
