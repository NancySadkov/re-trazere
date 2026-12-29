#ifndef CONSTS_H
#define CONSTS_H

/* ---- single constants */
#define CHAR_0                             0x30
#define CHAR_AFTER_9                       0x3a  /* first code after the digits */
#define CHAR_COLON                         0x3a
#define CHAR_EQUALS                        0x3d
#define CHAR_SPACE                         0x20
#define CHAR_MINUS                         0x2d
#define CHAR_BEFORE_0                      0x2f  /* digit loop starts one below */
#define CHAR_UPPER_Z                       0x5a
#define CHAR_AFTER_Z                       0x5b  /* first code after the capitals */
#define CHAR_UPPER_A                       0x41
#define CHAR_A                             0x61  /* lower case */
#define CHAR_E                             0x65
#define CHAR_K                             0x6b
#define CHAR_N                             0x6e
#define CHAR_R                             0x72
#define CHAR_T                             0x74
#define CHAR_V                             0x76
#define VIDEO_FIRST_PLANAR                 4  /* video types from here on are EGA/VGA planar; below: CGA (0) and Tandy (1-3) */
#define SCREEN_ROW_BYTES                   0x28  /* 320 pixels, one plane */
#define SCREEN_ROWS                        0xc8
#define SCREEN_PLANES                      4
#define PLANE_BYTES                        0x1f40  /* 320x200, one plane */
#define PLANE_WORDS                        0xfa0
#define PLANE1_OFFSET                      0x1f40  /* plane n of a buffer in memory starts at n*1F40h */
#define PLANE2_OFFSET                      0x3e80
#define PLANE3_OFFSET                      0x5dc0
#define FRAME_BYTES                        0x7d00  /* four planes */
#define FRAME_WORDS                        0x3e80
#define SEG_CGA_VIDEO                      SEGMENT(0xb800)  /* CGA and Tandy video memory */
#define CGA_BANK_BYTES                     0x2000  /* offset between interlaced banks (CGA 2, Tandy 4) */
#define CGA_ROW_BYTES                      0x50
#define TANDY_BANKS_BYTES                  0x8000  /* end of the fourth bank */
#define TANDY_BANKS_REWIND                 0x7f60  /* four banks minus one 160-byte row */
#define TANDY_BANK_STEP                    0x1f60  /* one bank minus one 160-byte row */
#define EGA_PAGE_TOGGLE                    8  /* in the high byte of the page segment: A000h <-> A800h */
#define EGA_PAGE1_START                    0x80  /* CRTC start address high byte of page A800h */
#define SEG_BIOS_DATA                      0x40
#define CRTC_REG_START_HIGH                0xc
#define CRTC_TO_STATUS_PORT                6  /* CRTC index port + 6 = input status register 1 */
#define STATUS_VERTICAL_RETRACE            8  /* input status register 1 bit */
#define SEQ_REG_MAP_MASK                   2
#define SEQ_MAP_MASK_PLANE0                0x102  /* index 2, value 1 */
#define SEQ_MAP_MASK_PLANE3                0x802  /* index 2, value 8 */
#define SEQ_MAP_MASK_ALL                   0xf02  /* index 2, value 0Fh */
#define GC_REG_FUNCTION                    3
#define GC_FUNCTION_REPLACE                3  /* index 3, value 0 */
#define GC_FUNCTION_AND                    0x803  /* index 3, value 8 */
#define GC_FUNCTION_OR                     0x1003  /* index 3, value 10h */
#define GC_READ_PLANE0                     4  /* index 4, value 0 */
#define GC_READ_PLANE3                     0x304  /* index 4, value 3 */
#define GC_FUNCTION_VALUE_AND              8
#define GC_FUNCTION_VALUE_OR               0x10
#define GC_MODE_WRITE2                     0x205  /* index 5, write mode 2 */
#define GC_MODE_WRITE0                     5  /* index 5, write mode 0 */
#define GC_BIT_MASK_ALL                    0xff08  /* index 8, value FFh */
#define GC_SET_RESET_ZERO                  0  /* index 0, value 0 */
#define GC_ENABLE_SET_RESET_OFF            1  /* index 1, value 0 */
#define SEQ_PORT_LOW                       0xc4  /* low byte of 3C4h */
#define GC_PORT_LOW                        0xce  /* low byte of 3CEh */
#define VIDEO_MODE_CGA_320                 4  /* BIOS mode 4 */
#define VIDEO_MODE_EGA_320                 0xd  /* BIOS mode 0Dh */
#define VIDEO_PALETTE_FN                   0x10  /* INT 10h AH: palette functions */
#define VIDEO_PALETTE_ALL_REGS             2  /* INT 10h AH=10h AL: 16 registers + overscan */
#define DAC_GAME_COLOURS                   8  /* DAC registers per block */
#define DAC_HIGH_BLOCK                     0x10  /* first DAC register of colours 8-15 */
#define KBD_EXTENDED_PREFIX                0xe0
#define KBD_ACK_BIT                        0x80  /* port 61h */
#define PIC_EOI                            0x20
#define SCANCODE_MASK                      0x7f
#define GLYPH_ROWS                         8
#define PAC_MORE_BLOCKS                    0x8000  /* bit of the first header word */
#define PAC_PAIR_COUNT_MASK                0x7fff
#define PAC_LOOKUP_WORDS                   0x80
#define PAC_LOOKUP_PAIR                    0x80  /* lookup value 80h+n = pair n */
#define PAC_LOOKUP_SEARCH                  0xff  /* lookup value: search the pair list */
#define DOS_READ_MAX                       0xffff
#define SAVE_BLOCK_NEW                     0xabcd  /* first word written by LBOOT: LEGPIC shows its menu */
#define SAVE_MAGIC_LOW                     0x2e1f  /* first word of a saved game */
#define SAVE_MAGIC_HIGH                    0x4c3d  /* second word of a saved game */
#define KEEP_HIGH_BYTE                     0xff00  /* mask of an instruction on a low byte register (AND AL,n), shown for the whole word */
#define KEEP_LOW_BYTE                      0xff  /* the same for a high byte register (AND AH,n) */
#define KEEP_LOW_WORD                      0xffff  /* mask of a word inside a packed 32 bit value */
#define KEEP_HIGH_WORD                     0xffff0000  /* the low word of a packed 32 bit value is replaced */
#define SHIFT_COUNT_MASK                   0x1f  /* the decompiler's model of a shift count in CL; the code only uses small counts */
#define ROTATE_COUNT_MASK                  0xf  /* the same for a rotation of 16 bits */
#define DECIMAL_BASE                       0xa
#define PORT_VGA_SEQ_DATA                  0x3c5  /* sequencer data port */
#define PORT_VGA_GC_DATA                   0x3cf  /* graphics controller data port */
#define GC_REG_SET_RESET                   0
#define GC_REG_ENABLE_SET_RESET            1
#define GC_REG_READ_MAP                    4
#define GC_REG_MODE                        5
#define GC_REG_BIT_MASK                    8
#define GC_MODE_VALUE_WRITE2               2
#define PLANE0_BIT                         1  /* map mask and colour bit of a plane */
#define PLANE1_BIT                         2
#define PLANE2_BIT                         4
#define PLANE3_BIT                         8
#define ALL_PLANES                         0xf
#define CRTC_REG_START_LOW                 0xd
#define SCREEN_ROW_WORDS                   0x14  /* 320 pixels, one plane */
#define TEXT_ROW_BYTES                     0x140  /* 8 pixel rows of one plane */
#define TANDY_GROUP_BYTES                  4  /* 8 pixels in Tandy video memory */
#define TANDY_BANK_MASK                    3  /* y: number of the interlaced bank */
#define VIDEO_CGA_PALETTE_0                0x100  /* BX of INT 10h AH=0Bh: palette (BH=1) 0 (BL=0), green red brown */
#define TEXT_OPAQUE                        0xff  /* text_opaque: the background colour is drawn as well */
#define PAGE_FLIP_REQUESTED                0xff  /* page_flip_pending */
#define PIXELS_PER_BYTE                    8
#define PARAGRAPH_OFFSET_MASK              0xf  /* offset within a paragraph of 16 bytes */
#define ATTACK_PER_LEVEL                   0xa  /* Af, formulas of SELECT and LEGGO */
#define ATTACK_PER_STRENGTH_BONUS          6  /* Af */
#define ATTACK_PER_DEXTERITY_BONUS_X2      5  /* Af: 2.5 per point, rounded up */
#define DEFENCE_PER_LEVEL                  5  /* Df */
#define DEFENCE_PER_DEXTERITY_BONUS        9  /* Df */
#define INT8_VECTOR                        8  /* timer */
#define DOS_ALLOC                          0x48
#define DOS_BREAK_FLAG_01H                 0x3301
#define DOS_BREAK_FLAG_AX                  0x3300
#define DOS_CHDIR                          0x3b
#define DOS_CLOSE                          0x3e
#define DOS_CREATE                         0x3c
#define DOS_DELETE                         0x41
#define DOS_DISK_FREE                      0x36
#define DOS_EXEC                           0x4b
#define DOS_EXEC_AX                        0x4b00
#define DOS_EXIT                           0x4c
#define DOS_EXIT_AX                        0x4c00
#define DOS_EXIT_CODE                      0x4d
#define DOS_FIND_FIRST                     0x4e
#define DOS_FIND_NEXT                      0x4f
#define DOS_FREE                           0x49
#define DOS_GET_CWD                        0x47
#define DOS_GET_DISK                       0x19
#define DOS_GET_VECTOR                     0x35
#define DOS_GET_VECTOR_04H                 0x3504
#define DOS_GET_VECTOR_05H                 0x3505
#define DOS_GET_VECTOR_06H                 0x3506
#define DOS_GET_VECTOR_10H                 0x3510
#define DOS_GET_VECTOR_AX                  0x3500
#define DOS_GET_VERSION                    0x30
#define DOS_IOCTL_08H                      0x4408
#define DOS_IOCTL_AX                       0x4400
#define DOS_MKDIR                          0x39
#define DOS_OPEN                           0x3d
#define DOS_OPEN_RDONLY                    0x3d00
#define DOS_READ                           0x3f
#define DOS_RENAME                         0x56
#define DOS_RESIZE                         0x4a
#define DOS_RMDIR                          0x3a
#define DOS_SEEK_01H                       0x4201
#define DOS_SEEK_02H                       0x4202
#define DOS_SEEK_AX                        0x4200
#define DOS_SELECT_DISK                    0xe
#define DOS_SET_DTA                        0x1a
#define DOS_SET_VECTOR                     0x25
#define DOS_SET_VECTOR_04H                 0x2504
#define DOS_SET_VECTOR_05H                 0x2505
#define DOS_SET_VECTOR_06H                 0x2506
#define DOS_SET_VECTOR_24H                 0x2524
#define DOS_SET_VECTOR_AX                  0x2500
#define DOS_WRITE                          0x40
#define MOUSE_GET_STATE                    3
#define PORT_KBD_CONTROL                   0x61
#define PORT_KBD_DATA                      0x60
#define PORT_MPU_COMMAND                   0x331
#define PORT_PIC_COMMAND                   0x20
#define PORT_PIC_MASK                      0x21
#define PORT_PIT_CH0                       0x40
#define PORT_PIT_CH2                       0x42
#define PORT_PIT_CONTROL                   0x43
#define PORT_VGA_GC                        0x3ce
#define PORT_VGA_SEQ                       0x3c4
#define PORT_VGA_STATUS                    0x3da
#define VIDEO_ALT_SELECT                   0x12
#define VIDEO_ALT_SELECT_00H               0x1200
#define VIDEO_CURSOR_SHAPE                 1
#define VIDEO_DISPLAY_CODE_00H             0x1a00
#define VIDEO_FONT_12H                     0x1112
#define VIDEO_GET_MODE                     0xf
#define VIDEO_PALETTE_12H                  0x1012
#define VIDEO_SCROLL_UP_00H                0x600
#define VIDEO_SET_BORDER                   0xb
#define VIDEO_SET_CURSOR                   2
#define VIDEO_SET_MODE_09H                 9
#define VIDEO_SET_MODE_13H                 0x13
#define VIDEO_SET_PAGE_00H                 0x500
#define VIDEO_WRITE_CHAR_ATTR              9
#define OFF_FNAME_SAVE                     0xdbd8  /* offset of fname_save */
#define OFF_MSG_REPLACE_DISK               0xdb98  /* offset of msg_replace_disk */
#define DELTA_WINDOW                       0x8000  /* the delta pointer is moved back 32 KB so that the backward scan cannot wrap */
#define DELTA_WINDOW_PARAS                 0x800
#define SEG_CODE                           SEGMENT_OF(old_int9_segment)
#define OFF_KEYBOARD_ISR                   0x2e2
#define OFF_DEFAULT_DAC_LOW                0x96d  /* default_dac_palette, colours 0-7 */
#define OFF_DEFAULT_DAC_HIGH               0x985  /* default_dac_palette, colours 8-15 */
#define OFF_DEFAULT_EGA_PALETTE            0x99d
#define OFF_TAP_DAC_LOW                    0x126  /* tap_dac_palette, colours 0-7 */
#define OFF_TAP_DAC_HIGH                   0x13e  /* tap_dac_palette, colours 8-15 */
#define OFF_TAP_EGA_PALETTE                0x156
#define OFF_PICTURE_EGA_PALETTE            0x167
#define OFF_PICTURE_DAC_LOW                0x178  /* picture_dac_palette, colours 0-7 */
#define OFF_PICTURE_DAC_HIGH               0x190  /* picture_dac_palette, colours 8-15 */
#define SCANCODE_TO_DIGIT                  0x2f  /* digit key make code + 2Fh = ASCII digit */
#define PAC_SECOND_OFF                     0x100  /* tables in segment 109b */
#define PAC_FIRST_OFF                      0x200
#define PAC_LOOKUP_OFF                     0x300
#define PROGRAM_END_SEG                    0x2065
#define TAP_BUFFER_PARAS                   0x2ee0
#define PICTURE_TICKS                      0xc8  /* a picture stays 3.7 seconds */
#define MENU_TICKS                         0x96  /* one of the two menu waits, 2.7 seconds */
#define MENU_WAITS                         2
#define INT9_VECTOR_OFFSET                 0x24
#define PAC_FILE_MAX                       0x5dc0
#define TAP_READ_BYTES                     0xfff0
#define TAP_READ_PARAS                     0xfff
#define TAP_PALETTE_COLOURS                0x10
#define TAP_CHANNEL_MASK                   7  /* 3 bits per colour channel; also the factor to 6 bits */
#define TAP_FIRST_DELTA                    0x20  /* the palette is in front of it */
#define SEG_FNAMES                         SEGMENT_OF(fname_m_tap)
#define SEG_DATA                           SEGMENT_OF(frame_buffer)
#define SEG_PAC_TABLES                     SEGMENT_OF(pac_pair_codes)
#define OFF_FNAME_M_TAP                    0
#define OFF_FNAME_D_TAP                    0xb
#define OFF_FNAME_MCGA                     0x30
#define OFF_FNAME_4XUSA                    0x3e
#define OFF_FNAME_TITLE                    0x4d
#define OFF_SCRIPT_M_TAP                   0x5c
#define OFF_SCRIPT_D_TAP                   0x6b
#define TAP_STEP_BACKWARD                  0xff  /* anim_frame_step */
#define SAVE_NAME_DIGIT                    7  /* place of the digit in fname_save */

