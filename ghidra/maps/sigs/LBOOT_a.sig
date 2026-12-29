F	0000
r	void
p	uint	ES	psp_segment	PSP, from DOS
v	unique:0005f400:15a	sound_driver_call	-	second name for a value the decompiler splits off
F	019c
r	void
p	char*	DX	program_name
F	01c3
r	void
p	char*	DX	file_name
p	uint	ES	dest_segment
F	01e6
r	void
F	0216
r	void
# locals
F	0000
v	unique:00015700:93	stub_store	word far*
v	unique:0005f300:15a	driver_segment	word
v	unique:0005f400:15a	driver_entry	-
v	CX:8d	stub_words_left	-
v	BX:c2	sound_type_bx	-	BL = sound type, BH left over from the memory call
v	BX:e5	old_int8_offset	-
v	BH:33	leftover_bh	byte
v	BH:7d	leftover_bh_2	byte
v	SP:a4	sp_after_driver	-
v	DI:88	stub_ptr	word*	ten words RETF RETF are written over the driver entry
v	ES:e5	old_int8_segment	-
v	CF:23	driver_alloc_failed	-
v	CF:33	bank_alloc_failed	-
v	AX:23	dos_result_2	-
v	unique:0005f300:163	driver_segment_2	word
v	unique:00078d00:c	software_int	-
v	unique:00078d00:1c	software_int_2	-
v	unique:1000008e:12	video_type_check	-	
F	019c
v	SS:19b	caller_ss	-	kept in saved_ss because EXEC destroys SS:SP
v	unique:00078d00:1b4	software_int	-
F	01c3
v	AX:1cc	file_handle	-
v	AX:1d9	read_result	-	not checked
v	unique:00078d00:1cc	software_int	-
v	unique:00078d00:1d9	software_int_2	-
v	unique:00078d00:1de	software_int_3	-
F	0216
v	unique:10000006:227	driver_tick_entry	-
v	unique:10000008:227	countdown_or_segment	-	first the tick countdown, then the driver segment
v	unique:1000000c:21a	countdown	-
# constants
e	0000	SEG_STACK
e	001e	SOUND_DRIVER_PARAS
e	002e	MUSIC_BANK_PARAS
e	0049	SEG_DATA
e	0051	MUSIC_BANK_SPEAKER
e	0053	SOUND_SPEAKER_FALLBACK
e	0057	MUSIC_BANK_ROLAND
e	0059	SOUND_ROLAND
e	005d	MUSIC_BANK_ADLIB
e	0067	SOUND_SPEAKER_FALLBACK
e	0080	SOUND_NONE
e	008d	DRIVER_STUB_WORDS
e	0090	RETF_RETF
e	0095	SOUND_SPEAKER_FALLBACK
e	009d	R42_ENTRY_SILENCE
e	00b5	R42_SONG_REQUEST
e	00c7	S00_INIT_ADLIB
e	00ce	S00_INIT_ROLAND
e	00d7	S00_PLAY_SONG0_LOOPED
e	00e1	DOS_GET_VECTOR_FN
e	00e3	INT8_VECTOR
e	00f1	DOS_SET_VECTOR_FN
e	00f3	INT8_VECTOR
e	00f5	OFF_TIMER_ISR
e	00fd	PIT_MODE3_CH0
e	0101	PIT_TICK_DIVISOR_BYTE
e	0108	SAVE_BLOCK_PARAS
e	011d	SAVE_BLOCK_NEW
e	012e	SAVE_MAGIC_LOW
e	0136	SAVE_MAGIC_HIGH
e	014b	SOUND_SPEAKER_FALLBACK
e	0153	R42_ENTRY_SILENCE
e	0161	S00_FN_SHUTDOWN
e	0168	DOS_SET_VECTOR_FN
e	016a	INT8_VECTOR
e	0173	PIT_MODE3_CH0
e	0177	PIT_BIOS_DIVISOR_BYTE
e	019c	SEG_DATA
e	01c3	SEG_DATA
e	01d4	DOS_READ_MAX
e	01f6	TICKS_PER_BIOS_TICK
e	0205	PIC_EOI
e	0225	S00_FN_TICK
e	0007	STACK_PARAS
