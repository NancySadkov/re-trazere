F	0000
r	void
F	0196
r	ConfigValue	DI:text_offset:w,ES:text_segment:w,CF:not_found:bool
p	ConfigTag*	SI	tag
F	01cd
r	bool	CF
p	char*	DX	file_name
p	uint	ES	dest_segment
F	01ef
r	void
p	byte*	SI	text
F	01f9
r	byte*	SI
p	byte	AL	ch
p	byte*	SI	text	rest of the string
F	104a:0000
r	uint	AX
p	uint	s4	route_value	ROUTE= value, not used here
# locals
v	unique:00014a00:4e5	clear_byte	-	second name for a value the decompiler splits off
F	0000
v	unique:00009a00:81	digit_src	-
v	AL:ffff	leftover_al	byte
v	AL:a2	video_choice	-
v	AL:d4	locator_choice	-
v	AL:f0	sound_choice	-
v	AL:112	dos_print_al	byte	AL left over by print_message
v	AX:5	bios_result	-
v	AX:89	crc_value	-	argument, then result of machine_fingerprint_crc
v	CX:9	leftover_cx	-
v	BL:17	leftover_bl	byte
v	BL:9f	option_char	-	route digit, then first letter of a tag value
v	SP:8e	sp_value	-
v	CF:36	load_failed	-
v	CF:153	roland_init_failed	-
v	CF+ES+DI:41	tag_value	-
v	CX:51	route_digits_left	-
v	DI:57	route_text_ptr	-
v	unique:00078d00:5	software_int	-
v	unique:00078d00:9	software_int_2	-
v	unique:00078d00:17	software_int_3	-
v	unique:00078d00:24	software_int_4	-
F	0196
v	CX:1c8	chars_left	-
v	SI:1bf	tag_text_ptr	-
v	CF+ES+DI:1be	scan	-
v	DI:1bf	match_ptr	-
v	CF+ES+DI:1cc	found	-
F	01cd
v	AX:1d6	file_handle	-
v	AX:1e5	bytes_read	-
v	CF:1d6	open_failed	-
v	CF:1e5	read_failed	-
v	CF:1ec	close_failed	byte
v	CF:1ee	failed	byte
v	unique:00078d00:1d6	software_int	-
v	unique:00078d00:1e5	software_int_2	-
v	unique:00078d00:1ec	software_int_3	-
F	01f9
v	unique:00012400:201	char_ptr	-
v	CX:1f8	leftover_cx	-
v	DX:215	cursor_dx	-	DX still holds the row and column
v	BL:1f8	leftover_bl	-
v	unique:00078d00:215	software_int	-
v	unique:00078d00:225	software_int_2	-
F	104a:0000
v	unique:00014a00:4e5	clear_store	byte far*	
v	unique:00014a00:5dc	env_skip_ptr	-
v	unique:00017100:5b5	env_segment	word
v	AL:6f7	env_char	-
v	AX:77b	drive_result	-	AL = sectors per cluster, later the IOCTL result
v	AX:7c0	shifted_out_bit	-
v	AX:7ce	ax_value	-	character pair, drive mask or data byte of the CRC
v	CX:4d9	count_left	-	bytes to clear, characters to scan, CRC bytes
v	CX:77b	bytes_per_sector	-
v	CX:7bc	bits_left	-
v	DX:77b	total_clusters	-
v	BX:4ba	old_int10_offset	word
v	BX:579	rom_config	RomConfig*	INT 15h/C0h table: +0 length, +2 model, +3 submodel, +4 revision, +5 feature byte
v	BX:5b1	psp_segment	word
v	BX:77b	media_id_ptr	-
v	BX:797	ioctl_bx	-
v	BX:7b1	crc_ptr	uint	
v	DI:4e0	clear_ptr	uint	
v	DI:5c7	env_ptr	uint	
v	ES:4ba	old_int10_segment	word
v	ES:579	rom_config_segment	word
v	CF:579	rom_config_missing	-
v	CF:797	ioctl_failed	-
v	unique:00078d00:4ba	software_int	-
v	unique:00078d00:4d0	software_int_2	-
v	unique:00078d00:579	software_int_3	-
v	unique:00078d00:5b1	software_int_4	-
v	DI:6e8	text_or_media_ptr	uint	program path behind the environment, later the media byte
# constants
e	0000	PROGRAM_PARAS
e	0007	VIDEO_GET_MODE
e	0012	VIDEO_SET_PAGE_00H
e	001c	TEXT_ATTR_GREY
e	0020	SCREEN_LAST_COL
e	0022	SCREEN_LAST_ROW
e	0026	CONFIG_BUFFER_PARAS
e	0049	SEG_DATA
e	0051	ROUTE_DIGITS
e	0058	CHAR_0
e	005c	CHAR_AFTER_9
e	007c	ROUTE_DIGITS
e	009f	TO_LOWER_BIT
e	00a4	CHAR_T
e	00ab	CHAR_V
e	00b2	CHAR_E
e	00d1	TO_LOWER_BIT
e	00d6	CHAR_K
e	00ed	TO_LOWER_BIT
e	00f2	CHAR_N
e	00f9	CHAR_A
e	0100	CHAR_R
e	0112	SEG_DATA
e	011d	DRIVER_BUFFER_PARAS
e	0128	DRIVER_BUFFER_PARAS
e	0150	S00_FN_INIT_ROLAND
e	015e	SOUND_SPEAKER
e	0165	S00_FN_SHUTDOWN_AX
e	016d	SEG_DATA
e	017d	SEG_DATA
e	018c	VIDEO_CHECK_FAILED
e	019d	SEG_DATA
e	01b8	CONFIG_SCAN_LIMIT
e	01cd	SEG_DATA
e	01e0	LOAD_FILE_MAX
e	01f0	TXT_END
e	0220	TEXT_ATTR_GREY
e	104a:0001	SEG_FINGERPRINT_DATA
e	104a:0017	DOS_GET_VECTOR_10H
e	104a:0024	DOS_SET_VECTOR_24H
e	104a:0039	FINGERPRINT_BYTES
e	104a:0040	OFF_FINGERPRINT
e	104a:0047	SEG_ROM_DATE
e	104a:0051	CHAR_0
e	104a:0063	CHAR_0
e	104a:006d	CHAR_0
e	104a:007f	CHAR_0
e	104a:0089	CHAR_0
e	104a:009b	CHAR_0
e	104a:00a7	MONTH_MAX
e	104a:00b5	DAY_MAX
e	104a:00bc	YEAR_MIN
e	104a:00c3	YEAR_MAX
e	104a:00d7	BIOS_GET_CONFIG
e	104a:010f	DOS_GET_PSP
e	104a:0115	PSP_ENVIRONMENT
e	104a:0129	ENV_SCAN_BYTES
e	104a:0154	CHAR_SPACE
e	104a:0160	OFF_ENV_NAME_SHELL
e	104a:0169	ENV_SHELL_LEN
e	104a:0175	OFF_ENV_NAME_COMSPEC
e	104a:017e	ENV_COMSPEC_LEN
e	104a:018a	OFF_ENV_NAME_PATH
e	104a:0193	ENV_PATH_LEN
e	104a:019b	CHAR_EQUALS
e	104a:01a3	ENV_SHELL_LEN
e	104a:01ab	ENV_COMSPEC_LEN
e	104a:01b3	ENV_PATH_LEN
e	104a:01bf	CHAR_UPPER_A
e	104a:01c3	CHAR_UPPER_Z
e	104a:01c7	TO_LOWER_BIT
e	104a:01c9	CHAR_UPPER_Z
e	104a:01cd	CHAR_COLON
e	104a:01d2	CHAR_UPPER_A
e	104a:01d4	DRIVES_PER_MASK
e	104a:01e8	DRIVES_PER_MASK
e	104a:0206	CHAR_COLON
e	104a:020b	CHAR_UPPER_A
e	104a:020f	CHAR_UPPER_Z
e	104a:0213	TO_LOWER_BIT
e	104a:0215	CHAR_UPPER_Z
e	104a:0219	CHAR_UPPER_A
e	104a:021b	DRIVES_PER_MASK
e	104a:022f	DRIVES_PER_MASK
e	104a:024b	ENV_PROGRAM_PATH_MIN
e	104a:0251	ENV_PROGRAM_PATH_MIN
e	104a:025b	CHAR_COLON
e	104a:0260	CHAR_UPPER_A
e	104a:0264	CHAR_UPPER_Z
e	104a:0268	TO_LOWER_BIT
e	104a:026a	CHAR_UPPER_Z
e	104a:026e	CHAR_UPPER_A
e	104a:0270	DRIVES_PER_MASK
e	104a:0284	DRIVES_PER_MASK
e	104a:02cd	DRIVES_PER_MASK
e	104a:02d8	DOS_GET_DRIVE_INFO
e	104a:02e0	MEDIA_FIXED_DISK
e	104a:02f0	DOS_IOCTL_08H
e	104a:0311	OFF_FINGERPRINT
e	104a:0314	FINGERPRINT_BYTES
e	104a:031c	CRC_BITS_PER_BYTE
e	104a:0329	CRC16_POLYNOMIAL
e	104a:033b	DOS_SET_VECTOR_24H
e	003e	OFF_TAG_ROUTE
e	0143	OFF_FNAME_TIMBRE_BANK