/* ---- VideoType: BiosCommArea.video_type */
#define VIDEO_CGA                          0  /* mode 4 */
#define VIDEO_TANDY                        2  /* mode 9 */
#define VIDEO_EGA                          6  /* mode 0Dh */
#define VIDEO_VGA                          7  /* mode 0Dh with VGA palette */
#define VIDEO_MCGA                         8  /* mode 13h; LEGGO only */
#define VIDEO_CHECK_FAILED                 0xff  /* INTRO configuration check failed */

/* ---- LocatorType: BiosCommArea.locator */
#define LOCATOR_KEYBOARD                   0
#define LOCATOR_MOUSE                      1

/* ---- SoundType: BiosCommArea.sound_type */
#define SOUND_ADLIB                        0  /* S00.BIN */
#define SOUND_ROLAND                       1  /* S00.BIN, MT-32 */
#define SOUND_SPEAKER_FALLBACK             2  /* set by LEGGO when memory is short */
#define SOUND_SPEAKER                      3  /* R42.BIN */
#define SOUND_NONE                         4

/* ---- ScanCode: PC XT keyboard make codes */
#define KEY_NONE                           0
#define KEY_ESC                            1
#define KEY_1                              2
#define KEY_2                              3
#define KEY_3                              4
#define KEY_4                              5
#define KEY_5                              6
#define KEY_6                              7
#define KEY_7                              8
#define KEY_8                              9
#define KEY_9                              0xa
#define KEY_0                              0xb
#define KEY_MINUS                          0xc
#define KEY_EQUALS                         0xd
#define KEY_BACKSPACE                      0xe
#define KEY_TAB                            0xf
#define KEY_Q                              0x10
#define KEY_W                              0x11
#define KEY_E                              0x12
#define KEY_R                              0x13
#define KEY_T                              0x14
#define KEY_Y                              0x15
#define KEY_U                              0x16
#define KEY_I                              0x17
#define KEY_O                              0x18
#define KEY_P                              0x19
#define KEY_LBRACKET                       0x1a
#define KEY_RBRACKET                       0x1b
#define KEY_ENTER                          0x1c
#define KEY_CTRL                           0x1d
#define KEY_A                              0x1e
#define KEY_S                              0x1f
#define KEY_D                              0x20
#define KEY_F                              0x21
#define KEY_G                              0x22
#define KEY_H                              0x23
#define KEY_J                              0x24
#define KEY_K                              0x25
#define KEY_L                              0x26
#define KEY_SEMICOLON                      0x27
#define KEY_QUOTE                          0x28
#define KEY_BACKQUOTE                      0x29
#define KEY_LSHIFT                         0x2a
#define KEY_BACKSLASH                      0x2b
#define KEY_Z                              0x2c
#define KEY_X                              0x2d
#define KEY_C                              0x2e
#define KEY_V                              0x2f
#define KEY_B                              0x30
#define KEY_N                              0x31
#define KEY_M                              0x32
#define KEY_COMMA                          0x33
#define KEY_PERIOD                         0x34
#define KEY_SLASH                          0x35
#define KEY_RSHIFT                         0x36
#define KEY_KP_STAR                        0x37
#define KEY_ALT                            0x38
#define KEY_SPACE                          0x39
#define KEY_CAPSLOCK                       0x3a
#define KEY_F1                             0x3b
#define KEY_F2                             0x3c
#define KEY_F3                             0x3d
#define KEY_F4                             0x3e
#define KEY_F5                             0x3f
#define KEY_F6                             0x40
#define KEY_F7                             0x41
#define KEY_F8                             0x42
#define KEY_F9                             0x43
#define KEY_F10                            0x44
#define KEY_NUMLOCK                        0x45
#define KEY_SCROLLLOCK                     0x46
#define KEY_HOME                           0x47
#define KEY_UP                             0x48
#define KEY_PGUP                           0x49
#define KEY_KP_MINUS                       0x4a
#define KEY_LEFT                           0x4b
#define KEY_KP5                            0x4c
#define KEY_RIGHT                          0x4d
#define KEY_KP_PLUS                        0x4e
#define KEY_END                            0x4f
#define KEY_DOWN                           0x50
#define KEY_PGDN                           0x51
#define KEY_INS                            0x52
#define KEY_DEL                            0x53

/* ---- TextCode: control bytes in text strings */
#define TXT_NUMBER                         0xf7  /* 32-bit number follows */
#define TXT_CURSOR                         0xfc  /* x y follow */
#define TXT_BACKGROUND                     0xfd  /* colour follows */
#define TXT_COLOUR                         0xfe  /* colour follows */
#define TXT_END                            0xff
#define INT_SYSTEM                         0x15
#define INT_KEYBOARD                       0x16
#define INT_TIME                           0x1a
#define INT_MOUSE                          0x33
#define INT_VIDEO                          0x10
#define INT_DISK                           0x13
#define INT_DOS                            0x21  /* software interrupt numbers */

/* ---- TapOp: command byte of a .TAP animation script */
#define TAP_PLAY                           0  /* first last delay: play frames in either direction */
#define TAP_WAIT                           1  /* n: set the countdown to n-1 and wait for it */
#define TAP_RESET                          2  /* clear the screen, set the palette, rebuild the current frame */
#define TAP_PRESENT                        3  /* show the frame */
#define TAP_RESTART                        4  /* wait for the countdown, then start again */
#define TAP_END                            0xff  /* any other value ends the script */

#endif
