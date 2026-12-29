F	0000
r	void
p	uint	ES	psp_segment	PSP, from DOS
F	008d
r	void
F	02bb
r	void
p	uint	DX	name_offset	in segment 204a
F	02e2
r	void
F	030d
r	void
F	031e
r	void
F	032e
r	void
p	uint	DX	name_offset	in segment 204a
F	0368
r	void
p	uint	SI	script_offset	in segment 204a, bytes are TapOp commands
F	054c
r	void
p	byte	BL	frame	wanted frame
v	SI:589	back_pos	-	second name for a value the decompiler splits off
F	0558
r	void
p	byte	BL	frame	wanted frame
v	SI:589	back_pos	-	second name for a value the decompiler splits off
F	05cf
r	byte far*	DS:SI
F	05ff
r	byte far*	DS:SI
p	byte far*	DS:SI	ptr
F	0613
r	void
p	byte*	SI	text
F	0628
r	TextCodeResult	DI:text_pos:w,SI:next:byte*,CF:not_handled:bool
p	TextCode	AL	code
p	byte*	SI	args
p	uint	DI	text_pos
F	0665
r	uint	DI
p	byte	AL	ch
p	uint	DI	text_pos
F	06cb
r	void
p	byte*	SI	packed
p	byte far*	ES:DI	dest
v	DI:6ea	table_pos	-	write pointer into the depacker tables
F	0713
r	uint	DI
p	uint	AX	symbol	high byte 0
p	uint	DX	last_pair	number of pairs - 1
p	byte far*	ES:DI	dest
F	0736
r	uint	DI
p	uint	AX	symbol	high byte 0
p	uint	BP	pair_limit	only pairs below this one are used
p	byte far*	ES:DI	dest
F	0748
r	void
p	byte*	SI	codes
p	uint	BX	last_pair	number of pairs - 1
p	uint	ES	table_segment
v	unique:00015700:751	clear_word	-	second name for a value the decompiler splits off
F	077b
r	void
F	08c9
r	void
F	091e
r	void
# locals
F	0000
v	AL:1fb	digit_char	-
v	#79ff84b145a:1fb	scancode	byte	
v	AX:a	dos_result	-	also reused for the tick countdown
v	AX:31	video_mode	-
v	CX:1a5	waits_left	-
v	BX:24e	save_handle	-
v	CF:11	alloc_failed	-
v	CF:23b	open_failed	-
v	CF:24e	read_failed	-
v	CF:255	close_failed	-
v	CF:26f	title_open_failed	-	title file not found: ask for the disk
v	unique:00078d00:a	software_int	-
v	unique:00078d00:11	software_int_2	-
v	unique:00078d00:2b9	software_int_3	-
v	unique:100000ea:f5	key_code	-	
v	unique:100000eb:136	key_code_2	-	
v	unique:100000ec:144	key_code_3	-	export: Ghidra does not keep a name for this value
v	SS:ffff	entry_stack_segment	-	SS as set by the EXE header (109b); only SP is loaded
F	008d
v	CX:8c	leftover_cx	-
v	BX:8c	leftover_bx	-
v	unique:00078d00:b9	software_int	-
F	02bb
v	AX:2c3	file_handle	-
v	AX:2d5	read_result	-	not checked
v	unique:00078d00:2c3	software_int	-
v	unique:00078d00:2d5	software_int_2	-
v	unique:00078d00:2da	software_int_3	-
F	02e2
v	AL:2e5	scancode	byte	
v	AL:2f7	port61_value	-
F	031e
v	unique:00015700:32b	clear_store	word far*
v	CX:326	words_left	uint	
v	DI:323	clear_ptr	word*
F	032e
v	AX:336	dos_result	-	handle, then bytes read
v	BX:33f	file_handle	-
v	BX:346	file_handle_next	-	the same handle after the read call
v	unique:00078d00:336	software_int	-
v	unique:00078d00:346	software_int_2	-
v	unique:00078d00:356	software_int_3	-
F	0368
v	unique:00012400:3f5	args_ptr	-
v	unique:00012800:3f5	op	TapOp	also reused for the frame arguments
v	unique:100000dd:3e8	scancode	-
v	AX:51c	ticks	-
v	CX:37e	colours_left	-	also reused for tick values
v	CX:45e	leftover_cx	-
v	CX:484	leftover_cx_2	-
v	BX:367	frame_bx	-	BL = wanted frame, BH not used
v	BX:45e	leftover_bx	-
v	BX:484	leftover_bx_2	-
v	BH:526	frame_bh	byte
v	DS+SI:3bd	delta_ptr	-
v	unique:00012400:4dc	op_ptr	-
v	unique:00012800:4d9	op_2	-
v	unique:100000de:4fc	scancode_2	-
v	SI:3e8	script_pos	TapOp*	
v	unique:00078d00:44b	software_int	-
v	unique:10000117:486	wanted_frame	-	
v	SI:37b	palette_ptr	-	write pointer into tap_dac_palette
F	054c
v	unique:10000048:551	ticks	-
v	SI:569	delta_ptr	uint	
v	SI:584	back_ptr	uint	
v	DS:569	delta_segment	-
v	DS+SI:5b3	next_delta	-
F	0558
v	SI:569	delta_ptr	uint	
v	SI:584	back_ptr	uint	
v	DS:569	delta_segment	-
v	DS+SI:5b3	next_delta	-
F	05cf
v	unique:00009a00:5e5	dest_read	-
v	unique:00013500:5dc	xor_word	-
v	unique:00015700:5e8	dest_write	-
v	AH:5df	skip_count	-	high byte of xor_word: bytes to skip when the low byte is 0
v	SI:5dc	delta_ptr	-
v	SI:5fb	next_delta	-
v	DI:5d9	dest	-
v	DS:5cf	delta_segment	word
v	unique:00009a00:5eb	dest_read_byte	-
v	unique:00014a00:5ee	dest_write_byte	-
v	unique:00012300:5ef	skip_src	-
F	0613
v	unique:00012300:618	char_ptr	-
v	unique:00012800:618	code	-
v	DI:612	text_pos	-	left over DI; every string starts with TXT_CURSOR
v	CF+SI+DI:61d	control	-
F	0628
v	unique:00017000:628	first_arg	-
v	CF+SI+DI:63c	result_unknown	-
v	CF+SI+DI:641	result_colour	-
v	CF+SI+DI:646	result_background	-
v	CF+SI+DI:65a	result_cursor	-
v	CF+SI+DI:664	result_number	-	the number is skipped, not printed
F	0665
v	unique:00012300:693	glyph_src	-
v	unique:00012800:693	glyph_bits	-
v	AH:696	inverse_bits	-
v	CL:6be	rows_left	-
v	CH:68c	keep_mask	-	~text_opaque
v	DX:691	colours	-	DL = text colour, DH = background
v	BL:6b3	plane_bit	-
v	BH:6a2	pixels	-
v	BP:69a	plane_offset	uint	
v	SI:67a	glyph_ptr	-
v	DI:6bb	row_pos	-
v	CF:6b5	more_planes	-
F	06cb
v	unique:00012300:6ef	packed_src	-
v	unique:00012400:6d6	count_low_ptr	-
v	unique:00012800:6cb	header_high	-	bit 7: another block follows
v	unique:00014a00:6ef	table_store	-
v	AX:6e9	table_bytes	-
v	AX:707	symbol	-
v	CX:6ef	bytes_left	-
v	DX:6dc	symbols_left	-
v	BX:6d2	last_pair	-
v	unique:00012300:6f6	table_src	-
v	unique:00014a00:6f6	table_store_2	-
v	DI:708	dest_offset_di	-
v	unique:00012300:6fd	table_src_3	-
v	unique:00014a00:6fd	table_store_3	-
v	unique:00012300:707	symbol_src	-
F	0713
v	unique:00017000:717	lookup_code	-	0 = plain byte, FFh = search, else 80h + pair number
v	AX:72a	first_symbol	-
v	BX:720	pair_index	uint
v	BH:717	symbol_high	byte	always 0
v	DI:72e	dest_offset	-
F	0736
v	unique:00017000:717	lookup_code	-	0 = plain byte, FFh = search, else 80h + pair number
v	AX:72a	first_symbol	-
v	BH:717	symbol_high	byte	always 0
v	AL:737	symbol_low	-
v	BP:736	pair	-	
v	DI:72e	search_ptr	-	moves down through pac_pair_codes
F	0748
v	CX:74c	words_left	-
v	BX:75e	code_value	-
v	DI:749	clear_ptr	uint	
F	077b
v	unique:00005e00:81a	plane1_src	byte*
v	unique:00009a00:826	plane0_src	byte far*
v	unique:00013000:7a9	ega_src	word far*
v	unique:00015700:7a9	ega_store	word far*
v	unique:00015700:82f	cga_store	-
v	unique:1000003b:7b5	crtc_port	-	first the unused draw_page_segment
v	AL:7f0	crtc_status	-
v	AX:88e	left_pixels	-
v	AH:7ab	map_mask	-
v	CX:7a6	units_left	-	words or bytes of the plane or row
v	CH:818	start_high	byte	page start high byte; in the CGA/Tandy loops the zero high byte of the counter
v	DX:7ed	status_port	word
v	DX:892	right_pixels	-
v	BX:794	outer_left	-	planes or rows
v	SI:798	src_ptr	word*
v	SI:811	planar_ptr	byte*
v	DI:79a	page_ptr	word*
v	DI:80d	cga_ptr	uint	
v	DI:850	tandy_row_ptr	uint	
v	DI:858	tandy_ptr	uint	
v	SI:84e	tandy_planar_ptr	byte*
v	BH:85a	index_high	byte	always 0
v	unique:1000003d:7e8	crtc_port_2	-
v	unique:100000c6:77b	page_segment	-	
v	BH:7c6	page_start_high	byte	80h selects page A800h
v	unique:100000ce:858	next_tandy_ptr	-	
F	08c9
v	AL:8c8	leftover_al	byte
v	AX:90a	bios_result	-
v	CX:8c8	leftover_cx	-
v	BX:8c8	leftover_bx	word
v	unique:00078d00:8e3	software_int	-
# constants
e	0001	PROGRAM_END_SEG
e	000c	TAP_BUFFER_PARAS
e	0031	VIDEO_MODE_EGA_320
e	0034	VIDEO_FIRST_PLANAR
e	0039	VIDEO_MODE_CGA_320
e	004d	INT9_VECTOR_OFFSET
e	005d	OFF_KEYBOARD_ISR
e	0062	SEG_CODE
e	006e	SAVE_BLOCK_NEW
e	007d	PICTURE_TICKS
e	00de	OFF_FNAME_TITLE
e	00e8	PICTURE_TICKS
e	0100	VIDEO_FIRST_PLANAR
e	0108	OFF_FNAME_MCGA
e	0117	OFF_FNAME_TITLE
e	0121	PICTURE_TICKS
e	0130	OFF_FNAME_M_TAP
e	013e	OFF_SCRIPT_M_TAP
e	014c	OFF_FNAME_D_TAP
e	015a	OFF_SCRIPT_D_TAP
e	0175	PICTURE_TICKS
e	018a	OFF_SCRIPT_D_TAP
e	01a5	MENU_WAITS
e	01ac	MENU_TICKS
e	01ce	KEY_F1
e	01ee	KEY_ESC
e	01f5	KEY_0
e	01fb	SCANCODE_TO_DIGIT
e	01fd	CHAR_0
e	0201	CHAR_AFTER_9
e	022c	KEY_ESC
e	0230	SEG_DATA
e	0235	OFF_FNAME_SAVE
e	0241	DOS_READ_MAX
e	0264	OFF_FNAME_TITLE
e	0267	SEG_FNAMES
e	02a5	INT9_VECTOR_OFFSET
e	008d	OFF_FNAME_4XUSA
e	0093	VIDEO_FIRST_PLANAR
e	00a1	SEG_FNAMES
e	00a6	VIDEO_EGA
e	00b3	DAC_GAME_COLOURS
e	00b6	OFF_PICTURE_DAC_LOW
e	00be	DAC_HIGH_BLOCK
e	00c1	DAC_GAME_COLOURS
e	00c4	OFF_PICTURE_DAC_HIGH
e	00cb	OFF_PICTURE_EGA_PALETTE
e	00ce	VIDEO_PALETTE_FN
e	00d0	VIDEO_PALETTE_ALL_REGS
e	02bb	SEG_FNAMES
e	02c8	SEG_DATA
e	02cd	FRAME_BYTES
e	02d0	PAC_FILE_MAX
e	02e7	KBD_EXTENDED_PREFIX
e	02fb	KBD_ACK_BIT
e	0303	PIC_EOI
e	030d	SEG_DATA
e	031e	SEG_DATA
e	0326	FRAME_WORDS
e	032e	SEG_FNAMES
e	0341	TAP_READ_BYTES
e	034a	TAP_READ_PARAS
e	036d	SEG_FNAMES
e	0379	TAP_CHANNEL_MASK
e	037b	OFF_TAP_DAC_LOW
e	037e	TAP_PALETTE_COLOURS
e	03f0	SEG_FNAMES
e	03fd	TAP_WAIT
e	0401	TAP_RESET
e	0405	TAP_PRESENT
e	040c	TAP_RESTART
e	0433	VIDEO_VGA
e	0440	DAC_GAME_COLOURS
e	0443	SEG_FNAMES
e	0448	OFF_TAP_DAC_LOW
e	0450	DAC_HIGH_BLOCK
e	0453	DAC_GAME_COLOURS
e	0456	SEG_FNAMES
e	045b	OFF_TAP_DAC_HIGH
e	0462	VIDEO_FIRST_PLANAR
e	046a	OFF_SCRIPT_M_TAP
e	0478	SEG_FNAMES
e	047d	VIDEO_PALETTE_FN
e	047f	VIDEO_PALETTE_ALL_REGS
e	0481	OFF_TAP_EGA_PALETTE
e	0491	TAP_FIRST_DELTA
e	056e	DELTA_WINDOW
e	0574	DELTA_WINDOW
e	057a	DELTA_WINDOW_PARAS
e	05d4	SEG_DATA
e	0613	SEG_DATA
e	066c	GLYPH_ROWS
e	067c	SEG_DATA
e	069a	PLANE3_OFFSET
e	06b5	PLANE_BYTES
e	06bb	SCREEN_ROW_BYTES
e	06d2	PAC_PAIR_COUNT_MASK
e	06df	SEG_PAC_TABLES
e	06f1	PAC_SECOND_OFF
e	06f8	PAC_FIRST_OFF
e	0717	PAC_LOOKUP_OFF
e	072a	PAC_FIRST_OFF
e	0732	PAC_SECOND_OFF
e	0749	PAC_LOOKUP_OFF
e	074c	PAC_LOOKUP_WORDS
e	0753	PAC_LOOKUP_OFF
e	075a	PAC_LOOKUP_PAIR
e	077b	VIDEO_FIRST_PLANAR
e	0783	SEG_DATA
e	078e	SEQ_MAP_MASK_PLANE0
e	0794	SCREEN_PLANES
e	07a6	PLANE_WORDS
e	07b0	SEG_BIOS_DATA
e	07bc	EGA_PAGE_TOGGLE
e	07c4	EGA_PAGE1_START
e	07c6	EGA_PAGE_TOGGLE
e	07cc	CRTC_REG_START_HIGH
e	07e3	SEG_BIOS_DATA
e	07ed	CRTC_TO_STATUS_PORT
e	07f1	STATUS_VERTICAL_RETRACE
e	07f6	STATUS_VERTICAL_RETRACE
e	0803	SEG_DATA
e	0808	SEG_CGA_VIDEO
e	0813	SCREEN_ROWS
e	0816	SCREEN_ROW_BYTES
e	0832	CGA_BANK_BYTES
e	0836	CGA_BANK_BYTES
e	083c	CGA_ROW_BYTES
e	0844	SEG_DATA
e	0849	SEG_CGA_VIDEO
e	0852	SCREEN_ROWS
e	0855	SCREEN_ROW_BYTES
e	08b5	TANDY_BANK_STEP
e	08b9	TANDY_BANKS_BYTES
e	08bf	TANDY_BANKS_REWIND
e	08ce	VIDEO_VGA
e	08d8	DAC_GAME_COLOURS
e	08e0	OFF_DEFAULT_DAC_LOW
e	08e8	DAC_HIGH_BLOCK
e	08eb	DAC_GAME_COLOURS
e	08f3	OFF_DEFAULT_DAC_HIGH
e	08f9	VIDEO_FIRST_PLANAR
e	0903	VIDEO_PALETTE_FN
e	0905	VIDEO_PALETTE_ALL_REGS
e	0907	OFF_DEFAULT_EGA_PALETTE
e	0914	VIDEO_SET_BORDER
e	0921	VIDEO_FIRST_PLANAR
e	02ef	KEY_LSHIFT
e	027b	OFF_MSG_REPLACE_DISK
e	081a	PLANE1_OFFSET
e	085a	PLANE3_OFFSET
e	086a	PLANE2_OFFSET
e	087a	PLANE1_OFFSET
e	092c	GC_MODE_WRITE2
e	0936	GC_BIT_MASK_ALL
e	0951	GC_BIT_MASK_ALL
