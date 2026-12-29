F	0000
r	void
p	uint	ES	psp_segment
v	unique:00012300:144	src_read	-	
v	unique:00014a00:144	dst_write	-	
v	unique:00078d00:9	system_call	-	
v	AX:9	segment	-	
v	CX:141	bytes_left	uint	
v	SI:13c	src	-	
v	DI:13e	dst	-	
v	CF:10	alloc_error	-	
v	CF:3f	driver_alloc_error	-	
v	CF:75	music_alloc_error	-	
v	SS:ffff	stack_segment	word	
v	unique:00078d00:10	system_call_2	-	
v	unique:00078d00:3f	system_call_3	-	
v	unique:00078d00:fa	system_call_4	-	
e	0000	PROGRAM_END_SEGMENT
e	000b	WORK_BUFFER_PARAGRAPHS
e	0033	SOUND_PARAGRAPHS_SPEAKER
e	003a	SOUND_PARAGRAPHS_S00
e	0065	MUSIC_PARAGRAPHS_ROLAND
e	0070	MUSIC_PARAGRAPHS_ADLIB
e	0088	SEG_DATA
e	009d	IVT_INT9
e	00ad	ISR_INT9_OFFSET
e	00b2	SEG_CODE
e	00b8	IVT_INT24
e	00c8	ISR_INT24_OFFSET
e	00cd	SEG_CODE
e	00d3	IVT_INT80
e	00da	IRET_STUB_SEGMENT
e	00e1	STACK_TOP
e	0127	SAVE_MAGIC_LOW
e	012f	SAVE_MAGIC_HIGH
e	0137	SEG_DATA
e	0141	SAVE_SIZE
e	0164	NEW_GAME_PICTURE_TICKS
F	0179
r	void
v	unique:10000025:18f	ax_high	-	
v	unique:10000027:17f	seed_low	-	
v	AL:18f	value	-	
v	AX:178	caller_ax	-	high byte unset by the callers, harmless (random seed)
v	AX:192	rolls	-	
v	CX:19a	count	-	
e	0179	SCROLL_TICKS_START
F	017f
r	void
v	unique:10000020:18f	ax_high	-	
v	unique:10000022:17f	seed_low	-	
v	AL:18f	value	-	
v	AX:17e	caller_ax	-	high byte unset by the callers, harmless (random seed)
v	AX:192	rolls	-	
v	CX:19a	count	-	
F	01a1
r	void
v	unique:00012300:1b3	src_read	-	
v	unique:00014a00:1cf	dst_write	-	
v	unique:100000a9:1a1	select_segment	-	
v	AL:24b	value	-	
v	CX:1b0	count	-	
v	CX:26a	fill_count	-	
v	CX:271	name_length	-	
v	CX:29f	hero_index	-	
v	BX:265	name_dst	-	
v	BX:286	dst	-	
v	SI:1a6	src	-	
v	DI:1ad	text	-	
v	DI:1d3	hero	HeroRecord *	
v	DI:237	last_char	-	
v	AX+CX+BX:228	entry	-	
v	unique:00012300:1cf	src_read_2	-	
v	unique:00014a00:271	dst_write_2	-	
v	unique:00014a00:233	dst_write_3	-	
v	unique:00014a00:295	dst_write_4	-	
v	unique:00012300:237	src_read_3	-	
v	unique:00014a00:26a	position	-	
v	unique:00012300:271	position_2	-	
v	unique:00014a00:28c	position_3	-	
e	01a8	SEG_DATA
e	01b0	HERO_COUNT
e	01b4	SELECT_PICTURE_BITS
e	01b9	HERO_SIZE
e	01bf	MISC_ALTERNATE_PICTURE
e	01d6	HERO_COUNT
e	0215	HERO_SIZE
e	0226	HERO_NAME_WORD
e	0230	NAME_FIELD_BYTES
e	0250	NAME_TEXT_BYTES
e	0263	ITEM_WORD_CORPSE_FIRST
e	0273	ASCII_QUOTE
e	0276	ASCII_S
e	0284	HOME_NAME_WORD
e	0299	TXT_CURSOR
e	02a0	HERO_COUNT
v	unique:00012300:290	text_pos	-	second name for a value the decompiler splits off
F	02a9
r	void
p	byte	AL	tune	ff stops
v	AL:2bc	tune_number	-	0 stops, 1-8 start a tune
e	02c3	TUNE_COUNT_SPEAKER
e	02e6	DRIVER_PLAY
e	02e8	TUNE_LOOP_FLAG
e	02ea	VOICE_MUSIC
F	02f2
r	void
p	SoundEffect	AL	effect	bit7 ignored, nothing from 11h up
e	02fd	SOUND_EFFECT_COUNT
e	0305	SEG_DATA
e	032b	DRIVER_PLAY
e	032d	VOICE_EFFECT
F	033e
r	void
e	0353	DRIVER_ENTRY_OFFSET
e	0367	DRIVER_CLOSE
F	036f
r	void
v	DI:37e	mailbox	SoundMailbox *	
v	DS:37e	mailbox_segment	word	
e	0383	MAILBOX_STOP
e	0387	MAILBOX_STOP
e	038d	DRIVER_STOP
F	0395
r	void
v	ES:3ba	load_segment	-	
e	0395	MUSIC_DIGIT_DUNGEON
e	03c9	MUSIC_DIGIT_SPEAKER
F	0399
r	void
v	ES:3ba	load_segment	-	
e	0399	MUSIC_DIGIT_OVERLAND
e	03ba	SEG_DATA
e	03c2	MUSIC_DIGIT_ROLAND
e	03c9	MUSIC_DIGIT_SPEAKER
e	03cd	MUSIC_DIGIT_ADLIB
e	03e6	DRIVER_ENTRY_OFFSET
e	0402	DRIVER_INIT_ADLIB
e	0409	DRIVER_INIT_ROLAND
F	0419
r	void
v	unique:00078d00:475	system_call	-	
v	AH+AL:432	answer	-	
v	s-12	saved_ds	word	
v	unique:00078d00:48a	system_call_2	-	
v	unique:00078d00:48e	system_call_3	-	
v	unique:1000004b:419	key	-	
e	042a	SEG_DATA
e	0435	KEY_Y
F	0443
r	void
v	unique:00078d00:475	system_call	-	
v	CX:475	unused_cx	-	
v	DX:475	unused_dx	-	
v	BX:475	unused_bx	-	
v	unique:00078d00:48a	system_call_2	-	
v	unique:00078d00:48e	system_call_3	-	
v	unique:10000022:487	original_video_mode	-	
v	AX:48a	exit_ax	-	AX left by INT 10h; AL is the exit code by accident
e	044b	IVT_INT9
e	045b	IVT_INT24
e	0478	PIT_CH0_MODE3
e	047c	PIT_FULL_BYTE
F	049d
r	void
v	unique:00078d00:4a1	system_call	-	
v	BX:4a1	old_int8_offset	word	
v	ES:4a1	old_int8_segment	word	
v	unique:00078d00:4b7	system_call_2	-	
e	04b2	ISR_INT8_OFFSET
e	04ba	PIT_CH0_MODE3
e	04be	PIT_DIVISOR_BYTE
F	04c5
r	void
v	unique:1000002e:4ce	ticks_left	-	
v	unique:10000032:4ce	ticks_stored	-	
v	unique:1000002f:4ce	ticks_now	-	
v	unique:10000030:4ce	ticks_checked	-	
v	unique:10000031:4ce	ticks_tested	-	
e	04d5	BIOS_TICK_RATIO
e	04e4	PIC_EOI
F	0504
r	byte	AL
F	0507
r	void
v	unique:00078d00:512	mouse_call	-	
v	unique:10000088:541	old_buttons	-	
v	AL:5f2	button_down	-	
v	AH:604	new_click	-	
v	CX:512	mouse_x_doubled	-	
v	CX:514	x	-	
v	CX:581	step	-	
v	CH:56f	hold_ticks	-	
v	DX:512	mouse_y	-	
v	DX:525	speed_state	-	low pixels per tick, high ticks held
v	DX:5a1	ticks_after_up	-	
v	DX:5b5	ticks_after_down	-	
v	BL:512	mouse_buttons	-	
v	BL:536	buttons	-	
v	DI:59a	y	-	
v	CF:59a	carry	-	
v	unique:10000089:5f8	buttons_2	-	
e	0516	POINTER_MAX_X
e	051c	POINTER_MAX_X
e	051f	POINTER_MAX_Y
e	0525	POINTER_MAX_Y
e	0571	POINTER_ACCEL_TICKS
e	0578	POINTER_MAX_SPEED
e	0585	PKEY_KP5
e	05a8	POINTER_MAX_Y
e	05ba	POINTER_MAX_X
e	05c5	POINTER_MAX_X
e	05cb	POINTER_MAX_X
e	05e8	PKEY_KP5
e	05ee	POINTER_KEYS_FIRE
v	AL:562	key_bits	-	
F	0611
r	void
v	AL:614	scancode	byte	
v	AL:653	port_value	-	
v	AH:635	key_bit	-	
v	DI:62c	table_entry	uint	cs:0694
v	CF:635	last_key	-	
e	0616	KBD_EXTENDED_PREFIX
e	0628	SCANCODE_MASK
e	0657	KBD_ACK_BIT
e	065f	PIC_EOI
e	062c	CS_POINTER_KEYS
e	061e	KEY_LSHIFT
F	069a
r	void
v	unique:00017100:706	screen_word	-	
v	unique:10000027:6bf	x	-	
v	unique:10000029:6ba	y	-	
v	CX:6fd	rows_left	-	
v	SS:699	stack_segment	word	
v	unique:00017100:711	old_word	-	
v	BP:6eb	image	PointerRowTandy *	SS:BP, shown as a DS address; AND masks 16 rows on
v	SI:706	screen	uint	
v	SI:738	next	uint	
v	DI:6fa	save	-	
v	unique:00015800:714	save_last	-	
v	unique:00017000:71e	last_byte	-	
e	069a	VIDEO_FIRST_PLANAR
F	06b0
r	void
v	unique:00017100:706	screen_word	-	
v	unique:1000001e:6bf	x	-	
v	unique:10000020:6ba	y	-	
v	CX:6fd	rows_left	-	
v	unique:00017100:711	old_word	-	
v	BP:6eb	image	PointerRowTandy *	SS:BP, shown as a DS address; AND masks 16 rows on
v	SI:706	screen	uint	
v	SI:738	next	uint	
v	DI:6fa	save	w*	
v	unique:00015800:714	save_last	-	
v	unique:00017000:71e	last_byte	-	
e	06b0	SEG_CGA_VIDEO
e	06b5	SEG_DATA
e	06d0	TANDY_ROW_MASK
e	06d4	SCREEN_ROW_BYTES
e	06de	CGA_BANK_BYTES
e	06eb	SS_POINTER_SPRITE
e	06f3	TANDY_POINTER_COPY_BYTES
e	06fd	POINTER_ROWS
e	0700	CGA_BANK_BYTES
e	0703	TANDY_BANKS_BYTES
e	0734	TANDY_BANKS_REWIND
F	073b
v	unique:00013100:76e	save_tail	-	export: Ghidra does not keep a name for this value
r	void
v	CX:76a	rows_left	-	
v	DI:76d	screen	uint	
v	DI:778	next	uint	
v	SI:75e	save	-	
v	unique:00013100:76e	save_last	uint *	
e	073b	VIDEO_FIRST_PLANAR
F	0751
v	unique:00013100:76e	save_tail	-	export: Ghidra does not keep a name for this value
r	void
v	CX:76a	rows_left	-	
v	DI:76d	screen	uint	
v	DI:778	next	uint	
v	SI:75e	save	-	
v	unique:00013100:76e	save_last	uint *	
e	0751	SEG_DATA
e	0756	SEG_CGA_VIDEO
e	0764	TANDY_BANKS_BYTES
e	0767	TANDY_BANKS_REWIND
e	076a	POINTER_ROWS
F	077b
r	void
v	unique:00015800:7cf	save_last	-	
v	unique:00017100:7cd	screen_word	-	
v	unique:1000001e:78a	x	-	
v	unique:10000020:785	y	-	
v	CX:7c4	rows_left	-	
v	CX+AX:7a1	address	-	
v	BP:7c2	image	PointerRowCga *	SS:BP, 16 rows of picture then 16 of mask, one set per shift
v	SI:7e7	screen	uint	
v	DI:7ae	save	w*	
v	unique:10000040:7d8	last_byte_word	-	
e	077b	SEG_CGA_VIDEO
e	0780	SEG_DATA
e	079b	CGA_ROW_MASK
e	07b1	SS_POINTER_SPRITE
e	07c4	POINTER_ROWS
e	07ca	CGA_BANK_BYTES
e	07ed	CGA_ROW_BYTES
F	07f3
v	unique:00013100:80f	save_tail	-	export: Ghidra does not keep a name for this value
r	void
v	unique:00013100:80f	save_last	uint *	
v	CX:806	rows_left	-	
v	DI:813	screen	uint	
v	SI:800	save	-	
e	07f3	SEG_DATA
e	07f8	SEG_CGA_VIDEO
e	0803	CGA_BANK_BYTES
e	0806	POINTER_ROWS
e	080c	CGA_ROW_BYTES
F	081e
r	void
v	unique:00013000:848	save_read	-	
v	unique:10000020:81e	screen_start	word	
v	AX:827	page_segment	-	
v	AH:84d	plane_mask	-	
v	CX:843	rows_left	-	
v	CF:84d	last_plane	-	
v	DI:848	screen	byte *	
v	SI:82f	save	-	
e	081e	SEG_DATA
e	0827	EGA_PAGE_TOGGLE
e	0838	SEQ_MAP_MASK_PLANE3
e	0843	POINTER_ROWS
F	0852
r	void
v	unique:00009200:8c0	image_read	-	
v	unique:00015700:891	save_write	-	
v	unique:00093600:900	shift	-	
v	AX:86a	page_segment	-	
v	AX:8c8	shifted_row	-	
v	AH:89b	plane	-	
v	AH:913	mask_or_shift	-	
v	BX:88e	rows_left	-	
v	BP:8b7	image	uint	offset in the stack segment
v	CF:913	last_plane	-	
v	unique:00009200:8fa	image_read_2	-	
v	CX+AX:874	address	-	
v	SI:8ed	screen_row	byte *	
v	SI:891	screen_last	byte *	
v	AX:874	screen_top	byte*	
v	DI:87c	save	-	
e	086a	EGA_PAGE_TOGGLE
e	086f	SEG_DATA
e	0883	GC_READ_PLANE3
e	088e	POINTER_ROWS
e	0897	POINTER_PLANE_BYTES
e	089f	GC_FUNCTION_AND
e	08aa	SEQ_PORT_LOW
e	08ac	SEQ_MAP_MASK_ALL
e	08b7	SS_POINTER_MASK_EGA
e	08ba	SCREEN_ROW_BYTES
e	08bd	POINTER_ROWS
e	08d4	POINTER_PLANE_BYTES
e	08d8	GC_PORT_LOW
e	08da	GC_FUNCTION_OR
e	08e5	SS_POINTER_PLANES_EGA
e	08e8	SEQ_PORT_LOW
e	08ea	SEQ_MAP_MASK_PLANE3
e	08f7	POINTER_ROWS
e	0907	SCREEN_ROW_BYTES
e	090d	POINTER_PLANE_BYTES
e	0917	GC_FUNCTION_REPLACE
e	091a	GC_PORT_LOW
e	0921	SEQ_PORT_LOW
v	BP:8fa	second_image	uint	offset in the stack segment
v	unique:10000069:8fa	screen_next	-	export: a stored name breaks the decompiler here
F	092d
r	void
p	uint	CX	x
p	byte	BL	y
p	uint	DX	width
p	uint	AX	height
v	BH:92c	initial_last_piece	-	not set here, only keeps one random piece from repeating
F	0930
r	void
p	uint	CX	x
p	byte	BL	y
p	uint	DX	width
p	uint	AX	height
p	ColourMap*	SI	colour_map	6 colours, [3] fills the inside
v	BH:92f	initial_last_piece	-	not set here, only keeps one random piece from repeating
e	0934	WINDOW_BORDER
e	0937	WINDOW_BORDER
e	093a	WINDOW_INSIDE_X
e	093d	SEG_DATA
e	094b	SEG_DATA
e	0954	WINDOW_CORNER_WIDTH
e	0957	WINDOW_CORNER_WIDTH
e	0961	BLIT3_ENTRY
e	0977	BLIT3_FLIP_V_ENTRY
e	0981	WINDOW_CORNER_WIDTH
e	0984	WINDOW_CORNER_WIDTH
e	0987	WINDOW_BORDER
e	098a	WINDOW_BORDER
e	0990	BLIT3_ENTRY
e	09a6	BLIT3_MIRROR_H_ENTRY
e	09b0	WINDOW_BORDER
e	09b2	WINDOW_BORDER
e	09b5	WINDOW_CORNER_IMAGE
e	09bc	WINDOW_CORNER_DIMS
F	09c2
r	void
p	uint	CX	x
p	byte	BL	y
p	byte	AL	height
p	byte	AH	last_piece	piece not to be drawn next, callers leave it undefined
p	cp	DI	blitter	blit3 or its horizontal mirror
v	AL:9cc	random	-	
v	BH:9c4	height_left	-	
v	CF:9fb	more	-	
e	09cf	WINDOW_PIECE_MASK
e	09d8	WINDOW_EDGE_V_BYTES
e	09e1	WINDOW_EDGE_V_DIMS
e	09f8	WINDOW_PIECE_SIZE
e	09fb	WINDOW_PIECE_SIZE
F	0a01
r	void
p	uint	CX	x
p	byte	BL	y
p	uint	DX	width
p	byte	BH	last_piece	piece not to be drawn next, callers leave it undefined
p	cp	DI	blitter	blit3 or blit3_flip_v
v	AL:a09	random	-	
v	DX:a01	width_left	-	
v	CF:a2e	more	-	
e	0a0c	WINDOW_PIECE_MASK
e	0a15	WINDOW_EDGE_H_BYTES
e	0a1e	WINDOW_CORNER_DIMS
e	0a2b	WINDOW_PIECE_SIZE
e	0a2e	WINDOW_PIECE_SIZE
F	0a34
r	void
v	unique:00017100:bd8	saved_attack_bonus	-	
v	unique:00017100:bdc	saved_defence_bonus	-	
v	unique:00017100:c7a	hp	-	
v	AX:b4b	value	-	
v	AX:c23	stat_value	word	
v	CX:aba	x	-	
v	DH:c31	blank_flags	-	
v	BL:b27	y	-	
v	BH:bb6	rows_left	-	
v	BP:c10	layout	-	
v	DI:aa3	index	-	
v	DI:bd5	hero	-	
v	SS:a33	stack_segment	word	
e	0a37	SCREEN_RIGHT_MARGIN_X
e	0a40	SCREEN_ROWS
e	0a4d	SCREEN_ROWS
e	0a58	SCREEN_WIDTH
e	0a5e	SCREEN_BOTTOM_MARGIN_Y
e	0a67	INV_PANEL_X
e	0a6a	INV_PANEL_Y
e	0a6d	INV_PANEL_WIDTH
e	0a70	INV_PANEL_HEIGHT
e	0a7c	SLOT_CORNER_DIMS
e	0a82	SLOT_GRID_Y
e	0a84	SLOT_GRID_X
e	0a87	SLOT_MIRROR_Y
e	0a89	SLOT_MIRROR_X
e	0a8c	SLOT_COLUMNS
e	0a95	SLOT_GRID_Y
e	0a97	SLOT_BUTTONS_X
e	0aba	BUTTON_X_LEFT
e	0abd	BUTTON_Y_TOP
e	0ac4	BUTTON_X_RIGHT
e	0ac9	BUTTON_Y_BOTTOM
e	0acc	SEG_DATA
e	0ad1	BUTTON_DIMS
e	0adb	SEG_DATA
e	0ae7	CROSS_COLOUR_MAP
e	0aec	CROSS_IMAGE
e	0aef	BUTTON_X_RIGHT
e	0af2	BUTTON_Y_TOP
e	0af5	CROSS_DIMS
e	0af8	SEG_OBJECT_GFX
e	0b00	STATS_PANEL_X
e	0b03	STATS_PANEL_Y
e	0b06	STATS_PANEL_WIDTH
e	0b09	STATS_PANEL_HEIGHT
e	0b0f	STATS_LINES_YX
e	0b12	STATS_LINE_X
e	0b15	STATS_LINE_WIDTH
e	0b18	STATS_LINE_COLOUR_FIRST
e	0b1b	SEG_DATA
e	0b2a	STATS_LINE_COLOUR_LAST
e	0b35	SEG_DATA
e	0b3a	BORDER_TOP_LEFT
e	0b3f	BORDER_TOP_Y
e	0b42	BORDER_TOP_LEFT_DIMS
e	0b48	BORDER_TILES_X
e	0b4b	BORDER_TILES
e	0b50	BORDER_TOP
e	0b53	BORDER_TOP_Y
e	0b56	BORDER_TILE_DIMS
e	0b5e	BORDER_TILE_WIDTH
e	0b64	BORDER_RIGHT_DIMS
e	0b67	BORDER_TOP_Y
e	0b6a	BORDER_TOP_RIGHT
e	0b72	BORDER_BOTTOM_LEFT_Y
e	0b75	BORDER_BOTTOM_LEFT_DIMS
e	0b7b	BORDER_TILES_X
e	0b7e	BORDER_TILES
e	0b83	BORDER_BOTTOM
e	0b86	BORDER_BOTTOM_Y
e	0b89	BORDER_TILE_DIMS
e	0b91	BORDER_TILE_WIDTH
e	0b97	BORDER_RIGHT_DIMS
e	0b9a	BORDER_BOTTOM_Y
e	0b9d	BORDER_BOTTOM_RIGHT
e	0ba3	BORDER_LEFT_YX
e	0ba9	BORDER_LEFT_DIMS
e	0bac	BORDER_LEFT
e	0bb3	BORDER_LEFT_ROWS
F	0bbd
r	void
v	unique:00017100:bd8	saved_attack_bonus	-	
v	unique:00017100:bdc	saved_defence_bonus	-	
v	unique:00017100:c7a	hp	-	
v	AX:c23	stat_value	word	
v	AX:c63	value	-	
v	CX:c13	index	-	
v	CH:c16	zero_high	-	
v	DH:c31	blank_flags	-	
v	BP:c10	layout	-	
v	DI:bd5	hero	-	
e	0bbd	SEG_DATA
e	0bc5	STATS_TEXT_X
e	0bc8	STATS_TEXT_Y
e	0bca	STATS_TEXT_COLOUR
e	0bcc	STATS_TEXT_WIDTH
e	0bcf	STATS_TEXT_HEIGHT
e	0beb	FLAG_OFF
e	0bf0	FLAG_OFF
e	0c08	SEG_DATA
e	0c13	STATS_COUNT_LAST
e	0c1e	STAT_BYTE_FIRST
e	0c27	STATS_HP_FIELD
e	0c2c	TWO_DIGITS
e	0c31	NUM_BLANK_1
e	0c34	ONE_DIGIT
e	0c39	NUM_BLANK_2
e	0c59	ARMOUR_DISPLAY_BASE
e	0c5c	ASCII_PLUS
e	0c69	ASCII_MINUS
e	0c71	ONE_DIGIT
e	0c75	NUM_BLANK_1
F	0c85
r	void
v	unique:00017100:d15	experience_hi	-	
v	DX:c90	hero_index	-	
v	DI:cc3	hero	-	
v	DI:cef	cursor_pos	-	
v	DX+DI:ce2	cursor	-	
e	0c85	SEG_DATA
e	0c8a	PORTRAIT_X
e	0c8d	PORTRAIT_Y
e	0ca9	HERO_BANK_BYTES
e	0cae	PORTRAIT_FRAME
e	0cba	PORTRAIT_SPACING
e	0cbe	HERO_COUNT
e	0ccd	HOME_NAME_WORD
e	0cd2	HERO_NAME_FROM_HOME_WORD
e	0cde	MESSAGE_WIDTH_LAST
e	0cf5	CLASS_NAME_WORD
e	0d09	STEED_NAME_WORD
F	0d39
r	HeroRecord*	DI
v	AX:daa	bonus	-	
v	BX:d6d	item_offset	-	
v	BH:d5c	zero_high	byte	
v	BP:d44	index	-	
v	BP:d57	slot	-	
v	DI:d39	hero	-	
v	CF:d4f	more	-	
v	BH:d90	high_byte	byte	
v	unique:00017000:d7a	param_or_offset	-	
v	unique:00017000:d9e	song_offset	-	
F	0d3c
r	void
p	HeroStatView*	DI	hero
v	AX:daa	bonus	-	
v	BX:d6d	item_offset	-	
v	BH:d5c	zero_high	byte	
v	BP:d44	index	-	
v	BP:d57	slot	-	
v	CF:d4f	more	-	
v	BH:d90	high_byte	byte	
v	unique:00017000:d7a	param_or_offset	-	
v	unique:00017000:d9e	song_offset	-	
e	0d44	STAT_BYTES_LAST
e	0d57	EQUIP_SLOT_LAST
e	0d72	ITEMF_TYPE_BITS
e	0d7f	STAT_INDEX_MASK
e	0d94	SONG_NONE
e	0d9b	SONG_MASK
e	0db4	SONG_DEFENCE_FIELD
e	0dbd	SONG_DEFENCE_FACTOR
F	0dc7
r	void
p	byte*	SI	corner_image
p	uint	CX	x
p	byte	BL	y
p	uint	DI	columns
p	uint	AX	mirror_dx
p	byte	BH	mirror_dy
p	uint	DX	dims	rows<<8 or words
v	BP:dc7	rows_left	-	
v	CX:dcd	slot_x	-	
v	DI:dd5	columns_left	-	
e	0dd1	SLOT_SIZE
e	0dd8	SLOT_SIZE
F	0de2
r	void
v	unique:00017100:eb8	name_words	word	
v	AX:de5	slot	-	
v	AH:ec5	y	-	
v	CX:e04	x	-	
v	DX:df8	column	-	
v	DX:e60	next_colour	-	
v	BX:ebf	equip_slot	-	
v	DI:de2	hero	-	
v	DX+DI:ed4	cursor	-	
v	unique:00017000:e1a	item	-	
e	0de5	INVENTORY_LAST
e	0de8	ITEM_ICON_ROW2_Y
e	0ded	SLOT_COLUMNS
e	0df2	SLOT_COLUMNS
e	0df5	ITEM_ICON_ROW1_Y
e	0e04	ITEM_ICON_X
e	0e0b	ITEM_ICON_SIZE
e	0e10	ITEM_ICON_COLOUR
e	0e53	ITEM_ICON_IMAGE
e	0e5a	OUTLINE_UNCHANGED
e	0e5d	FIELD_AFTER_EQUIPMENT
e	0e6b	FIELD_AFTER_EQUIPMENT
e	0e70	OUTLINE_HELD
e	0e75	OUTLINE_HELD_EQUIPPED
e	0e78	OUTLINE_HELD
e	0e7d	OUTLINE_EQUIPPED
e	0e8b	SEG_DATA
e	0e93	TXT_CURSOR
e	0e97	MESSAGE_WIDTH_LAST
e	0e9a	MSG_CLOSE
e	0e9e	TXT_ITEM_WORD
e	0eab	MSG_CLOSE
e	0ec2	TXT_ITEM_WORD
e	0ec5	ITEM_WORD_NONE
e	0edb	CANNOT_USE_NAME_BASE
F	0eec
r	void
p	ImageOffset	SI	image	in segment 1d47
p	uint	CX	x
p	byte	BL	y
p	uint	DX	outline_colour	1 = no outline
v	unique:10000018:f04	offset_index	-	
v	CX:f1b	draw_x	-	
v	DX:f08	colour	-	
v	BL:f1f	draw_y	-	
v	BP:ef2	pass	-	8 directions, then 0 the icon itself
e	0eec	OPCODE_NOP
e	0ef2	OUTLINE_POINTS
e	0ef5	OUTLINE_UNCHANGED
e	0f08	OUTLINE_UNCHANGED
e	0f0b	OPCODE_RET
e	0f16	OUTLINE_UNCHANGED
e	0f1b	SS_OUTLINE_DX
e	0f1f	SS_OUTLINE_DY
e	0f23	SEG_TILES
e	0f28	ITEM_ICON_DIMS
F	0f3a
r	void
v	BL:f5e	y	-	
v	BP:f46	portraits_left	-	
e	0f3a	PORTRAIT_FRAME_COLOURS
e	0f3f	SEG_DATA
e	0f44	PORTRAIT_FRAME_Y
e	0f46	HERO_COUNT
e	0f4a	PORTRAIT_FRAME_IMAGE
e	0f4d	PORTRAIT_FRAME_DIMS
e	0f50	PORTRAIT_FRAME_MIRROR_X
e	0f53	PORTRAIT_FRAME_MIRROR_Y
e	0f55	PORTRAIT_FRAME_X
e	0f5e	PORTRAIT_SPACING
e	0f65	PORTRAIT_END_IMAGE
e	0f68	PORTRAIT_END_X
e	0f6b	PORTRAIT_END_TOP_Y
e	0f6e	PORTRAIT_END_DIMS
e	0f74	PORTRAIT_END_IMAGE
e	0f77	PORTRAIT_END_X
e	0f7a	PORTRAIT_END_BOTTOM_Y
e	0f7d	PORTRAIT_END_DIMS
e	0f83	PORTRAIT_JOINT_Y
e	0f8b	PORTRAIT_JOINT_X
e	0f8e	PORTRAIT_JOINT_DIMS
e	0f91	PORTRAIT_JOINT_IMAGE
e	0f99	PORTRAIT_SPACING
F	0fb2
r	void
p	uint	CX	x
p	byte	BL	y
p	byte	BH	colour	palette index
v	unique:10000022:fc0	next_index	-	
v	CX:fba	draw_x	-	
v	BX:fb7	y_and_colour	-	
v	SI:fe5	index	-	
e	0fb7	OVAL_Y
e	0fba	OVAL_X
e	0fbd	OVAL_FIRST_WIDTH
e	0fd0	OVAL_INSETS
e	0fc0	CS_OVAL_INSETS
e	0fd6	CS_OVAL_INSETS
F	0feb
r	void
v	unique:00012400:1001	count_ptr	-	
v	unique:00017100:105f	image_start	-	
v	AL:100d	cell_x	-	
v	AL:108e	value	-	
v	AX:1057	icon_offset	-	
v	#23fb25c3646:108e	items_left	-	
v	DX:ffc	bytes_left	-	
v	BX:1004	cell_y	-	
v	SI:108d	record	-	
e	0feb	SEG_DATA
e	0ffc	FLOOR_RECORD_HEADER
e	1004	CELL_LOW_NIBBLE
e	1025	FLOOR_ITEM_X
e	1029	ROOM_ORIGIN_Y
e	1033	FLOOR_RECORD_HEADER
e	1065	FLOOR_ITEM_IMAGES
e	1069	FLOOR_ITEM_ROW_BYTES
e	1071	FLOOR_ITEM_CELL_ROWS
e	107a	SEG_TILES
F	109a
r	void
p	uint	BX	object_code	0f0h + actor index
v	unique:00017000:1105	cell_y	-	
v	AX:10c3	index	-	
v	DX:10e7	flags_and_set	-	high byte Actor.flags, low frame table number
v	unique:00017100:10b2	stats	-	
v	BP:1142	frame_entry	-	
v	BX:10b5	bank	-	
v	BL:109a	value	-	
v	DI:1150	outline_cycle	-	
v	DI:10dc	actor	Actor *	
v	BL:1147	byte_value	-	
e	109a	OBJ_ACTOR
e	109d	ACTOR_FIRST_MONSTER
e	10a8	NO_POINTER
e	10b8	DS_MONSTER_SPRITE_FILES
e	10bc	SIZE_CLASS_HERO
e	10c1	SIZE_CLASS_HERO
e	10c9	ACTOR_FLAGS_DRAWN
e	10df	SEG_HERO_SPRITES
e	10e7	SIZE_CLASS_HERO
e	10fc	HERO_BANK_BYTES
e	1120	ROOM_ORIGIN_X
e	1124	ACTOR_ORIGIN_Y
e	1139	SIZE_CLASS_HERO
e	113e	SS_ACTOR_OFFSET_TABLES
e	114a	SPRITE_FRAME_UNIT
e	1167	OUTLINE_CYCLE_MASK
e	1172	OPCODE_NOP
e	117b	OPCODE_RET
F	1182
r	void
v	unique:00013000:1197	src_read	-	
v	AX:1198	effect	-	
v	CX:118f	entries_left	-	
v	SI:1192	src	-	
v	DI:1197	dst	-	
v	DI:11ac	next_dst	-	
e	1182	SEG_DATA
e	119b	CELL_LOW_NIBBLE
e	119e	FLASH_LAST_FRAME_A
e	11a3	FLASH_LAST_FRAME_B
F	11b3
r	void
p	uint	BX	object_code	10h + index in effect_flashes
v	unique:00012800:11be	value	-	
v	AX:11c7	cell_x	-	
v	BX:11b3	index	-	
v	BX:11c9	cell_y	-	
v	BX:11e4	y	-	
v	SI:11fa	frame	-	
v	unique:00012800:11e9	packed_value	-	
e	11b3	OBJ_EFFECT_FLASH
e	11c9	CELL_LOW_NIBBLE
e	11e0	ROOM_ORIGIN_X
e	11e4	ACTOR_ORIGIN_Y
e	11fa	CELL_LOW_NIBBLE
e	1209	BURST_IMAGES
e	120d	SEG_TILES
F	1215
r	void
p	uint	BX	object_code	40h + continuous spell slot
p	uint	DI	screen_offset
v	AL:1227	effect	-	
v	BL:1215	node_index	byte	
v	BX:1237	frame	-	
v	BH:1215	zero_high	byte	
e	1215	OBJ_STATIONARY_SPELL
e	1227	RUNE_DAMAGE
e	1247	SPELL_IMAGE_BYTES
e	124b	SPELL_IMAGES
e	1250	SEG_TILES
e	1255	SPELL_IMAGE_DIMS
F	125c
r	void
p	uint	BX	object_code	50h + index in missile_list
v	AL:1270	cell_x	-	
v	AL:12ae	effect	-	
v	AL:12bf	motion	-	
v	#7ff4f88f27c:12bf	rotated	-	
v	AX:12bd	value	-	
v	AX:12c7	half_step	-	
v	BX:1272	cell_y	-	
e	125c	OBJ_MISSILE
e	1272	CELL_LOW_NIBBLE
e	1275	ROOM_SIZE
e	127a	ROOM_SIZE
e	1292	ROOM_ORIGIN_X
e	1296	MISSILE_ORIGIN_Y
e	129e	CELL_LOW_NIBBLE
e	12ae	RUNE_DAMAGE
e	12d7	MISSILE_IMAGE_BYTES
e	12de	MISSILE_IMAGES
e	12e2	MISSILE_IMAGE_DIMS
e	12e5	SEG_TILES
F	12ed
r	void
v	CX:1321	bank	-	
v	SI:12fd	hero_index	-	
v	DI:12fa	misc_flags	-	
v	AL+DX:132f	digits	-	
v	AL:1302	file_number	-	
e	12ed	SEG_HERO_SPRITES
e	12f2	SEG_DATA
e	12f7	DS_PARTY_SPRITE_FILES
e	1302	HERO_SPRITE_FILE_FIRST
e	1304	MISC_ALTERNATE_PICTURE
e	1309	HERO_SPRITE_FILE_ALTERNATE
e	130d	HERO_SIZE
F	1316
r	void
v	unique:1000001a:1316	sprite_segment	-	
v	CX:1321	bank	-	
v	AL+DX:132f	digits	-	
e	131e	DS_MONSTER_SPRITE_FILES
e	1327	SEG_DATA
e	1338	HERO_BANK_BYTES
F	1350
r	void
v	AL:135f	random	-	
e	1350	SEG_DATA
e	1366	SFX_RETREAT_ALARM
e	136b	SEG_TILES
e	1378	RETREAT_ICON_A_IMAGE
e	137b	RETREAT_ICON_X
e	137e	RETREAT_ICON_A_Y
e	1381	RETREAT_ICON_A_DIMS
e	1391	RETREAT_ICON_B_IMAGE
e	1394	RETREAT_ICON_X
e	1397	RETREAT_ICON_B_Y
e	139a	RETREAT_ICON_B_DIMS
F	13a0
r	void
v	unique:10000064:13ac	buttons	-	
v	unique:10000068:145b	ticks_left	-	
v	SF+DX:143d	hit	-	
v	unique:10000065:142c	buttons_2	-	
v	unique:10000066:144f	buttons_3	-	
e	13c7	SEG_DATA
e	13dc	FRAME_TICKS
e	1414	SEG_DATA
e	1437	DUNGEON_AREAS_BYTES
F	1466
r	void
p	HeroRecord*	DI	hero
v	unique:10000060:14b1	buttons	-	
v	unique:1000008f:6360	saved_target	-	
v	AX:634f	action_mode	-	
v	BL:1487	key	-	
v	BL:1491	command	-	0-3 hero, 4-9 index into dungeon_key_handlers
v	DI:14be	caster	-	
e	1485	KEY_F10
e	1491	KEY_F1
e	1496	FUNCTION_KEY_HEROES
e	14a2	DUNGEON_KEY_COUNT
F	14bd
r	void
e	14d0	HERO_RUNEMASTER
e	14e7	KEY_1
e	14ed	ACTION_CLASS
F	150b
r	void
e	1511	SEG_DATA
e	1516	FORCED_DISK_MENU
F	152a
r	void
p	HeroRecord*	DI	hero
v	unique:00012300:8309	rune_ptr	-	
v	unique:00012800:8309	rune	-	
v	unique:00017000:156e	old_flags	-	
v	unique:00017000:15a0	old_steps	-	
v	unique:1000001f:15ef	status	-	
v	AL:16bd	occupancy	-	
v	AX:154c	column	-	
v	AX:158b	value	-	
v	CX:15cf	path_goal	-	
v	BL:156c	row	-	
v	BX:1537	index	-	
v	BX:1558	row_index	-	
v	BP:165c	count	-	
v	SI:1652	door	-	
v	DI:82fb	fill	word *	
v	DI:8306	dst_rune	-	
v	ZF+DH:1685	path	-	
v	BX:8314	runes	Rune *	
v	unique:00014a00:830a	rune_ptr_2	-	
v	SI:8309	src_rune	-	
v	unique:10000060:152f	mouse_y	-	
v	BL+BH:82c0	power_roll	-	
v	unique:00015700:8304	fill_write	-	
v	BH:15b1	zero_high	-	
e	1534	ROOM_ORIGIN_Y
e	1539	ROOM_ORIGIN_X
e	153d	ROOM_CLICK_X_HALF_TILE
e	155c	ROOM_SIZE
e	1564	ROOM_SIZE
e	1589	ROOM_SIZE
e	15bb	OCC_FIXTURE_END
e	15d1	ROOM_SIZE
e	15e1	OCC_ACTOR
e	15e7	NO_CHOICE
e	15eb	PATH_NOT_PLANNED
e	160c	PATH_NOT_PLANNED
e	1632	TILE_FIRST_FLOOR
e	1639	ACTION_BITS_OPEN_SHUT
e	1664	HERO_COUNT
e	166a	PATH_NOT_PLANNED
e	166e	HERO_SIZE
e	1675	ROOM_SIZE
e	1688	PATH_NOT_PLANNED
e	1690	MISC_INVULNERABLE
e	16a9	OCC_ACTOR
e	16b1	ROOM_SIZE
e	16d3	EFFECT_KIND_TELEPORT
v	unique:00015700:8304	fill_pos	-	second name for a value the decompiler splits off
F	16d8
r	void
v	unique:00078d00:16e5	dos_call	-	
v	AX:16e5	file_handle	-	
v	CF:16e5	open_error	-	
v	unique:00078d00:16fb	system_call_2	-	
e	16da	SEG_DATA
e	16df	DS_WORLD_DISK_PROBE
F	1700
r	void
v	unique:00078d00:170d	dos_call	-	
v	AX:170d	file_handle	-	
v	CF:170d	open_error	-	
v	unique:00078d00:16fb	system_call_2	-	
e	1702	SEG_DATA
e	1707	DS_DUNGEON_DISK_PROBE
F	1721
r	void
v	unique:00078d00:172e	dos_call	-	
v	AX:172e	file_handle	-	
v	CF:172e	open_error	-	
v	unique:00078d00:16fb	system_call_2	-	
e	1723	SEG_DATA
e	1728	DS_GAME_DISK_PROBE
F	1742
r	void
v	unique:10000082:176f	dead_mask	-	
v	DI:1784	hero_index	-	
v	CX:1760	count	-	
v	BX:179f	slot	-	
v	DI:175d	each_hero	HeroRecord*	
v	DI:179a	hero	-	
v	SF+BP+BX+CX:1793	place	-	
v	SS:1741	stack_segment	word	
e	1745	SEG_DATA
e	174a	SONG_NONE
e	1760	HERO_COUNT
e	1769	HERO_FIELD_HP_MAX
e	176c	HERO_FIELD_HP
e	176f	HERO_SIZE
e	178f	CORPSE_FIRST
e	179f	INVENTORY_LAST
e	17b6	HERO_COUNT
e	17b9	INVENTORY_LAST
e	17bf	QUEST_ITEM_KEY_FIRST
e	17c3	QUEST_ITEM_END
e	17ca	HERO_SIZE
e	17f6	STACK_TOP
F	1806
r	void
v	unique:10000044:188f	key	-	
v	unique:10000047:1867	buttons	-	
v	unique:1000004b:1897	ticks_left	-	
v	unique:1000005a:181c	saved_locks_low	word	
v	unique:1000005c:181c	saved_locks_high	word	
v	DI:1805	caller_di	-	
v	AX+CX+BX:1844	town_name	-	
v	DX+DI:1853	cursor	-	
v	AL+DX:185e	digits	-	
v	unique:10000048:1887	buttons_2	-	
v	unique:10000049:18a7	buttons_3	-	
e	1810	MAP_WINDOW_X
e	1813	MAP_WINDOW_Y
e	1816	MAP_WINDOW_WIDTH
e	1819	MAP_WINDOW_HEIGHT
e	181f	SEG_DATA
e	183f	SITE_NAME_WORD
e	1847	MAP_TITLE_COLUMNS
e	186d	FRAME_TICKS
F	18ae
r	void
e	18ae	MAP_COLOURS
e	18b4	SEG_DATA
e	18b9	MAP_LAST_ROW
e	18c8	SCREEN_ROW_BYTES
e	18d9	MAP_MARK_OFFSET
e	18e6	MAP_MARK_COLOUR
e	18eb	MAP_MARK_CHAR
F	18fd
r	void
p	uint	BP	row
v	unique:00017100:191d	room_word	-	
v	AL:1958	shape	-	
v	AX:1908	visited_bits	-	
v	CX:1942	draw_x	-	
v	BL:1933	bits	-	
v	BX:1947	side	-	
v	BP:1942	draw_row	-	
v	CF:1908	visited	-	
e	192b	ROOM_TEMPLATE_MASK
e	192e	CORRIDOR_ROOM_DOTS
e	1968	MAP_ROOMS_X
e	196b	MAP_ROOMS_Y
e	1975	MAP_SIZE
F	197b
r	void
v	unique:10000025:1997	key	-	
v	unique:10000028:1991	buttons	-	
v	DX:199f	command	-	
v	SF+DX:19c0	hit	-	
v	unique:10000029:19a4	buttons_2	-	
v	unique:1000002a:19ac	buttons_3	-	
e	197b	SEG_DATA
e	199f	DISK_BUTTON_INDEX
e	19b2	SEG_DATA
e	19ba	INVENTORY_AREAS_BYTES
F	19da
r	void
p	HeroRecord*	DI	hero
v	unique:0000a100:1a0f	held_item	-	
v	unique:00017000:19fc	held	-	
v	unique:10000015:19df	x	-	
v	unique:10000017:19da	y	-	
v	BL:19e3	row_base	-	
v	BL:19f5	slot	-	
v	BP:1a16	equip_slot	-	
e	19e5	GRID_ROW2_Y
e	19eb	SLOT_COLUMNS
e	19ee	GRID_X
e	19f1	SLOT_SIZE
e	1a16	EQUIP_SLOT_LAST
e	1a32	NOT_HELD
F	1a38
r	ItemCategory	BP
p	Item	AL	item
v	BP:1a38	category	-	
e	1a38	EQUIP_SLOT_LAST
e	1a3b	SS_CATEGORY_THRESHOLDS
F	1a47
r	void
p	HeroRecord*	DI	hero
v	AL:1b3d	value	-	
v	AH:1b4a	held	-	
v	CX:1b4c	amount	-	
v	BL:1ab3	slot	-	
v	BX:1b01	reagent_offset	-	
v	BP:1a79	category	-	also the equipment slot; an off-hand weapon is moved to slot 6
e	1a4e	NOT_HELD
e	1a73	MSG_CLOSE
e	1a7e	CATEGORY_USABLE
e	1a83	USABLE_BAG_END
e	1a87	LUCK_ITEM_FIRST
e	1a8b	LUCK_ITEM_END
e	1aa8	SLOT_WEAPON
e	1aaf	SLOT_NONE
e	1ab1	ITEM_MIXING_BOWL
e	1ab5	CATEGORY_INSTRUMENT
e	1abe	CATEGORY_SHIELD
e	1ac3	CATEGORY_HANDS
e	1ac8	ITEMF_TYPE_BITS
e	1acb	ITEMF_TYPE_SPELL
e	1ad0	SLOT_NONE
e	1ae2	SLOT_NONE
e	1ae7	SLOT_NONE
e	1afb	REAGENT_BAG_FIRST
e	1afd	REAGENT_INDEX_REVERSE
e	1b06	REAGENT_BAG_RANDOM
e	1b09	REAGENT_BAG_BASE
e	1b10	QUEST_STAGE_MASK
e	1b15	DS_REAGENT_STOCK
e	1b19	REAGENT_LIMIT
e	1b1e	REAGENT_LIMIT
e	1b21	DS_REAGENT_STOCK
e	1b2b	LUCK_ITEM_FIRST
e	1b37	LUCK_TRIES
F	1b54
r	void
e	1b54	SEG_DATA
e	1b65	FORCED_DISK_MENU
F	1b6c
r	void
F	1b76
r	void
F	1b7f
r	void
v	s-6	src_saved	-	
v	unique:00012300:1ce2	src_read	-	
v	unique:00014a00:1ce2	dst_write	-	
v	unique:00078d00:1b83	system_call	-	
v	AL:1b92	key	-	
v	AL:1b95	command	-	0 F1 load, 4 F5 quit, 9 F10 save
v	AL:1bd7	slot_digit	-	
v	AX:1b7e	bios_ax	-	AH=0 resets the disk drive
v	AX:1c0c	file_handle	-	
v	AX:1c1f	byte_count	word	
v	AX:1c96	bytes_read	-	
v	CX:1b7e	bios_cx	-	
v	CX:1b83	bios_cx_after	-	
v	CX:1c34	bytes_per_sector	-	
v	DX:1b7e	bios_dx	-	
v	DX:1b83	bios_dx_after	-	
v	DX:1c26	dx_after_close	-	
v	BX:1b7e	bios_bx	-	
v	BX:1b83	bios_bx_after	-	
v	BX:1c1f	write_handle	-	
v	BX:1c34	free_clusters	-	
v	SI:1b85	window	-	
v	DI:1cdc	dst	-	
v	CF:1c0c	create_error	-	
v	CF:1c1f	write_error	-	
v	CF:1c26	close_error	-	
v	CF:1c83	open_error	-	
v	CF:1c96	read_error	-	
v	CF:1c9e	load_close_error	-	
v	AH+AL:1baa	answer	-	
v	AL+DX:1be1	digits	-	
v	CX:1cdf	words_left	word	
v	unique:00078d00:1c0c	system_call_2	-	
e	1b88	FORCED_DISK_MENU
e	1b95	KEY_F1
e	1b99	QUIT_MENU_INDEX
e	1b9d	FORCED_DISK_MENU
e	1bad	KEY_Y
e	1bbd	SAVE_MENU_INDEX
e	1bd3	KEY_1
e	1bd9	DISK_MENU_SLOT_LAST
e	1be4	DS_SAVE_FILE_NAME
e	1bf7	KEY_ESC
e	1bfb	SEG_DATA
e	1c09	DS_SAVE_FILE_NAME
e	1c19	SAVE_SIZE
e	1c2b	SAVE_SIZE
e	1c3a	BYTES_PER_KB
e	1c3f	DISK_FULL_KB
e	1c44	SEG_DATA
e	1c49	DS_SAVE_FILE_NAME
F	1c56
r	void
e	1c56	SEG_DATA
e	1c6f	KEY_ESC
e	1c73	SEG_DATA
e	1c7d	DS_SAVE_FILE_NAME
e	1c8a	SEG_BACK_BUFFER
e	1c91	FRAME_BYTES
e	1ca7	SEG_BACK_BUFFER
e	1cac	SEG_DATA
e	1cb5	SAVE_MAGIC_LOW
e	1cbd	SAVE_MAGIC_HIGH
e	1cdf	SAVE_SIZE
F	1ce7
r	void
e	1ce7	SEG_DATA
e	1d23	SEG_DATA
F	1d34
r	void
p	HeroRecord*	DI	hero
v	unique:00017000:1d44	held	-	
v	BP:1d50	equip_slot	-	
e	1d4c	NOT_HELD
e	1d50	EQUIP_SLOT_LAST
e	1d6b	QUEST_ITEM_KEY_FIRST
e	1d70	QUEST_ITEM_END
e	1d7d	QUEST_ITEM_KEY_FIRST
e	1d82	CORPSE_FIRST
e	1d8a	QUEST_ITEM_END
e	1d91	CORPSE_FIRST
e	1da5	MYSTIC_FIRST
e	1daa	MYSTIC_END
F	1dca
r	void
e	1dca	SEG_DATA
e	1de1	SONG_NONE
e	1de9	STACK_TOP
F	1df9
r	void
v	CX:1dfe	heroes_left	-	
e	1df9	SEG_DATA
e	1dfe	HERO_COUNT
e	1e0b	HERO_SIZE
F	1e28
r	void
p	byte	AL	song	level<<3 or song, ff stops
e	1e2c	SONG_NONE
e	1e33	SONG_MASK
e	1e35	SEG_DATA
F	1e41
r	void
p	HeroRecord*	DI	hero
F	1e45
r	void
p	HeroRecord*	DI	hero
F	1e49
r	void
p	HeroRecord*	DI	hero
F	1e4d
r	void
p	HeroRecord*	DI	hero
v	unique:0000a100:1e72	given_item	-	
v	unique:00017000:1e57	held	-	
v	BP:1e63	slot	-	
v	DI:1e5e	receiver	-	
e	1e4d	HERO_RUNEMASTER
F	1e4f
r	void
p	HeroIndex	AL	target_index
p	HeroRecord*	DI	hero	the selected hero
v	unique:0000a100:1e72	given_item	-	
v	unique:00017000:1e57	held	-	
v	BP:1e63	slot	-	
v	DI:1e5e	receiver	-	
e	1e63	INVENTORY_LAST
e	1e75	MYSTIC_FIRST
e	1e79	MYSTIC_END
e	1e81	NOT_HELD
e	1e85	EQUIP_SLOT_LAST
e	1e92	SLOT_NONE
e	1e9e	SLOT_NONE
F	1eac
r	void
p	HeroRecord*	DI	hero
v	AX:1eb0	index	-	
v	SI:1ebd	member	-	
e	1eae	ROOM_SIZE
e	1eb6	TILE_FIRST_FLOOR
e	1ec0	HERO_COUNT
e	1ec8	PATH_NOT_PLANNED
e	1ed2	HERO_SIZE
F	1ede
r	void
p	HeroRecord*	DI	hero
e	1ede	SLOT_OFFHAND
e	1ee1	ACTION_USE_OFFHAND
F	1ee7
r	void
p	HeroRecord*	DI	hero
v	unique:1000003b:6360	saved_target	-	
v	AX:634f	action_mode	-	
v	DI:635c	active_hero	-	
e	1eec	SLOT_WEAPON
e	1eef	ACTION_ATTACK
e	1f01	PATH_NOT_PLANNED
e	1f05	ACTION_ATTACK
F	1f0b
r	void
p	HeroRecord*	DI	hero
v	unique:00017000:1f0d	slot	-	
e	1f17	ACTION_USE_ITEM
e	1f20	SLOT_INSTRUMENT
e	1f3c	SEG_DATA
e	1f4f	SEG_DATA
e	1f54	IDLE_SCRIPT_START
F	1f74
r	void
v	unique:00013100:1f92	third_letter	-	
v	unique:00015700:1fbe	stock_write	-	
v	AX:1f93	letters	-	
v	CX:1fbb	count	-	
v	BL:1fa5	invulnerable	-	
v	DI:1fb5	stock	-	
v	DI:1fc0	hero	HeroRecord *	
v	BX:1f7d	typed_name	uint *	
v	AX+CX+BX:1f7d	entry	CountedString	
e	1f74	SEG_DATA
e	1f7b	HOME_NAME_RUNEMASTER
e	1f83	ASCII_LOWER_CASE2
e	1f86	CHEAT_TA
e	1f8c	ASCII_LOWER_CASE
e	1f8e	CHEAT_G
e	1f93	ASCII_LOWER_CASE2
e	1f96	CHEAT_ON
e	1f9c	ASCII_LOWER_CASE
e	1f9e	CHEAT_E
e	1fa5	STEED_DESTRIER
e	1faa	CHEAT_ALL
e	1fb0	CHEAT_ALL
e	1fb8	REAGENT_LIMIT
e	1fbb	REAGENT_COUNT
e	1fc3	HERO_COUNT
e	1fc6	CHEAT_HP
e	1fcb	CHEAT_HP
e	1fd5	LEVEL_LIMIT
e	1fd9	LEVEL_LIMIT
e	1fdb	MISC_KEEP_BITS
e	1fe2	HERO_SIZE
e	1fe9	CHEAT_TW
e	1fef	ASCII_LOWER_CASE
e	1ff1	CHEAT_O
e	1ff7	CHEAT_QUEST_STAGE
e	1ffd	CHEAT_GOLD_HI
e	2002	LEVEL_LIMIT
e	2006	CHEAT_GO
e	200c	ASCII_LOWER_CASE
e	200e	CHEAT_D
e	2012	MISC_INVULNERABLE
F	2016
r	void
v	unique:00015700:2064	dst_write	-	
v	unique:00015700:2088	dst_write_2	-	
v	CX:2061	words_left	-	
v	BX:2027	kind	uint	
v	SI:205c	src	-	
v	DI:205e	dst	-	
e	2019	SEG_DATA
e	2022	FIXTURE_SET_COUNT
e	202b	SEG_OBJECT_GFX
e	2048	FIXTURE_FILE_COMMON
e	205e	FIXTURE_COMMON_DEST
e	2061	FIXTURE_COMMON_WORDS
e	206c	FIXTURE_BLOCK_A_WORDS
e	2073	FIXTURE_BLOCKS_B
e	207c	FIXTURE_BLOCK_B_WORDS
e	2037	CS_FIXTURE_FILE_DIGITS
e	2067	CS_FIXTURE_VARIANT_A
e	2077	CS_FIXTURE_VARIANT_B
v	unique:10000085:2043	temp_segment	-	
v	unique:00013000:2064	src_read	-	
v	unique:00013000:2088	src_read_2	-	
F	207f
r	uint*	DI
p	byte	AL	variant
p	byte*	SI	src	first variant, in the segment DS
p	uint	CX	word_count
p	uint far*	ES:DI	dst
v	unique:00013000:2088	src_read	-	
v	unique:00015700:2088	dst_write	-	
v	DI:207f	dst_position	-	
v	SI:2086	src_position	-	
e	2081	FIXTURE_BLOCK_BYTES
F	20a3
r	void
v	unique:00013000:20e8	src_read	-	
v	unique:00015700:20e8	dst_write	-	
v	CX:20e5	words_left	-	
v	BX:20d9	kind	-	
v	SI:20f2	src	uint	
v	DI:20e2	dst	uint	
v	unique:00013000:20f7	src_read_2	-	
v	unique:00015700:20f7	dst_write_2	-	
v	unique:10000053:20be	temp_segment	-	
e	20a6	SEG_TILES
e	20ab	TILE_FILE_DEST
e	20c1	SEG_DATA
e	20cf	SEG_TILES
e	20d4	TILE_SET_COUNT
e	20db	TILE_SHAPE_BYTES
e	20e2	TILE_SHAPES_DEST
e	20e5	TILE_SHAPE_WORDS
e	20ea	TILE_CODES
e	20ed	TILE_CODE_BYTES
e	20f4	TILE_CODE_WORDS
v	SI:20e8	set_src	uint	shapes of this dungeon's set
F	20fa
r	void
p	HeroRecord*	DI	hero
v	unique:00017100:210e	cell	-	
v	AX:211a	tile_offset	-	
v	CX:210b	heroes_left	-	
v	BP:2144	category	-	
v	SI:2108	member	-	
e	2102	ACTION_CALL_PARTY
e	210b	HERO_COUNT
e	2118	ROOM_SIZE
e	2120	TILE_FIRST_FLOOR
e	212c	PATH_NOT_PLANNED
e	2147	CATEGORY_WEAPON
e	2151	HERO_SIZE
F	2160
r	void
e	2160	HERO_BERSERKER
F	2165
r	void
e	2165	HERO_TROUBADOUR
F	216a
r	void
e	216a	HERO_ASSASSIN
F	216f
r	void
v	unique:00017000:2183	coordinate	-	
v	DI:217e	hero	-	
v	unique:00017000:219f	coordinate_2	-	
e	216f	HERO_RUNEMASTER
F	2172
r	void
p	HeroIndex	DL	hero_index
v	unique:00017000:2183	coordinate	-	
v	DI:217e	hero	-	
v	unique:00017000:219f	coordinate_2	-	
e	2193	TILE_EXIT_FIRST
e	21b3	TILE_EXIT_FIRST
F	21ba
r	void
p	HeroIndex	DL	hero_index
e	21d6	SEG_BACK_BUFFER
F	21e8
r	void
p	HeroRecord*	DI	hero
e	21e8	ACTION_PUSH
F	21ee
r	void
p	HeroRecord*	DI	hero
e	21ee	ACTION_TAKE
F	21f4
r	void
p	HeroRecord*	DI	hero
e	21f4	ACTION_LOOK
F	21fa
r	void
p	HeroRecord*	DI	hero
e	21fa	ACTION_OPEN
F	2200
r	void
p	HeroRecord*	DI	hero
e	2200	ACTION_SHUT
F	2206
r	void
p	HeroRecord*	DI	hero
v	unique:100000b4:22e4	key	-	
v	unique:100000bb:2295	buttons	-	
v	unique:100000c0:22a6	value	-	
v	AL:226b	song	-	
v	AX:220a	tile_offset	-	
v	AX:23cc	line	-	
v	AX:634f	action_mode	-	
v	AH:226d	song_bits	-	
v	CH:23d7	highlighted	-	
v	DX:223f	width_left	-	
v	BX:23b0	choice	-	
v	DI:2368	active_hero	-	
v	CF:226d	known	-	
v	DX+DI:2278	cursor	-	
v	unique:100000b5:22f0	key_2	-	
v	unique:100000bc:22dc	buttons_2	-	
v	unique:100000c2:23b3	value_2	-	
v	unique:100000b6:23e6	key_3	-	
v	unique:100000bd:236b	buttons_3	-	
v	unique:100000c4:22b4	value_3	-	
v	unique:100000b7:23f2	key_4	-	
v	unique:100000be:239e	buttons_4	-	
v	unique:100000c6:23c1	value_4	-	
v	unique:100000bf:23de	buttons_5	-	
v	unique:1000012f:6360	saved_target	-	
e	2208	ROOM_SIZE
e	2210	TILE_FIRST_FLOOR
e	222d	ACT_CLASS
e	2236	SONG_WINDOW_X
e	2239	SONG_WINDOW_Y
e	223c	SONG_WINDOW_HEIGHT
e	223f	SONG_WINDOW_WIDTH
e	224b	NO_CHOICE
e	224e	SONG_NUMBERS_OFFSET
e	2251	SONG_LAST_ROW_REV
e	2259	SEG_DATA
e	225e	SONG_TITLE_COLOUR
e	2264	SONG_TITLES_OFFSET
e	2275	SONG_TITLE_WORD
e	227b	BLANK
e	2288	TEXT_ROW_OFFSET
e	228e	SONG_COUNT
e	22a1	NO_CHOICE
e	22a4	NO_CHOICE_BYTE
e	22aa	SONG_LIST_X
e	22af	SONG_LIST_X_END
e	22b8	SONG_LIST_Y
e	22c3	SONG_COUNT
e	22c8	LAST_SLOT
e	22cf	SONG_LAST_ROW_REV
e	22d2	SONG_NUMBERS_OFFSET
e	22f5	KEY_1
e	22fa	MIXED_SPELL_SLOTS
e	22ff	NO_CHOICE
e	2309	PATH_NOT_PLANNED
e	231e	SONG_NONE
e	2338	SONG_NONE
e	235f	PATH_NOT_PLANNED
e	2377	ACTION_CLASS
e	2383	CAST_WAITING
e	2389	CAST_DELAY_LIMIT
e	23ad	NO_CHOICE
e	23b0	NO_CHOICE
e	23b7	CAST_LIST_X
e	23bc	CAST_LIST_X_END
e	23c5	CAST_LIST_Y
e	23ce	MIXED_SPELL_SLOTS
e	23d5	LAST_SLOT
e	23f7	KEY_1
e	23fc	MIXED_SPELL_SLOTS
e	2401	NO_CHOICE
F	2418
r	uint	AX
v	AX:2423	roll	-	
v	CX:2420	dice_left	-	
v	BX:2426	total	-	
F	241b
r	uint	AX
p	uint	AX	dice_minus_1
v	AX:2423	roll	-	
v	CX:2420	dice_left	-	
v	BX:2426	total	-	
F	2430
r	uint	AX
p	uint	AX	dice_minus_1
v	AL:2439	roll	-	
v	CX:2434	dice_left	-	
v	BX:243e	total	-	
e	243c	D8_MASK
F	2447
r	uint	AX
v	AX:2449	percent	-	
e	2447	PERCENT
F	244b
r	uint	AX
v	AL:244d	random	-	
e	244b	SIX_SIDES
F	244d
r	uint	AX
p	byte	DL	limit
v	AL:244d	random	-	
F	2457
r	byte	AL
F	2474
r	uint	DX
v	DL:249f	rotated	-	
v	#7ff244870b6:249f	low_byte	-	
v	DX:247a	seed	-	
v	DX:24b2	mixed	-	
v	DX:24c3	result	-	
v	DL:24ac	low_bits	byte	
v	unique:00091500:24bb	half_rotated	-	
e	2475	SEG_DATA
e	24c3	RNG_ZERO_SUBSTITUTE
F	24cd
r	byte	AL
v	unique:10000024:24cd	old_state	-	
e	24d5	RNG_ZERO_SUBSTITUTE
