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
#define SCREEN_ROW_BYTES                   0x28  /* bytes per row in one plane */
#define SCREEN_ROWS                        0xc8
#define SCREEN_PLANES                      4
#define PLANE_BYTES                        0x1f40  /* 200 rows x 40 bytes; distance between planes in the 32000 byte buffers */
#define PLANE_WORDS                        0xfa0
#define PLANE1_OFFSET                      0x1f40  /* plane n of a buffer in memory starts at n*1F40h */
#define PLANE2_OFFSET                      0x3e80
#define PLANE3_OFFSET                      0x5dc0
#define FRAME_BYTES                        0x7d00  /* four planes */
#define FRAME_WORDS                        0x3e80
#define SEG_CGA_VIDEO                      SEGMENT(0xb800)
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
#define PLANE3_BIT                         8  /* bit of plane 3 in a colour */
#define ALL_PLANES                         0xf
#define CRTC_REG_START_LOW                 0xd
#define SCREEN_ROW_WORDS                   0x14  /* 320 pixels, one plane */
#define TEXT_ROW_BYTES                     0x140  /* 8 pixel rows */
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
#define FACING_MASK                        3  /* one of the 4 facings, sides or directions of a step */
#define CELL_HALF_WIDTH                    0x10  /* a floor cell is a diamond of 32x16 pixels */
#define CELL_HALF_HEIGHT                   8
#define SPELL_FRAME_MASK                   3  /* stationary spell: 4 pictures */
#define ROOM_EXIT_SHAPE_MASK               0xf  /* map picture by exits: 16 combinations */
#define REGENERATION_FRAME_MASK            0xf  /* healing song: every 16th frame */
#define ACTOR_INDEX_MASK                   0xf  /* occupancy code f0-fb: number of the actor */
#define DIRECTION_VARIABLE_MASK            0xf  /* number in RoomTrigger.args */
#define ROOM_KEEP_BITS                     0x1f  /* room code without the three bits for flip and transpose */
#define WEAPON_NO_BACKSTAB                 0x80  /* WeaponStats.flat_damage */
#define LUCK_ROLL_MASK                     7  /* saved if luck is greater than the roll */
#define HELD_LINE_END_2_WORDS              0xa  /* txt_held_item_line: place after the first name word and TXT_ITEM_WORD */
#define FLOOR_SHAPE_BYTES                  0xc0  /* 32x16 pixels, 3 planes */
#define MIX_LARGE_RUNE_BYTES               0x180  /* 32x32 pixels, 3 planes */
#define CHART_COLUMN_RUNES                 8  /* the recipe chart shows runes 8-15 in the second column */
#define SITE_TOWN_SHOPS_BITS               0x30  /* site_type of a town: number of its set of shops */
#define SITE_VILLAGE_SHOPS_BITS            0x70  /* site_type of a village: number of its pair of shops */
#define ACTION_TEXT_COLOURS_CGA            0xbf60  /* CGA: the normal colours from the third entry on */
#define FACING_AXIS_BIT                    1  /* facings 0/2 and 1/3 are the two axes; also the difference between two axes */
#define DAYS_PER_WEEK                      7
#define FLASH_BURST_FRAME                  8  /* effect_start_frame of the burst; it has a sound of its own */
#define NOT_THERE                          0x80  /* Cell.x: the actor is not in the room yet; Cell.y: dead or gone */
#define KEY_USED                           0xff  /* LockedDoor.key: the door is unlocked */
#define REINFORCEMENTS_ON                  0xff  /* reinforcements_enabled */
#define TRIGGER_NO_ACTOR                   0xff  /* RoomTrigger.args of a teleporter: list end */
#define RUNE_ROW_MASK                      3  /* rune buttons: 4 rows */
#define RUNE_COLUMN_MASK                   0xc  /* and columns of 4 runes */
#define COLOUR_HERO_TAKES                  2  /* text colours of the messages */
#define COLOUR_MONSTER_HURT                0xb
#define COLOUR_HERO_HURT                   6
#define INK_MASK                           0xf  /* colour 0-15 in a ColourMap byte */
#define TEXT_PAPER                         0xf  /* background of texts and menus */
#define TOWN_BAR_FRAME_COLOUR              4
#define MOB_PICTURE_ROWS                   0xf
#define RECLOTHE_PAPER                     0xf
#define TOWN_BAR_COLOUR                    0xc
#define TXT_ITEM_WORD                      0xf9
#define TILE_FIRST_FLOOR                   5
#define SONG_MASK                          7
#define SEG_OBJECT_GFX                     SEGMENT_OF(object_frames)  /* furniture and door graphics */
#define SEG_HERO_SPRITES                   SEGMENT_OF(hero_sprites)
#define SEG_TILES                          SEGMENT_OF(fixed_icon_colours)  /* floor shapes, item icons, HUD graphics */
#define SEG_DATA                           SEGMENT_OF(heroes)
#define SEG_BACK_BUFFER                    SEGMENT_OF(loaded_magic_low)  /* compose screen, 32000 bytes + conversion tables */
#define ROOM_TEMPLATE_MASK                 0xf
#define ROOM_SIZE                          0xa  /* cells per side */
#define ROOM_ORIGIN_Y                      6
#define ROOM_ORIGIN_X                      0x90  /* x of the top corner of the floor */
#define PORTRAIT_FRAME                     0x180  /* sprite 1 of the hero */
#define OUTLINE_UNCHANGED                  1
#define OCC_FIXTURE_END                    0x90
#define OCC_ACTOR                          0xf0
#define NUM_BLANK_2                        0x40  /* high byte flag: one more leading blank */
#define NUM_BLANK_1                        0x80  /* high byte flag: one leading blank */
#define NO_POINTER                         0xffff
#define MIXED_SPELL_SLOTS                  0xa
#define MAP_SIZE                           0x10  /* squares per side of a level */
#define INVENTORY_LAST                     0xf
#define HERO_SIZE                          0x80
#define HERO_COUNT                         4
#define HERO_BANK_BYTES                    0x3c00
#define FLOOR_RECORD_HEADER                4
#define BLANK                              0x20
#define ACTOR_FIRST_MONSTER                4  /* actor index 0-3 hero, 4-0b monster */
#define ACTION_USE_OFFHAND                 6
#define ACTION_USE_ITEM                    8
#define ACTION_TAKE                        1
#define ACTION_SHUT                        4
#define ACTION_PUSH                        0
#define ACTION_OPEN                        3
#define ACTION_LOOK                        2
#define ACTION_CLASS                       5
#define ACTION_CALL_PARTY                  9
#define ACTION_ATTACK                      7
#define SEG_CODE                           SEGMENT_OF(saved_int9_segment)
#define STACK_TOP                          0xa32  /* top of the main program's stack */
#define PROGRAM_END_SEGMENT                0x5b16  /* first paragraph after the program image */
#define WORK_BUFFER_PARAGRAPHS             0x7d0
#define SOUND_PARAGRAPHS_SPEAKER           0x18d
#define SOUND_PARAGRAPHS_S00               0x2f8
#define MUSIC_PARAGRAPHS_ROLAND            0x2bf
#define MUSIC_PARAGRAPHS_ADLIB             0x435
#define SAVE_SIZE                          0x67c4  /* saved part of the data segment */
#define DISK_FULL_KB                       0x1a  /* free space below this after a short write = disk full */
#define NEW_GAME_PICTURE_TICKS             0xc8
#define FRAME_TICKS                        6  /* timer ticks per game frame */
#define PIT_DIVISOR_BYTE                   0x55  /* divisor 5555h = 54.6 Hz */
#define PIT_FULL_BYTE                      0xff
#define PIT_CH0_MODE3                      0x3e
#define BIOS_TICK_RATIO                    3
#define ISR_INT9_OFFSET                    0x611
#define ISR_INT24_OFFSET                   0x504
#define ISR_INT8_OFFSET                    0x4c5
#define IVT_INT9                           0x24
#define IVT_INT24                          0x90
#define IVT_INT80                          0x200
#define DRIVER_TICK                        2
#define DRIVER_PLAY                        1
#define DRIVER_STOP                        3
#define DRIVER_CLOSE                       0xa
#define DRIVER_INIT_ADLIB                  1
#define DRIVER_INIT_ROLAND                 4
#define DRIVER_ENTRY_OFFSET                4
#define VOICE_MUSIC                        1
#define VOICE_EFFECT                       7
#define SOUND_EFFECT_COUNT                 0x11
#define POINTER_MAX_X                      0x136
#define POINTER_MAX_Y                      0xb8
#define POINTER_ACCEL_TICKS                0xc
#define POINTER_MAX_SPEED                  5
#define POINTER_ROWS                       0x10
#define SCREEN_WIDTH                       0x140
#define RNG_ZERO_SUBSTITUTE                0xff
#define FLASH_LAST_FRAME_A                 8
#define FLASH_LAST_FRAME_B                 0xc
#define OBJ_EFFECT_FLASH                   0x10
#define OBJ_STATIONARY_SPELL               0x40
#define OBJ_MISSILE                        0x50
#define OBJ_ACTOR                          0xf0
#define REAGENT_LIMIT                      0x3e7
#define CHEAT_HP                           0x3e7
#define LEVEL_LIMIT                        0x16
#define FORCED_DISK_MENU                   0xff
#define CAST_DELAY_LIMIT                   0xa
#define FIXTURE_BLOCK_BYTES                0xfa8
#define FIXTURE_COMMON_WORDS               0x888
#define FIXTURE_BLOCK_A_WORDS              0x47c
#define FIXTURE_BLOCK_B_WORDS              0x358
#define FIXTURE_BLOCKS_B                   0x8f8  /* offset after the first group of blocks */
#define TILE_SET_COUNT                     7
#define TILE_SHAPE_BYTES                   0x600
#define TILE_SHAPE_WORDS                   0x300
#define TILE_CODES                         0x2a00  /* offset of the code tables in TILESX */
#define TILE_CODE_BYTES                    0x200
#define TILE_CODE_WORDS                    0x100
#define ASCII_LOWER_CASE                   0x20
#define ASCII_LOWER_CASE2                  0x2020
#define OPCODE_NOP                         0x90  /* patched over the RET of expand_3plane_word: run the outline code */
#define OPCODE_RET                         0xc3
#define TILE_EXIT_FIRST                    1  /* exit tile; the party cannot be switched while a hero stands on it */
#define EQUIP_SLOT_LAST                    8
#define SELECT_PICTURE_BITS                0x1f
#define MISC_ALTERNATE_PICTURE             0x10
#define NAME_FIELD_BYTES                   0x11  /* two name words and their length bytes */
#define NAME_TEXT_BYTES                    0x10
#define ITEM_WORD_CORPSE_FIRST             0x5f  /* item_word_list index of "<hero>'s" */
#define ASCII_QUOTE                        0x27
#define ASCII_S                            0x73
#define MUSIC_DIGIT_DUNGEON                0x31  /* second digit of PACS/R??.PAC */
#define MUSIC_DIGIT_OVERLAND               0x32
#define MUSIC_DIGIT_ROLAND                 0x30  /* first digit */
#define MUSIC_DIGIT_SPEAKER                0x34
#define MUSIC_DIGIT_ADLIB                  0x38
#define TUNE_LOOP_FLAG                     0x80
#define MAILBOX_STOP                       0xff
#define POINTER_KEYS_FIRE                  0x10
#define WINDOW_BORDER                      7
#define WINDOW_INSIDE_X                    8
#define WINDOW_CORNER_WIDTH                0x10
#define WINDOW_CORNER_IMAGE                0xb21c
#define WINDOW_CORNER_DIMS                 0x701  /* 7 rows, 1 word */
#define WINDOW_EDGE_H_IMAGES               0xb246
#define WINDOW_EDGE_H_BYTES                0x2a
#define WINDOW_EDGE_V_IMAGES               0xb396
#define WINDOW_EDGE_V_BYTES                0x60
#define WINDOW_EDGE_V_DIMS                 0x1001
#define WINDOW_PIECE_MASK                  7  /* 8 random pieces */
#define BLIT3_ENTRY                        0x71d3
#define BLIT3_FLIP_V_ENTRY                 0x71c0
#define BLIT3_MIRROR_H_ENTRY               0x72ec
#define SCREEN_RIGHT_MARGIN_X              0x130
#define SCREEN_BOTTOM_MARGIN_Y             0xc0
#define INV_PANEL_X                        0x1c
#define INV_PANEL_Y                        0x84
#define INV_PANEL_WIDTH                    0xf1
#define INV_PANEL_HEIGHT                   0x31
#define SLOT_CORNER_IMAGE                  0xabb6
#define SLOT_CORNER_IMAGE_BUTTONS          0xabfe
#define SLOT_CORNER_DIMS                   0xc01
#define SLOT_MIRROR_X                      0xf
#define SLOT_MIRROR_Y                      0xb
#define SLOT_SIZE                          0x18
#define SLOT_GRID_X                        0x19
#define SLOT_GRID_Y                        0x85
#define SLOT_BUTTONS_X                     0xd9
#define SLOT_COLUMNS                       8
#define BUTTON_IMAGES                      0xac46
#define BUTTON_DIMS                        0x1001
#define BUTTON_X_LEFT                      0xe0
#define BUTTON_X_RIGHT                     0xf8
#define BUTTON_Y_TOP                       0x88
#define BUTTON_Y_BOTTOM                    0xa0
#define CROSS_COLOUR_MAP                   0x29
#define CROSS_IMAGE                        0x9978  /* in 29f4 (UINV.PAC) */
#define CROSS_DIMS                         0x1001
#define STATS_PANEL_X                      0x18
#define STATS_PANEL_Y                      0x11
#define STATS_PANEL_WIDTH                  0xe8
#define STATS_PANEL_HEIGHT                 0x67
#define STATS_LINE_X                       0x28
#define STATS_LINE_WIDTH                   0xd8
#define STATS_TEXT_X                       0x48
#define STATS_TEXT_Y                       0x38
#define STATS_TEXT_WIDTH                   0xb7
#define STATS_TEXT_HEIGHT                  0x17
#define STATS_COUNT_LAST                   8
#define STATS_HP_FIELD                     0x24
#define STAT_BYTE_FIRST                    3  /* layout entries below are words */
#define BORDER_TILE_WIDTH                  0xe
#define BORDER_TILES                       0x12
#define BORDER_TOP_LEFT                    0xadc6
#define BORDER_TOP                         0xae7a
#define BORDER_TOP_RIGHT                   0xaece
#define BORDER_BOTTOM                      0xb08a
#define BORDER_BOTTOM_RIGHT                0xb0de
#define BORDER_LEFT                        0xb1da
#define BORDER_TOP_Y                       2
#define BORDER_BOTTOM_Y                    0xb8
#define BORDER_BOTTOM_LEFT_Y               0xb6
#define BORDER_LEFT_ROWS                   0xb
#define ARMOUR_DISPLAY_BASE                0xa  /* shown armour = 10 - armour */
#define ASCII_PLUS                         0x2b
#define ASCII_MINUS                        0x2d
#define TWO_DIGITS                         0x64
#define ONE_DIGIT                          0xa
#define PORTRAIT_X                         0x11d
#define PORTRAIT_Y                         0x19
#define PORTRAIT_SPACING                   0x28
#define PORTRAIT_FRAME_DIMS                0x1501
#define PORTRAIT_FRAME_X                   0x119
#define PORTRAIT_FRAME_Y                   0x14
#define PORTRAIT_FRAME_IMAGE               0xaaf0
#define PORTRAIT_FRAME_COLOURS             0x68
#define PORTRAIT_JOINT_IMAGE               0xab8c
#define PORTRAIT_END_IMAGE                 0xab6e
#define PORTRAIT_END_DIMS                  0x501
#define OVAL_INSETS                        0x12
#define MESSAGE_WIDTH_LAST                 0x1a
#define HERO_NAME_WORD                     0x18
#define HOME_NAME_WORD                     0x20
#define CLASS_NAME_WORD                    0xa7
#define STEED_NAME_WORD                    0xb5
#define SITE_NAME_WORD                     0x46
#define ITEMF_TYPE_BITS                    0x30
#define SONG_DEFENCE_FIELD                 0xe
#define SONG_DEFENCE_FACTOR                0x19  /* defence bonus = amount * 25 / 2 */
#define ITEM_ICON_ROW1_Y                   0x88
#define ITEM_ICON_ROW2_Y                   0xa0
#define ITEM_ICON_X                        0x20
#define ITEM_ICON_SIZE                     0x11
#define ITEM_ICON_IMAGE                    0x84ae
#define ITEM_ICON_DIMS                     0xf01
#define OUTLINE_EQUIPPED                   6
#define OUTLINE_HELD                       0xb
#define OUTLINE_HELD_EQUIPPED              9
#define OUTLINE_POINTS                     8
#define FIELD_AFTER_EQUIPMENT              9  /* equipment[9] is held_index */
#define FLOOR_ITEM_X                       0x98
#define FLOOR_ITEM_IMAGES                  0x7b9c
#define FLOOR_ITEM_ROW_BYTES               6
#define CELL_LOW_NIBBLE                    0xf
#define ACTOR_FLAGS_DRAWN                  0x7b
#define SIZE_CLASS_HERO                    3
#define MONSTER_COLOUR_MAPS                0xb696
#define SHADOW_COLOURS                     0x4606
#define SPRITE_FRAME_UNIT                  0x60  /* times 4 = 180h bytes per frame */
#define ACTOR_ORIGIN_Y                     0xfff3
#define BURST_COLOUR_MAPS                  0xbb76
#define BURST_IMAGES                       0x8d0
#define SPELL_COLOUR_MAPS                  0xbbd6
#define SPELL_IMAGES                       0x156c
#define SPELL_IMAGE_BYTES                  0xae
#define SPELL_IMAGE_DIMS                   0x1d02
#define MISSILE_COLOUR_MAPS                0xbc36
#define MISSILE_IMAGES                     0x30
#define MISSILE_IMAGE_BYTES                0x45
#define MISSILE_IMAGE_DIMS                 0x1701
#define MISSILE_ORIGIN_Y                   0xfff7
#define RUNE_FIRST_EFFECT                  4
#define HERO_SPRITE_FILE_FIRST             0x1a  /* SPIT/M1A.PAC */
#define HERO_SPRITE_FILE_ALTERNATE         4
#define RETREAT_ICON_A_IMAGE               0xa586
#define RETREAT_ICON_B_IMAGE               0xa5e6
#define RETREAT_ICON_X                     0x120
#define RETREAT_ICON_A_Y                   0x19
#define RETREAT_ICON_B_Y                   0x13
#define RETREAT_ICON_A_DIMS                0x602
#define RETREAT_ICON_B_DIMS                0xa01
#define DUNGEON_AREAS_BYTES                0x24  /* size of dungeon_click_handlers */
#define INVENTORY_AREAS_BYTES              0x12  /* size of inventory_click_handlers */
#define DUNGEON_KEY_COUNT                  0xa  /* entries of dungeon_key_handlers */
#define FUNCTION_KEY_HEROES                4  /* F1-F4 select a hero */
#define ROOM_CLICK_X_HALF_TILE             0x10
#define ACTION_BITS_OPEN_SHUT              0x18
#define EFFECT_KIND_TELEPORT               0xc
#define QUEST_ITEM_KEY_FIRST               0x85
#define QUEST_ITEM_END                     0x9d
#define CORPSE_FIRST                       0x99  /* item number of the corpse of hero 0 */
#define MYSTIC_FIRST                       0x59
#define MYSTIC_END                         0x5d
#define USABLE_BAG_END                     0x66
#define LUCK_ITEM_FIRST                    0x83
#define LUCK_ITEM_END                      0x85
#define REAGENT_BAG_FIRST                  0x5e
#define REAGENT_INDEX_REVERSE              7
#define REAGENT_BAG_BASE                   0x10
#define REAGENT_BAG_RANDOM                 0xf
#define LUCK_TRIES                         9  /* 9 for the Craven Image, 17 for the Holy Relic */
#define MAP_WINDOW_X                       0x30
#define MAP_WINDOW_Y                       8
#define MAP_WINDOW_WIDTH                   0xd0
#define MAP_WINDOW_HEIGHT                  0x91
#define MAP_TITLE_COLUMNS                  0x1e
#define MAP_COLOURS                        0x35
#define MAP_ROOMS_X                        0x60
#define MAP_ROOMS_Y                        0x18
#define MAP_MARK_OFFSET                    0x3cc  /* row 24, column 12 */
#define MAP_MARK_COLOUR                    6
#define MAP_MARK_CHAR                      0x7d
#define MAP_LAST_ROW                       0xf
#define GRID_X                             0x1c
#define GRID_ROW2_Y                        0x9c
#define DISK_MENU_SLOT_LAST                0xa
#define QUIT_MENU_INDEX                    4  /* F5 - F1 */
#define SAVE_MENU_INDEX                    9  /* F10 - F1 */
#define HOME_NAME_RUNEMASTER               0x23
#define CHEAT_TA                           0x6174
#define CHEAT_G                            0x67
#define CHEAT_ON                           0x6e6f
#define CHEAT_E                            0x65
#define CHEAT_TW                           0x7774
#define CHEAT_O                            0x6f
#define CHEAT_GO                           0x6f67
#define CHEAT_D                            0x64
#define CHEAT_ALL                          0xffff
#define CHEAT_GOLD_HI                      0x14
#define CHEAT_QUEST_STAGE                  0xd
#define MISC_INVULNERABLE                  0x80
#define MISC_KEEP_BITS                     0x1f
#define FIXTURE_FILE_COMMON                0x32  /* PACS/F2.PAC */
#define FIXTURE_SET_COUNT                  8
#define FIXTURE_COMMON_DEST                0x8bea
#define TILE_FILE_DEST                     0x1adc
#define TILE_SHAPES_DEST                   0x739c
#define SONG_WINDOW_X                      0x20
#define SONG_WINDOW_Y                      0x28
#define SONG_WINDOW_WIDTH                  0xf0
#define SONG_WINDOW_HEIGHT                 0x5c
#define SONG_NUMBERS_OFFSET                0xa05  /* row 64, column 5 */
#define SONG_TITLES_OFFSET                 0xa07
#define SONG_TITLE_COLOUR                  0xa
#define SONG_TITLE_WORD                    0x8f
#define SONG_COUNT                         8
#define TEXT_ROW_OFFSET                    0x140  /* 8 pixel rows */
#define SONG_LIST_X                        0x36
#define SONG_LIST_X_END                    0x118
#define SONG_LIST_Y                        0x40
#define CAST_LIST_X                        0x38
#define CAST_LIST_X_END                    0x108
#define CAST_LIST_Y                        0x38
#define LAST_SLOT                          9
#define NO_CHOICE                          0xffff
#define CAST_WAITING                       0xff
#define ACTOR_FLAGS_RAGE                   0x21
#define PERCENT                            0x64
#define CORRIDOR_ROOM_DOTS                 2  /* template numbers 0 and 1 are drawn by their exits */
#define IDLE_SCRIPT_START                  5
#define SCROLL_TICKS_START                 3
#define TUNE_COUNT_SPEAKER                 9  /* number of tunes + 1 */
#define POINTER_PLANE_BYTES                0x280  /* 16 rows of 40 bytes */
#define TANDY_POINTER_COPY_BYTES           0xa0  /* picture + mask, the second copy is for odd x */
#define WINDOW_PIECE_SIZE                  0x10
#define STATS_LINES_YX                     0xe6b  /* y 6bh; the high byte is replaced */
#define STATS_LINE_COLOUR_FIRST            0xe
#define STATS_LINE_COLOUR_LAST             0xc
#define BORDER_TOP_LEFT_DIMS               0xf02
#define BORDER_TILE_DIMS                   0xe01
#define BORDER_RIGHT_DIMS                  0xe03
#define BORDER_BOTTOM_LEFT_DIMS            0x1002
#define BORDER_LEFT_DIMS                   0xb01
#define BORDER_LEFT_YX                     0xf11  /* 15 pieces from y 11h */
#define STATS_TEXT_COLOUR                  0xf
#define FLAG_OFF                           0xff  /* guard_flag and backstab_flag: 0 = yes */
#define HERO_NAME_FROM_HOME_WORD           0x14  /* (home word - 14h) * 2 = first name word */
#define STAT_BYTES_LAST                    0xc  /* offset of the last of 7 base/current pairs */
#define STAT_INDEX_MASK                    7
#define ITEM_ICON_COLOUR                   0xc
#define MSG_CLOSE                          0xff  /* end of text; also requests "can't use that" */
#define ITEM_WORD_NONE                     0xff
#define CANNOT_USE_NAME_BASE               0xc  /* (hero + 0ch) * 2 = first name word */
#define PORTRAIT_FRAME_MIRROR_X            0x17
#define PORTRAIT_FRAME_MIRROR_Y            0x14
#define PORTRAIT_END_X                     0x128
#define PORTRAIT_END_TOP_Y                 0x13
#define PORTRAIT_END_BOTTOM_Y              0xb1
#define PORTRAIT_JOINT_Y                   0x39
#define PORTRAIT_JOINT_X                   0x127
#define PORTRAIT_JOINT_DIMS                0x701
#define OVAL_X                             0x11
#define OVAL_Y                             3
#define OVAL_FIRST_WIDTH                   4
#define FLOOR_ITEM_CELL_ROWS               0x10
#define OUTLINE_CYCLE_MASK                 7
#define PATH_NOT_PLANNED                   0xff  /* Actor.path_steps_left: no path, search again */
#define DISK_BUTTON_INDEX                  3
#define NOT_HELD                           0xff  /* HeroRecord.held_index */
#define QUEST_STAGE_MASK                   0x7f
#define REAGENT_COUNT                      8
#define BYTES_PER_KB                       0x400
#define SONG_LAST_ROW_REV                  1  /* 9 - row, exclusive: 8 rows */
#define NO_CHOICE_BYTE                     0xff
#define SIX_SIDES                          6
#define D8_MASK                            7
#define IRET_STUB_SEGMENT                  SEGMENT_OF(iret_stub)  /* 5957:0000 holds a lone IRET, the handler put into vector 80h */
#define BORDER_TILES_X                     0x20  /* the 18 pieces of the top and bottom border start here */
#define DS_PARTY_SPRITE_FILES              0x26e  /* offset of party_sprite_files */
#define DS_MONSTER_SPRITE_FILES            0x272  /* offset of monster_sprite_files */
#define DS_REAGENT_STOCK                   0x204  /* offset of reagent_stock */
#define DS_WORLD_DISK_PROBE                0x807a  /* offset of world_disk_probe_name */
#define DS_DUNGEON_DISK_PROBE              0x80c0  /* offset of dungeon_disk_probe_name */
#define DS_GAME_DISK_PROBE                 0x8108  /* offset of game_disk_probe_name */
#define DS_SAVE_FILE_NAME                  0x68ed  /* offset of save_file_name */
#define SS_CATEGORY_THRESHOLDS             0x20  /* offset of item_category_thresholds in the stack segment */
#define SS_ACTOR_OFFSET_TABLES             0x2a  /* offset of actor_offset_tables in the stack segment */
#define SS_OUTLINE_DX                      0xe  /* offset of outline_offsets - 2: indexed by pass 1-8 * 2 */
#define SS_OUTLINE_DY                      0xf
#define SS_POINTER_SPRITE                  0x2b2  /* offset of pointer_sprite_tandy_cga in the stack segment */
#define SS_POINTER_PLANES_EGA              0x312  /* offset of pointer_planes_ega in the stack segment */
#define SS_POINTER_MASK_EGA                0x392  /* offset of pointer_mask_ega in the stack segment */
#define HERO_FIELD_HP                      0x22  /* offset of HeroRecord.hp */
#define HERO_FIELD_HP_MAX                  0x24  /* offset of HeroRecord.hp_max */
#define TANDY_ROW_MASK                     0xfc  /* y without the number of the interlaced bank (4 banks) */
#define CGA_ROW_MASK                       0xfe  /* y without the number of the interlaced bank (2 banks) */
#define NO_MONSTER                         0xffff  /* free slot of monster_actors */
#define NO_ACTOR                           0xffff
#define ROOM_CELL_COUNT                    0x64
#define MONSTER_SLOTS                      8
#define ACTOR_INDEX_END                    0xc  /* higher attacker indexes are neither hero nor monster */
#define CELL_NONE                          0xffff  /* no cell */
#define CELL_ABSENT_BITS                   0x8080  /* Cell as word: x bit7 not on the map or y bit7 dead */
#define CELL_COORD_BITS                    0xf0f  /* Cell as word without the bit7 marks */
#define TILE_LEVEL_EXIT                    3  /* exit tiles 3 and 4 also change the level */
#define TILE_STAINABLE                     8  /* floor tiles 8-8bh have a stained variant with bit0 set */
#define TILE_STAINABLE_END                 0x8c
#define TILE_TOGGLE                        0xa0  /* tiles a0-af are floor plates; bit0 = pressed */
#define TILE_TOGGLE_END                    0xb0
#define TILE_VOID                          0xc0  /* solid wall before shaping */
#define GFX_PLAQUE                         0x36  /* fixtures 36,37 are plaques with text */
#define GFX_LEVER                          0x38  /* fixtures 38-4b are levers and buttons */
#define GFX_LEVER_END                      0x4c
#define SEG_STACK_DATA                     SEGMENT_OF(combat)
#define VIDEO_PLANAR_FIRST                 4  /* video types 0-3 are CGA and Tandy */
#define MONSTERS_ALL_FOLLOW                6  /* fewer pursuing monsters than this: all of them follow */
#define RESERVE_PER_LOST_MONSTER           4  /* reserve points for a monster that stays behind */
#define RESERVE_PER_LOST_PLAIN             3  /* same for a monster of rank 0 */
#define RESERVE_PER_LOST_RANKED            5  /* same for ranks 1 and 3 */
#define MONSTER_CAST_LEVEL                 0xf4  /* random byte from which a caster monster casts (12 of 256) */
#define BLINK_DELAY                        0xc  /* frames after a phantom prepares a teleport */
#define NEW_PREY_MIN                       0x10  /* random byte from which a monster without prey picks one */
#define LOSE_HIDDEN_PREY_MIN               0xe0  /* random byte from which a monster loses a hidden hero */
#define RANDOM_CELL_MASK                   0x303  /* x and y 0-3 */
#define RANDOM_CELL_BASE                   0x303  /* +3: cells 3-6, the middle of the room */
#define MONSTER_SPELL_DELAY                8  /* frames after a monster spell; a monster with delay >= 10 does not cast */
#define PREFIX_DISPELL_MIN                 0xc8  /* random byte from which a monster spell starts with Dispell */
#define COMBO_SPELL_CHOICES                7  /* 8 prepared spells */
#define POSE_ACTION_FIRST                  0x14  /* sprite frames: 14h + 5*facing + action pose */
#define EFFECT_DEATH_PUFF                  0xf  /* add_tile_effect kind */
#define CELL_MIDDLE                        0x505  /* target of monsters that enter a room */
#define ATTACK_ACTIONS                     7  /* actions 1-7 are attacks and are followed by a pause */
#define SPEED_BASE                         0x18  /* pause after an attack = (18h - speed) / 2 frames */
#define DOOR_TURN_BACK_DELAY               8
#define DOOR_CLOSING_FIRST                 9  /* door phase */
#define SFX_DOOR_BIAS                      0xa  /* + plain door type: sound of the moving door */
#define SFX_BUTTON                         0xa
#define SFX_LEVER                          0xb
#define SFX_CONTAINER                      0xd
#define GFX_BUTTON                         0x3c  /* fixtures 3c-4b use the other lever sound */
#define FRAME_CAN_OPEN                     0x40  /* ObjectFrame.flags: container that can be opened */
#define FRAME_CAN_SHUT                     0x20  /* ObjectFrame.flags */
#define FRAME_LOOT_MASK                    0xf  /* ObjectFrame.flags: loot class, 0 none */
#define ITEM_GOLD_BAG_END                  0x5e
#define ITEM_NO_ITEM                       0xff
#define KEY_ITEM_BASE_MINUS_1              0x84  /* LockedDoor.key + 85h = item; the code adds 1 later */
#define KEY_UNOPENABLE                     0x7f  /* LockedDoor.key */
#define TAKE_DELAY                         8  /* frames */
#define TAKE_NEXT_GOLD_DELAY               2  /* frames until the hero walks to the next bag of gold */
#define UNLOCK_DELAY                       6  /* frames */
#define WORD_MONSTERS                      0x43
#define WORD_MONSTER                       0x44
#define WORD_BLASTS                        0x37
#define WORD_FIRST_BLOW                    0x25  /* bashes ...: verbs of the 8 attack actions */
#define WORD_FIRST_DODGE                   0x2d  /* dodge, ward, block, parry */
#define WORD_A                             0x33
#define WORD_SOME                          0x39
#define WINDOW_TEXT_COLOUR                 0xa
#define WINDOW_TEXT_DY                     9
#define TRIGGER_TYPE_COUNT                 0x1a
#define RANDOM_ROOM_BITS                   0xf0  /* low byte of the room word: transformed rooms have no triggers */
#define FIXTURES_MAX                       0x10
#define TILE_VOID_OPEN                     0xcb  /* void cell that can be walked on */
#define DEFENCE_ACTION_FIRST               8  /* actions 9-12 are dodge, ward, block, parry */
#define GUARD_DELAY_MAX                    8
#define COLOUR_GROUP_MYSTIC_ONLY           4  /* colour maps 20h-27h: only Mystic weapons hurt */
#define ROLL_LIMIT                         0x40
#define HIT_GOOD                           0x28  /* damage + 1/2 below this quality (1-40h) */
#define HIT_VERY_GOOD                      0x19  /* damage + 1/1 */
#define HIT_BEST                           0xa  /* damage + 3/2 */
#define MONSTER_WEAPON                     0x308  /* 3 flat, die 8 */
#define MONSTER_STAT_BASE                  9  /* strength and dexterity of a monster = level/2 + 9 */
#define STAT_BONUS_BASE                    0xd
#define WEAPON_ITEM_FIRST                  0x42
#define WEAPON_ITEM_END                    0x5d
#define LUCK_MIN_FOR_SAVE                  4
#define POPUP_FRAMES                       0xf
#define POPUP_MAX                          0x3e7
#define POPUP_LIMIT                        0x3e8
#define GAME_OVER_FRAMES                   0x14
#define MESSAGE_FRAMES                     0x5a
#define MESSAGE_ROW_HEIGHT                 8
#define MESSAGE_RING_ROWS                  0x18
#define MESSAGE_RING_LAST                  0x19
#define MESSAGE_PANEL_ROW                  0xb0
#define MESSAGE_LAST_COLUMN                0x25
#define PATH_STEPS_MAX                     0xf  /* a path holds 16 directions */
#define PATH_WAVES_UNLIMITED               0x80
#define PATH_CELL_TAKEN                    0x80  /* path_grid: visited or blocked */
#define MONSTER_GROUP_WAVES                7  /* monsters start at most this many steps from the entrance */
#define BATTLE_CAPTAIN_LEVELS              5
#define BATTLE_MAGE_LEVELS                 3
#define BATTLE_LEADER_HP                   0x7d0
#define LOOT_TIER_MAX                      0xb
#define LEVEL_WEAK_MONSTERS                0x62  /* dungeon 6 level 2: only rank 0 sprites */
#define LEVEL_RANK1_A                      0x24  /* dungeon 2 level 4: ranks 0 and 1 */
#define LEVEL_RANK1_B                      0x51  /* dungeon 5 level 1: ranks 0 and 1 */
#define RANK2_LEVEL_LEAD                   4
#define RANK_CASTER                        3
#define UGLY_TEETH_SPRITE_SET              2
#define BOSS_HP                            0x1f40
#define BOSS_FRAME                         0x20
#define UPGRADE_HP                         0x64
#define UPGRADE_LEVEL_HP                   0x32
#define UPGRADE_SPEED                      4
#define MONSTER_SPEED_BASE                 0xc
#define MONSTER_HP_BASE                    0x19
#define HP_FACTOR_LEVEL_25                 0xfa
#define HP_FACTOR_LEVEL_16                 0xc8
#define FOLLOWER_FIRST_DELAY               0x20
#define FOLLOWER_DELAY_STEP                0xc
#define HERO_ENTER_DELAY_STEP              8  /* heroes enter 8 frames apart */
#define RARE_ITEM_CHANCE                   0x28  /* of 256 */
#define CATEGORY_FIRST_SCROLL              0x73
#define CATEGORY_FIRST_ITEM_9D             0x9d
#define CATEGORY_FIRST_BAG                 0x5e
#define DRAW_LIST_BUFFER                   0x5642  /* candidate list of pick_item_by_price_tier */
#define DAMAGE_POPUPS                      0x25e  /* damage_popups, .damage */
#define DAMAGE_POPUP_TIMERS                0x260  /* damage_popups, .timer */
#define DIRECTION_VARIABLES                0x952  /* direction_variables */
#define DOOR_BACK_DIRECTIONS               0x760c  /* door_back_directions */
#define GFX_DOORWAY_FLIPPED                0x81  /* open doorway on the other axis; 1 = open doorway */
#define MISSILE_LOW_DIRECTION_BITS         0x30  /* MissileEntry.motion: direction & 3 */
#define BATTLE_MAP_WRAP                    0xe  /* XOR: rooms 0 and 0fh of the battlefield continue at 0eh and 1 */
#define PLAYING_SONG_UNKNOWN               0xf8  /* equals no song number, so the music is started again */
#define MESSAGE_ROWS_FULL                  0x20  /* four lines waiting */
#define HP_TABLE_LEVELS                    0x10  /* levels below use monster_hp_per_level */
#define HP_FACTOR_LEVEL                    0x19
#define ASCII_N                            0x6e
#define MONSTER_SPRITE_FILES               0x272  /* monster_sprite_files: SPIT/Mnn number by rank */
#define ONE_IN_32_MASK                     0x1f  /* random byte: 0 in 1 of 32 cases */
#define FIRST_RUNE_MASK                    0x1f  /* random index into monster_first_runes and the table behind it */
#define RESERVE_WAITING                    0x8000  /* monster_reserve sleeps until spawn_reinforcements wakes it */
#define ROOM_GENERATED                     0x8000  /* current_room_id: random room without a template */
#define NEW_PREY_CHANCE_MASK               0x30  /* random bits: 0 = a new prey is drawn (1 of 4) */
#define GOLD_RANDOM_MASK                   0x3f  /* random part of a bag of gold */
#define TILE_PROPERTY_TABLE                0x799c  /* 1d47:799c tile_property_table */
#define SCREEN_WIDTH_WORDS                 0x14  /* 40 bytes per row in every plane */
#define PLANE1                             0x1f40  /* offset of plane 1 */
#define PLANE2                             0x3e80  /* offset of plane 2 */
#define PLANE3                             0x5dc0  /* offset of plane 3 */
#define PLANES_END                         0x7d00  /* end of the four planes; table space follows in segment 4176 */
#define SCREEN_WORDS                       0x3e80  /* words in four planes */
#define SEG_VGA                            SEGMENT(0xa000)
#define MSG_PANEL_OFFSET                   0x1b80  /* row 176, first row of the message panel */
#define MSG_PANEL_OFFSET_ROW2              0x1bd0  /* row 178 */
#define MSG_PANEL_ROWS                     0x18
#define MSG_PANEL_ROW                      0xb0  /* screen row 176 */
#define MSG_PANEL_WORDS                    0x13  /* 38 bytes; the last 16 px belong to the status icons */
#define MSG_RING_WRAP                      0x19  /* ring position from which 18h is subtracted */
#define MSG_LINE_DELAY                     0x1e  /* frames between two scrolled lines */
#define PLAY_AREA_WORDS                    0xcf8  /* 166 rows */
#define PLAY_AREA_BAR_WORDS                0xdc0  /* 176 rows, action bar included */
#define PLAY_AREA_ROWS                     0xa6
#define PLAY_AREA_BAR_ROWS                 0xb0
#define MSG_POINTER_ROW                    0x96  /* pointer above this row does not touch the unpainted message area */
#define CGA_BANK_SIZE                      0x2000
#define CGA_TABLE_PLANE1                   0x7d00  /* word per byte, colour bit 1 */
#define CGA_TABLE_PLANE0                   0x7f00  /* word per byte, colour bit 0 */
#define TANDY_REMAP                        0x7d00  /* pixel pair -> Tandy colours */
#define TANDY_P3_LEFT                      0x7e00
#define TANDY_P3_RIGHT                     0x8000
#define TANDY_P2_LEFT                      0x8200
#define TANDY_P2_RIGHT                     0x8400
#define TANDY_P1_LEFT                      0x8600
#define TANDY_P1_RIGHT                     0x8800
#define TANDY_P0_LEFT                      0x8a00
#define TANDY_P0_RIGHT                     0x8c00
#define TANDY_BANK_ADVANCE                 0x1f60  /* next bank minus the 160 bytes just written */
#define TANDY_BANK_WRAP                    0x7f60  /* four banks minus one row */
#define TANDY_BANKS_END                    0x8000
#define SEQ_MASK_PLANE0                    0x102  /* sequencer index 2 (map mask), plane 0 */
#define ROOM_LAST                          9  /* last row or column */
#define ROOM_LAST_CELL                     0x63
#define ROOM_CELL_WORDS                    0x32
#define ROOM_INNER                         8  /* cells per side inside the border */
#define ROOM_FIRST_INNER_CELL              0xb  /* x 1, y 1 */
#define ROOM_FLIP_Y                        0x80  /* room word: template upside down */
#define ROOM_FLIP_X                        0x40  /* room word: template mirrored */
#define ROOM_TRANSPOSE                     0x20  /* room word: rows and columns exchanged */
#define ROOM_RANDOM_FURNITURE              0x10  /* room word: replace furniture by random pieces */
#define ROOM_TRANSFORMED                   0xf0  /* any of the four template bits */
#define GFX_FLIPPED                        0x80
#define GFX_TYPE_MASK                      0x7f
#define GFX_FIRST_FURNITURE                5  /* lower types are unlocked doors */
#define GFX_ONE_CELL                       0x15  /* furniture 05-14 covers two cells */
#define GFX_LOCKED_DOOR                    0x4c
#define GFX_LOCKED_DELTA                   0x4a  /* locked door type minus unlocked door type */
#define GFX_NONE                           0xff  /* table entry without furniture */
#define OBJ_LAST                           0xd  /* index of the last object of a template */
#define OBJ_PER_TEMPLATE                   0xe
#define DOOR_STATE_OPEN                    8
#define DRAW_FURNITURE                     0x80  /* draw list id: furniture 80+n, doors n */
#define DRAW_IDS_PER_KIND                  0x10
#define TILE_BATTLE_EXIT                   2  /* exit cell of the battlefield */
#define TILE_BATTLE_FLOOR                  0xa
#define TILE_CORRIDOR_FLOOR                0xe
#define TILE_FIRST_SPELL                   0xb0  /* b0-bf react to a spell rune */
#define TILE_WALL_OPEN_ABOVE               0xc2
#define TILE_WALL_VOID_LEFT                0xc5
#define TILE_WALL_OPEN_LEFT                0xc8
#define TILE_COLOUR_TABLE                  0x799d  /* tile_property_table+1 */
#define TILE_UNDERLAY_TABLE                0x799d  /* old name of TILE_COLOUR_TABLE, still used at 7827 */
#define TILE_COLOUR_RANDOM                 0xff  /* TileProperty.colour_map: colour drawn from the room seed */
#define TILE_UNDERLAY_RANDOM               0xff  /* old name of TILE_COLOUR_RANDOM, still used at 782f */
#define OCC_BLOCKED                        0xc0  /* occupancy_map: wall or furniture */
#define EXITS_CORRIDOR                     0x78  /* exit mask of a neighbouring corridor: the four middle positions */
#define EXIT_POSITIONS                     6  /* possible exits per side */
#define DOOR_KIND_MASK                     3  /* low bits of an exit mask */
#define RESERVE_SPENT                      0xf0  /* monster_reserve high byte from which the value counts as negative */
#define RESERVE_ROLL_MASK                  0x3f
#define ITEM_GOLD                          0x5d
#define ITEM_FIRST_QUEST                   0x85  /* keys, crystals and corpses 85-9c are never deleted */
#define ITEM_LAST_QUEST_PLUS_1             0x9d
#define FLOOR_STORE_LIMIT                  0xff6
#define FLOOR_KEY_WILDERNESS               0xf0  /* high byte of the record key of the battlefield */
#define MASCOT_IDLE_CHANCE_MASK            0x1f
#define MASCOT_FIRST_IDLE                  4
#define MASCOT_IMAGES                      0xa7ac
#define MASCOT_FRAMES                      0xa668
#define MASCOT_SEQUENCES                   0xa704
#define MASCOT_PART_BASE_IMAGE             0xa646
#define MASCOT_IMAGE_OFFSETS               0xa64a
#define MASCOT_PART_DIMS                   0xa63e
#define MASCOT_PART_OFFSETS                0xa636
#define MASCOT_ROWS                        0x38
#define MASCOT_DIMS                        0x3803  /* rows and words of the 48x56 figure */
#define HUD_QUICK_TILE                     0xc  /* first of the four quick action tiles */
#define HUD_PORTRAIT_TILE                  8  /* first portrait tile */
#define HUD_PART_COUNTS                    0x985e
#define HUD_PART_LISTS                     0x983e
#define HUD_IMAGES                         0x9a2e
#define HUD_IMAGE_OFFSETS                  0x9822
#define HUD_IMAGE_DIMS                     0x9806
#define FIXED_ICON_X                       0x97aa
#define FIXED_ICON_Y                       0x97ac
#define QUICK_TILE_ROWS                    0x14
#define ICON_RALLY                         3
#define RALLY_ICON_COLOURS                 0x37
#define RALLY_ICON_X                       0x120
#define HEALTH_COLUMN_OFFSET               0x1522  /* first saved column */
#define HEALTH_COLUMN_ROWS                 0x1b
#define HEALTH_COLUMN_BYTES                0xd8  /* 27 rows x 8 bytes */
#define HEALTH_ROW_SKIP                    0x26  /* to the next row after one word */
#define HEALTH_COLUMN_STEPS                0x76de  /* health_column_steps minus one word: index 6, 4, 2 */
#define INVENTORY_FIELD                    0x26  /* HeroRecord.inventory */
#define BIG_CHAR_IMAGE                     0x7fc8  /* big_char_image */
#define HEALTH_LEVEL_FULL                  9
#define HEALTH_HEADS                       0xa3d6
#define HEAD_IMAGE_BYTES                   0x48
#define HEAD_HALF_OFFSET                   0xd8  /* image 3: half step */
#define HEAD_DIMS                          0x901
#define HEAD_SPACING                       6
#define HEAD_BOTTOM                        0x12
#define LUCK_LOW                           5  /* below this the heads change colour */
#define SPRITE_SET_BYTES                   0x3c00
#define EQUIPMENT_FIELD                    0x36  /* HeroRecord.equipment */
#define ACTION_BAR_Y                       0xa4
#define ACTION_TEXT_Y                      0xa7
#define SLAB_COLOURS_NORMAL                0xbf56  /* slab_colours_normal, DS is set later by set_colour_map */
#define SLAB_COLOURS_LIT                   0xbf5a
#define ACTION_TEXT_COLOURS_NORMAL         0xbf5e  /* CGA uses +2 */
#define ACTION_TEXT_COLOURS_LIT            0xbf62
#define ACTION_WORDS                       0x7e68  /* action_words, 5 bytes each */
#define ACTION_SLAB                        0xa2b6
#define ACTION_SLAB_DIMS                   0xc03
#define ACTION_JOINT                       0xa38e
#define ACTION_JOINT_DIMS                  0xc01
#define ACTION_JOINT_LAST_X                0x110
#define ACTION_SLOT_WIDTH                  0x28
#define ACTION_BAR_MASKS                   0x9a26
#define ACTION_TEXT_MASKS                  0x9a29
#define STATUS_STRIP_X                     0x130
#define STATUS_STRIP_Y                     0xb0
#define STATUS_ICONS                       0xa4f6
#define STATUS_ICON_BYTES                  0x30
#define STATUS_ICON_DIMS                   0x801
#define STATUS_ICON_COLOURS                0x29
#define SONG_NONE                          0xff
#define ASCII_ZERO                         0x30
#define NUM_DIGIT_PRINTED                  0x8000  /* width counter flag: a digit was printed */
#define NUM_WIDTH_FLAG                     0x4000
#define NUM_WIDTH_MASK                     0x7fff
#define NUM_VALUE_MASK                     0x3f  /* high byte of the 30 bit number */
#define POWERS_FIRST                       0x6df8  /* powers_of_ten[0] */
#define BIT_REVERSE_TABLE                  0x6bcd  /* offset in the code segment */
#define GLYPH_DIMS                         0x801
#define MSG_CODES_FIRST                    0xf8
#define NODE_LISTS                         0x10
#define EFFECT_RUNE_WORDS                  6
#define PTR_FREE                           0xffff
#define CGA_POINTER_ROWS                   0x60
#define CGA_TABLE_WORDS                    0x200
#define TANDY_POINTER_WORDS                0xa0
#define TANDY_POINTER_ODD_OFFSET           0x100
#define CORNER_WALL_TOP                    0xa0a6
#define CORNER_WALL_BOTTOM                 0xa1ae
#define CORNER_BOTTOM_OFFSET               0x17e8  /* row 153 */
#define WALL_TILE_ROWS                     0x16
#define WALL_ROW_STEP                      0x280  /* 16 rows */
#define WALL_SCROLL_SOURCE                 0x142  /* row 8, x 16 */
#define MIRROR_LAST_ROW                    0xa8
#define RIGHT_EDGE_WORD                    0x26
#define WALLPAPER_TILE                     0x9926
#define WALLPAPER_ROWS                     6
#define WALLPAPER_COLUMNS                  0xa
#define WALLPAPER_START                    0xc8  /* row 5 */
#define WALLPAPER_LAST_ROW_OFFSET          0x4d8  /* 31 rows x 40 bytes */
#define WALLPAPER_ROW_STEP                 0x500  /* 32 rows */
#define WALLPAPER_TILE_ROWS                0x20
#define ITEM_ICON_IMAGES                   0xb40c
#define ITEM_ICON_Y_ADJUST                 0x97ec
#define ITEM_ICON_OFFSETS                  0x97b6
#define ITEM_ICON_ENDS                     0x97b8  /* item_icon_offsets+2 */
#define ITEM_ICON_ROW_BYTES                0xc
#define SPRITE32_DIMS                      0x2002
#define DRAW_UPWARD                        0xff
#define PRESENT_ROWS_CLEAR                 0x3f  /* present_flags without the two row bits */
#define ROOM_SECOND_ROW_CELL               0x14  /* cell x=0, y=2: first exit position on the west edge */
#define ROOM_ROW9_OFFSET                   0x5a  /* first cell of row 9 */
#define RESERVE_WAITING_BYTE               0x80  /* high byte of monster_reserve while the reserve is not released */
#define TRIGGER_CELL_MARK                  0xff  /* trigger_cell_map: a script trigger lies on this cell */
#define FURNITURE_KEEP_MASK                0x60  /* one quarter of the pieces is dropped */
#define FURNITURE_TYPE_MASK                0xf  /* 16 random types per dungeon */
#define FRAME_TWO_CELLS                    0x10  /* ObjectFrame.flags: the piece covers a second cell */
#define TRANSFORM_ROW_MASK                 0x1c  /* three transform bits x 4 sides */
#define EXIT_INDEX_MASK                    0x7f
#define SCENERY_TRIES_MASK                 0x1f
#define SCENERY_TRIES_MIN                  7
#define SCENERY_LAST                       0xd  /* at most 14 pieces */
#define COUNT_NONE                         0xffff  /* fixture_count and door_count hold the number-1 */
#define CORRIDOR_FURNITURE_MASK            0x30  /* both bits 0: no furniture */
#define CORRIDOR_FURNITURE_CELL            0x33  /* packed cell 3,3 */
#define CORRIDOR_CENTRE_LAST               0xf  /* 16 centre cells */
#define CORRIDOR_ARM_CELLS                 8
#define PACKED_COLUMN_STEP                 0x10  /* next column in a packed cell */
#define EXIT_BIT_FIRST                     0x80  /* exit mask: first of the six positions of a side */
#define EXIT_BIT_SECOND                    0x40
#define EXIT_BIT_FIFTH                     8
#define EXIT_BIT_LAST                      4
#define TIMER_MASK                         0x7f
#define PATH_STEPS_NONE                    0xff
#define MASCOT_ROW_SKIP                    0x22  /* row minus 6 bytes */
#define MASCOT_IDLE_COUNT_MASK             0xf  /* 16 idle sequences */
#define MASCOT_NO_SEQUENCE                 0xffff
#define MASCOT_LAST_PART                   3
#define HUD_LAST_FRAME_TILE                7  /* tiles 0-7 form the frame */
#define QUICK_TILE_LAST                    3
#define QUICK_TILE_LAST_INDEX              4  /* word index of the third tile */
#define RALLY_ICON_Y                       0x80
#define HEALTH_COLUMN_LAST_INDEX           6  /* word index of the fourth column */
#define HERO_INDEX_LAST                    3
#define QUICK_FIELD_NONE                   0xffff
#define ACTION_SLABS_LAST                  7
#define ACTION_TEXTS_LAST                  4  /* PUSH TAKE LOOK OPEN SHUT */
#define ACTION_TEXT_X                      3
#define ACT_CLASS_BYTE                     0x20  /* ACT_CLASS in the low byte of action_mode */
#define STATUS_STRIP_WIDTH                 0x10
#define STATUS_ICON_ROWS                   8
#define ASCII_BEFORE_ZERO                  0x2f
#define ASCII_LETTER_GAP                   7  /* from the character after 9 to A */
#define HEX_FIRST_LETTER                   0xa
#define DIGIT_PRINTED                      0xff
#define MSG_END                            0xff
#define MSG_NUMBER                         0xf8  /* print_message: 16 bit number follows */
#define MSG_ITEM_WORD                      0xf9  /* print_message: item word follows */
#define MSG_GLUE_CHAR                      0xfa  /* print_message: character joined to the word before */
#define MSG_BACK                           0xfb  /* print_message: one position back */
#define MSG_WIDTH_MASK                     0x3f  /* removes the flags of print_long_number */
#define BIG_CHAR_WIDTH                     8
#define PIXELS3_BYTES                      6
#define CORNER_TOP_LAST_TILE               4
#define CORNER_BOTTOM_LAST_TILE            3
#define HALF_ROW_WORDS                     0xa
#define WALL_SCROLL_SKIP                   0x3e6c  /* to the same row two planes on */
#define WALL_SCROLL_ROWS                   0xa0
#define ADJOINING_TEMPLATE_TABLE           0x94e  /* offset of random_room_door_locks */
#define MSG_ROWS_BEFORE_SCROLL             0x1a  /* pending rows above this value still lie outside the panel */
#define PORTRAIT_X_TABLE                   0xf000  /* portrait x per hero, 4 bytes in segment 4a56 */
#define PORTRAIT_Y_TABLE                   0xf004  /* portrait y per hero, 4 bytes in segment 4a56 */
#define SCREEN_TWO_ROWS                    0x50
#define SEG_MIXING_GFX                     SEGMENT_OF(object_frames)  /* PACS\SPELBITS.PAC while the mixing screen is open, else object graphics */
#define PROGRAM_SLOTS                      0x10  /* missile or continuous spell programs at a time */
#define PROGRAM_SLOT_LAST                  0xf
#define PROGRAM_SLOT_FLAG                  0x80  /* in a rune list after Missile or Continuous: 80h+slot of a program stored before */
#define PROGRAM_SLOT_MASK                  0x7f
#define SPELL_LIST_MAX                     0x30  /* entries of missile_list, effect_flashes and continuous_spell_list */
#define SPELL_LIST_LAST                    0x2f
#define LIST_SLOT_MASK                     0xf  /* program slot in the high byte of a list entry */
#define NODE_BYTES                         0x10
#define NODE_WORDS                         8
#define SPELL_RUNES_LAST                   0xf  /* 16 runes */
#define SPELL_RUNES_MAX                    0x10
#define PROGRAM_RUNES_LAST                 0xe  /* 15 runes behind the counter byte */
#define PROGRAM_UNUSED                     0xff  /* refs_minus_1 of a program without list entry */
#define NODE_NONE                          0xffff  /* no node: free slot of the program tables and prepared_spells */
#define NO_TARGET                          0xffff
#define DIRECTIONS                         8
#define DIRECTION_LAST                     7
#define DIRECTION_MASK                     7
#define DIRECTION_OPPOSITE                 2  /* XOR turns a direction around */
#define DIRECTION_FIRST_DIAGONAL           4
#define SURROUND_POWER_LIMIT               0x100  /* power x3 is capped at 255 */
#define POWER_MAX                          0xff
#define ROOM_WIDTH                         0xa  /* cells per side */
#define ROOM_LAST_ROW                      9
#define ACTOR_HERO_MASK                    3
#define ACTOR_NOBODY                       0xff
#define CASTER_ITEM_FLAG                   0x80  /* spell_caster: spell came from an item */
#define CASTER_MASK                        0x7f
#define CASTER_MONSTER                     0xff
#define TILE_SPELL_RUNE                    0xb0  /* floor tile that reacts to rune tile-b0h */
#define FLASH_KIND_MASK                    0xf
#define FLASH_KIND_FULL_HEAL               0xd  /* flash of the healing item power */
#define SFX_EFFECT_FLASH_MASK              3  /* random sound 1-3 */
#define SFX_FLASH_8FRAME_1                 1  /* SoundEffect: flash of 8 frames, random choice of three */
#define SFX_FLASH_8FRAME_2                 2
#define SFX_FLASH_8FRAME_3                 3  /* also for the random value 0 */
#define SFX_UNLOCK_BIAS                    4  /* SoundEffect 6-8: + door picture 2-4 (do_shut 3858) */
#define SFX_UNLOCK_DOOR_2                  6
#define SFX_UNLOCK_DOOR_3                  7
#define SFX_UNLOCK_DOOR_4                  8
#define SFX_MOVE_DOOR_2                    0xc  /* SFX_DOOR_BIAS + door picture 2-4 */
#define SFX_MOVE_DOOR_3                    0xd  /* same number as SFX_CONTAINER */
#define SFX_MOVE_DOOR_4                    0xe
#define FLASH_FRAME_MASK                   0xf
#define SKILL_FIRST_STEP                   5  /* uses for the first skill bonus; doubles per step */
#define SKILL_BONUS_STEP                   5
#define SKILL_COUNTER_MAX                  0xff
#define SPELL_EFFECTS                      0xc
#define RESIST_CONSTITUTION                0xc  /* each point above it takes one off the spell power */
#define DAMAGE_POWER_MINUS                 8
#define MONSTER_LETHAL_IMMUNE              0x80  /* MonsterStats.type_flags: not reduced lethal damage, can be paralysed and disrupted */
#define DELAY_FROZEN                       0xff  /* action_delay: waits for a spell target, or not in the room */
#define DELAY_PARALYZE_MAX                 0xfe
#define DELAY_PARALYZE_LIMIT               0xff
#define FLAGS_DISPELL_KEEP                 0xc2  /* ACTOR_TURNED_BACK, ACTOR_AIMING_SPELL, ACTOR_REGENERATION */
#define FLAGS_NOT_AIMING                   0xbf
#define FLAGS_NOT_REGENERATION             0xfd
#define ACTIONS_NOT_CLASS                  0xdf  /* mask for the low byte of ActorOrder: clears ACT_CLASS */
#define DS_WINDOW_PALETTE                  0xbf36  /* offset of window_palette, used while DS is another segment (set_colour_map loads DS itself) */
#define DS_MIXING_PANEL_COLOUR_MAP         0xbf3c  /* offset of mixing_panel_colour_map */
#define DS_COLOUR_MAPS                     0xbc96  /* offset of colour_maps[0] */
#define DS_BIT_MASKS_WORD                  0x6e20  /* offset of bit_masks_word */
#define FLAGS_RAGE                         0x21  /* ACTOR_BERSERK and ACTOR_HASTE */
#define PATH_NONE                          0xff
#define PREY_NONE                          0x80
#define CONTROLLER_NONE                    0xff
#define ATTACK_IDLE                        0xff
#define FRAME_PARALYZED                    2  /* idle frame bit set on a paralysed figure */
#define DISRUPT_BASE_DAMAGE                0x3e8  /* makes Disrupt a certain kill */
#define CHEAT_INVULNERABLE                 0x80  /* HeroRecord.misc_flags */
#define MAGIC_WEAPON_FIRST                 0x59  /* item of hero 0 made by Make Weapon (Mystic Axe) */
#define DOOR_LOCKED_FIRST                  0x4c
#define DOOR_LOCK_BIAS                     0x4a  /* gfx of a locked door minus the plain door */
#define DOOR_FIRST_TYPE                    2  /* animated door types start here */
#define DOOR_GFX_MASK                      0x7f
#define DOOR_PHASE_MASK                    0xf
#define DOOR_PHASE_OPEN                    8
#define CORPSES                            4
#define OCC_HERO_FIRST                     0xf0
#define OCC_FIXTURE_BIAS                   0x80
#define OCC_FIXTURES                       0x10
#define FRAME_STOPS_MISSILE                0x80  /* ObjectFrame.flags */
#define REAGENT_STOCK                      0x204  /* reagent_stock */
#define REAGENT_STOCK_LAST                 0xe  /* byte offset of reagent 0 */
#define REAGENT_LAST                       7  /* XOR 7 turns a reagent into its stock index */
#define REAGENTS                           8
#define BOWL_MAX                           3  /* reagents in the bowl */
#define AIM_POSE_FIRST                     0x14  /* sprite frame: aiming pose, + 5*facing */
#define CAST_POSE_FIRST                    0x15  /* sprite frame: casting pose, + 5*facing (+1 for diagonal directions) */
#define ITEM_TYPE_MASK                     0x30  /* ItemType.flags */
#define ITEM_TYPE_SPELL                    0x20
#define ITEM_POWER_BITS                    0x30  /* spell power bonus after flags >> 2 */
#define ITEM_PARAM_NUMBER                  0x1f  /* ItemType.param: spell or power number */
#define ITEM_CHARGES_MASK                  0xe0  /* ItemType.param: charges */
#define ITEM_ONE_CHARGE                    0x20
#define ITEM_TWO_CHARGES                   0x40
#define ITEM_WEAR_CHANCE                   0x33  /* of 256 */
#define EQUIPMENT_SLOT_NONE                0xff
#define LUCK_PLUS_1                        0x101  /* luck and luck_max together */
#define LUCK_PLUS_3                        0x303
#define MISSILE_HALF_STEP                  0x80  /* MissileEntry.motion */
#define MISSILE_DIRECTION_BITS             0x70
#define MISSILE_CELL_LAST                  9  /* missiles stop on the outer ring of cells */
#define CONTINUOUS_PERIOD_MASK             0x1f  /* every program fires once in 32 frames */
#define CONTINUOUS_LAST_OFFSET             0x1e
#define SLOPE_MASK_START                   0xff
#define TABLE_HORIZONTAL                   4  /* direction_nibble_table group: x distance is larger */
#define TABLE_DIAGONAL                     8  /* direction_nibble_table group: diagonal */
#define OBJECT_ANIM_MASK                   0xf
#define OBJECT_CYCLE_FRAMES                0x1f0  /* object_cycle_frames, 8 per animation */
#define CYCLE_FRAME_MASK                   7
#define OBJECT_IMAGE_DIMS                  0x248  /* object_image_dims */
#define OBJECT_IMAGE_Y                     0x24a  /* object_image_dims: offset upwards x4, big endian */
#define OBJECT_IMAGE_OFFSETS               0x444  /* object_image_offsets */
#define OBJECT_IMAGE_DATA                  0x542  /* object_image_data */
#define DIMS_MINUS_1_FIX                   0x101  /* adds 1 to words and rows */
#define IMAGE_NONE                         0xff
#define OBJ_CODE_FLASH                     0x10  /* draw_display_object codes */
#define OBJ_CODE_CONTINUOUS                0x40
#define OBJ_CODE_MISSILE                   0x50
#define OBJ_CODE_FIXTURE                   0x80
#define OBJ_CODE_ACTOR                     0xf0
#define FULL_CELL_WORDS                    2  /* an image of this width fills the 32-pixel cell */
#define FLOOR_MASK                         0x1adc  /* floor_diamond_mask */
#define FLOOR_SHAPES                       0x1b1c  /* floor_shapes, c0h bytes each */
#define FLOOR_CELL_ROWS                    0x10
#define TILE_PROPERTIES                    0x799c  /* tile_property_table */
#define TILE_FIXED_COLOUR_MASK             0x7f
#define TILE_GROUP_WALL                    0xc0  /* first tile of floor colour group 2 */
#define TILE_GROUP_3                       0xe5
#define TILE_GROUP_1                       0xf2
#define FLOOR_COLOUR_GROUPS                3  /* floor_colour_groups */
#define PALETTE_COLOURS                    0x10
#define PALETTE_BLOCK                      8  /* VGA mode 0Dh uses DAC 0-7 and 10h-17h */
#define PALETTE_HIGH_DAC                   0x10
#define INT10_PALETTE                      0x10
#define INT10_ALL_EGA_REGISTERS            2
#define GAME_PALETTE_DAC                   0x817e  /* palette_dac */
#define GAME_PALETTE_DAC_HIGH              0x8196  /* vga_palette_high */
#define GAME_PALETTE_EGA                   0x81ae  /* palette_ega */
#define MIX_PALETTE_DAC                    0x85ea  /* mixing_palette_vga */
#define MIX_PALETTE_DAC_HIGH               0x8602  /* mixing_palette_vga colours 8-15 */
#define MIX_PALETTE_EGA                    0x861a  /* mixing_palette_ega */
#define PIXEL_LEFTMOST                     0x80
#define BYTE_ALL_PIXELS                    0xff
#define GRAMMAR_MISSILE_COUNT              3  /* missile_back_direction while mixing: Missile runes so far */
#define GRAMMAR_MISSILE_LIMIT              2
#define GRAMMAR_MISSILE_FROM_SURROUND      0x20  /* a Missile was mixed after a Surround: no more Continuous */
#define GRAMMAR_CONTINUOUS_USED            0x40  /* Continuous mixed since the last Forward, Surround or Missile */
#define GRAMMAR_STEP_USED                  0x80  /* Forward or Surround mixed since the last Missile */
#define GRAMMAR_STEP_BITS                  0xc0  /* XOR: sets STEP_USED and clears CONTINUOUS_USED */
#define GRAMMAR_MISSILE_KEEP               0x3f
#define MIX_NO_SELECTION                   0x10  /* mix_selected_rune */
#define MIX_ANIM_BASE_RUNE                 0  /* mix_anim_id */
#define MIX_ANIM_EFFECT_RUNE               1
#define MIX_ANIM_STORED                    2
#define MIX_ANIM_RESET                     3
#define MIX_ANIM_FAILED                    4
#define MIX_ANIM_IDLE                      0xff
#define MIX_CREATURE_OFFSET                0xcd0  /* x 0, row 82: small animated creature */
#define MIX_CREATURE_ROWS                  0xb
#define MIX_CREATURE_WORDS                 2
#define MIX_CREATURE_PLANE_STEP            0x1f3c  /* next plane after 4 bytes */
#define MIX_CREATURE_ROW_BACK              0x5d9c  /* back to plane 0, one row down */
#define MIX_CREATURE_CHANCE_MASK           0x1f  /* 1 of 32 frames starts a script */
#define MIX_CREATURE_SCRIPT_MASK           7
#define ANIM_NONE                          0xffff
#define IDLE_FRAME_OFFSETS_BASE1           0x8342  /* idle_frame_offsets - 2, frames count from 1 */
#define IDLE_FRAME_HEIGHTS_BASE1           0x8349  /* idle_frame_heights - 1 */
#define MIX_FOREGROUND_OFFSET              0x107c  /* x 160, row 105 */
#define MIX_FOREGROUND_ROWS                0x10
#define MIX_FOREGROUND_WORDS               4
#define MIX_FOREGROUND_ROW_SKIP            0x20
#define POSE_BODY_MASK                     0x30
#define POSE_BODY_2                        0x20
#define POSE_ARM_MASK                      0xf
#define POSE_GROUP_PARTS                   4
#define FLASK_LIFTED                       0x10  /* extra rows */
#define FLASK_FRAME_MASK                   3
#define FLASK_WORDS                        2
#define MIX_REAGENT_ICONS                  0x2d90  /* 8 icons 32x24, 4 planes */
#define MIX_REAGENT_ICON_BYTES             0x180
#define MIX_REAGENT_ICON_DIMS              0x1802  /* rows, words */
#define MIX_RUNE_BUTTON                    0x3990  /* rune button 16x16, 3 planes */
#define MIX_RUNE_BUTTON_DIMS               0x1001
#define MIX_RUNE_GLYPHS                    0x39f0  /* 16 glyphs 16x14, 3 planes */
#define MIX_RUNE_GLYPH_BYTES               0x54
#define MIX_RUNE_GLYPH_DIMS                0xe01
#define MIX_RUNE_GLYPH_CHART_DIMS          0xd01  /* last row not drawn in the chart */
#define MIX_PANEL_PIECE                    0x3f30  /* 16x14 piece behind the glyphs */
#define MIX_LARGE_RUNES                    0x3f84  /* 16 glyphs 32x32, 3 planes */
#define MIX_LARGE_RUNE_DIMS                0x2002
#define MIX_BACKGROUND                     0x5784  /* packed background picture */
#define MIX_BOWL_X                         0xe0  /* last reagent dropped */
#define MIX_BOWL_Y                         0x30
#define MIX_BOWL_STEP_X                    0x18
#define MIX_BOWL_STEP_Y                    0x10
#define MIX_REAGENT_ROW_X                  0x10
#define MIX_REAGENT_ROW_Y                  0x90
#define MIX_REAGENT_SPACING                0x20
#define MIX_REAGENT_SPACING_MASK           0x1f
#define MIX_REAGENT_WIDTH                  0x18
#define MIX_STOCK_TEXT                     0x1a42  /* text row 21, column 2 */
#define MIX_STOCK_TEXT_STEP                4
#define MIX_RUNES_Y                        0x20  /* effect runes 4-15 */
#define MIX_RUNES_COLUMN_BITS              0x30
#define MIX_SHAPE_RUNES_Y                  8
#define MIX_SHAPE_RUNES                    4  /* runes 0-3 have their own row */
#define MIX_PANEL_X_HIGH                   1  /* high byte of x: the rune buttons start at x 256 */
#define MIX_PANEL_PIECE_X                  0x130
#define MIX_STATUS_Y                       0xb9
#define MIX_STATUS_SPACING                 0x10
#define MIX_STATUS_TEXT                    0x1cc0  /* text row 23 */
#define MIX_REAGENT_TEXT                   0x1e00  /* text row 24 */
#define MIX_LARGE_RUNE_X                   0x58
#define MIX_LARGE_RUNE_Y                   0x20
#define MIX_SPELL_NUMBER_TEXT              0x10f1  /* pixel row 108, column 17 */
#define MIX_REGIONS_TIMES_2                0x18
#define WORD_FIRST_REAGENT                 0x10  /* word_list */
#define WORD_FIRST_HERO                    0x18  /* word_list, 2 per hero */
#define CHAR_COMMA                         0x2c
#define CHAR_PERIOD                        0x2e
#define CHAR_X                             0x78
#define CHAR_1                             0x31
#define FRAME_TICKS_DUNGEON                6  /* tick_countdown per frame */
#define FRAME_TICKS_TOWN                   8
#define PRESENT_ALL                        0xc0  /* both parts of present_flags */
#define SPELL_SLOTS                        0xa  /* prepared spells */
#define SPELL_SLOT_LAST                    9
#define SPELL_SLOT_NONE                    0xff
#define CASTINGS_MAX                       0x63
#define CHARGES_OFFSET                     0x14  /* prepared_spell_charges behind prepared_spells */
#define PREPARED_SPELLS                    0x4814
#define PREPARED_CHARGES                   0x4828
#define CHART_WIDTH                        0x140
#define CHART_HEIGHT                       0xc0
#define CHART_ROWS_LAST                    8
#define CHART_ROW_PIXELS                   0x18
#define CHART_COLUMN_2                     0x80
#define CHART_RIGHT                        0x13f
#define CHART_LINE_COLOUR                  9
#define CHART_REAGENT_SPACING              0x18
#define SPELL_LIST_ROWS_Y                  0x38
#define SPELL_LIST_X                       0x30
#define SPELL_LIST_Y                       0x20
#define SPELL_LIST_WIDTH                   0xd0
#define SPELL_LIST_HEIGHT                  0x69
#define SPELL_LIST_TEXT                    0x8c9  /* text row 7, column 9 */
#define SPELL_LIST_NUMBERS                 0x8c7  /* text row 7, column 7 */
#define SPELL_LIST_REGIONS_X2              8
#define SPELL_LIST_REGION_ROWS             1
#define SPELL_LIST_BUTTONS_X               0xec
#define SPELL_LIST_BUTTONS_Y               0x3f
#define SPELL_LIST_BUTTONS_STEP            0x16
#define SPELL_LIST_BUTTONS_LAST            2
#define SPELL_LIST_BUTTON_BACK             0x11
#define SPELL_LIST_COLOUR_PAPER            0xf
#define ITEM_ICON_SPRITES                  0x84ae  /* item_icon_sprites, 16x15, 3 planes */
#define ITEM_ICON_SPRITE_BYTES             0x5a
#define ITEM_ICON_SPRITE_DIMS              0xf01
#define MIX_WARNING_X                      0x4e
#define MIX_WARNING_Y                      0x50
#define MIX_WARNING_WIDTH                  0x90
#define MIX_WARNING_HEIGHT                 0x11
#define RECIPE_RUNES_X                     0x10
#define RECIPE_RUNES_WIDTH                 0x90
#define RECIPE_RUNES_HEIGHT                0x29
#define RECIPE_RUNES_TEXT                  0x784  /* text row 6, column 4 */
#define RECIPE_COLUMNS                     0x18
#define RECIPE_LINE_PIXELS                 8
#define RECIPE_REAGENTS_X                  0x90
#define RECIPE_REAGENTS_Y                  0x50
#define RECIPE_REAGENTS_WIDTH              0x88
#define RECIPE_REAGENTS_HEIGHT             0x21
#define TOWN_REGION_LAST                   0xc
#define MENU_BUY_LIST                      2  /* high byte of menu_state in the shops */
#define GUILD_RECLOTHE_PAGE                2  /* high byte of menu_state in the Guild */
#define SHOP_LIST_X                        0xb8
#define SHOP_LIST_WIDTH                    0x70
#define SHOP_LIST_Y                        0x38
#define SHOP_LIST_HEIGHT                   0x28
#define SHOP_LINES_PER_PAGE                5
#define GOLD_REMAINDER_MASK                3
#define HERO_RECORD_BYTES                  0x80
#define HEROES                             4
#define STUB_CALL_COLOUR_2                 0x79  /* patches the CALL at 7467: distance to the first colour stub 74e3 */
#define STUB_CALL_COLOUR_3                 0x70  /* same for the CALL at 7470 */
#define STUB_CALL_COLOUR_4                 0x5b  /* same for the CALL at 7485 */
#define STUB_CALL_COLOUR_5                 0x4d  /* same for the CALL at 7493 */
#define STUB_CALL_COLOUR_6                 0x3f  /* same for the CALL at 74a1 */
#define STUB_CALL_COLOUR_7                 0x33  /* same for the CALL at 74ad */
#define VIDEO_EGA_FIRST                    4  /* VideoType: 4-6 use the 16 EGA palette registers */
#define ITEM_TYPES_FLAGS                   0x61c4  /* item_types[0].flags */
#define ITEM_TYPES_PARAM                   0x61c5  /* item_types[0].param */
#define INVENTORY_SLOTS                    0x10
#define DIRECTION_NONE                     0xff
#define INK_TEXT                           6
#define INK_NUMBER                         9
#define INK_RUNE_NAME                      0xb
#define INK_TITLE                          0xc
#define INK_HIGHLIGHT                      0xd
#define RUNE_LAST                          0xf
#define BUTTON_NONE                        0xffff
#define RECIPE_RUNES_Y                     0x10
#define DS_VISIBLE_SLOTS                   0x276  /* offset of visible_inventory_slots */
#define DS_SITE_SHOPS                      0x2ab  /* offset of site_shops */
#define DS_SITE_SHOPS_3                    0x2ad  /* offset of site_shops, shops 3 and 4 */
#define DS_SITE_SHOPS_MINUS_1              0x2aa  /* offset of site_shops minus 1: options count from 1 */
#define DS_SITE_AID_REQUESTED              0x30b  /* offset of site_aid_requested */
#define DS_SITE_REAGENTS                   0x31e  /* offset of site_reagent_stock */
#define DS_SITE_NODE                       0x330  /* offset of site_node */
#define DS_SITE_GARRISON                   0x348  /* offset of site_garrison */
#define DS_PARTY_MOB                       0x378  /* offset of party_mob */
#define DS_PARTY_MOB_Y                     0x37a  /* offset of party_mob.y */
#define DS_PATROL_MOBS                     0x390  /* offset of patrol_mobs */
#define DS_ARMY_MOBS                       0x450  /* offset of army_mobs */
#define DS_ITEM_COLOUR_MAP                 0x61c1  /* offset of item_types[0].colour_map */
#define DS_ITEM_WORD1                      0x61c2  /* offset of item_types[0].name_word1 */
#define DS_ITEM_WORD2                      0x61c3  /* offset of item_types[0].name_word2 */
#define DS_ITEM_FLAGS                      0x61c4  /* offset of item_types[0].flags */
#define DS_ITEM_PARAM                      0x61c5  /* offset of item_types[0].param */
#define DS_LEVEL_VISITED                   0x2396  /* offset of level_room_bitmaps + 20h: the visited rooms of a level */
#define MOB_STRENGTH_FIELD                 0xd  /* offset of MapMob.strength */
#define QUEST_STAGE_BYTE_LAST              0xe  /* shop_price_caps has 15 entries */
#define MENU_TOP                           0xffff  /* menu_state: first page of the scene */
#define MENU_MESSAGE                       0x10  /* menu_state: a message is shown, any command returns to the first page */
#define MENU_TAVERN_DRINK                  0x100  /* menu_state: a drink is offered */
#define MENU_TAVERN_SONGS                  0x200  /* menu_state: page 0 of the songs */
#define MENU_TAVERN_DONE                   0x300  /* menu_state: the tavern only waits for a command */
#define MENU_SHOP_LIST                     0x200  /* menu_state: page 0 of the goods */
#define MENU_GUILD_RECLOTHE                0x200  /* menu_state: clothes page */
#define MENU_PAGE_HAS_NO_NEXT              0x80  /* low byte of menu_state on the last page of runes */
#define MENU_LINES                         5  /* lines per page */
#define RUNES_X2                           0x20  /* 16 runes, word offsets */
#define ALL_KNOWN                          0xffff  /* runes_known */
#define ALL_SONGS                          0xff  /* songs_known */
#define MENU_TITLE_COLOUR                  0xc
#define MENU_TEXT_COLOUR                   0xa
#define MENU_WARNING_COLOUR                6
#define MENU_PANEL_COLUMN                  0x17  /* first text column of the menu panel */
#define MENU_PANEL_COLUMNS                 0xe  /* text columns of the menu panel */
#define MENU_WINDOW_X                      0xb0
#define MENU_WINDOW_Y                      0x11
#define MENU_WINDOW_WIDTH                  0x70
#define MENU_WINDOW_HEIGHT                 0x57
#define MENU_TEXT_X                        0xb8
#define MENU_TEXT_Y                        0x20
#define MENU_TEXT_WIDTH                    0x70
#define MENU_TEXT_HEIGHT                   0x48
#define MENU_FIRST_ROW                     6  /* row before the first numbered line */
#define ASCII_A                            0x41
#define ASCII_Z_PLUS_1                     0x5b
#define CHAR_RETURN                        0xd  /* scancode_to_char value of Enter */
#define TEXT_TWO_ROWS                      0x280
#define ITEM_WORDS_WIDTH                   0xc  /* columns for an item name */
#define ITEM_WORDS_FIT                     0xd
#define OFFERED_HORSE_WORD                 0xb1  /* word 0b1h + SteedType */
#define SONG_STAT_WORD                     0x9f
#define SHOP_NAME_WORD                     0x55  /* word 55h + SceneByte */
#define RUNE_ITEM_WORD                     0x63  /* item word 63h + rune: the glyph pairs of a scroll */
#define WORD_DASH                          0x66  /* the dash between site and state; not in word_list order of the enum */
#define KING_REWARD                        0x3e8
#define ANCIENT_REWARD                     0x7d0
#define HEALING_POTION_PRICE               0x4b
#define SONG_PRICE                         0x1f4
#define BARKEEP_PRICE                      0xa
#define TRAINING_PRICE_PER_LEVEL           0x1f4
#define TRAINING_HP_BASE                   0x20  /* constitution + 20h + 0..15 hit points per level */
#define REAGENT_LIMIT_PLUS_1               0x3e8
#define HP_LIMIT_PLUS_1                    0x3e8
#define HP_LIMIT                           0x3e7
#define LUCK_LIMIT                         0x10
#define GARRISON_LIMIT                     0x7f00
#define KEEP_GARRISON_RECLAIMED            0x64  /* men of a keep after a crystal was given */
#define RESERVE_ARMY_AVOIDED               0x8000  /* monster_reserve: the party hid from the army */
#define STOCK_TRIES                        0x33  /* draws for the stock of a shop */
#define ITEM_MIXING_BOWL_NO                0xb2  /* last item for sale */
#define COMMON_NAME_MAX                    0xb
#define REST_NAME_MAX                      0xe
#define HOME_NAME_MAX                      0xc
#define NAMES_TOTAL_MAX                    0x16  /* all three names together */
#define ANSWER_MAX                         0xe
#define RECLOTHE_Y                         0x46
#define RECLOTHE_FRAME_LEFT_X              0xc0
#define RECLOTHE_FRAME_RIGHT_X             0x100
#define RECLOTHE_FRAME_IMAGE               0x9448
#define RECLOTHE_HERO_X                    0xe0
#define RECLOTHE_HERO_SIZE                 0x1f
#define RECLOTHE_POSE                      0x300  /* sprite frame 8 */
#define HERO_CLOTHES_MAPS                  0x95f0  /* 8 colour maps per hero and picture set */
#define KING_GUARDS_FRAME                  0x2440  /* offset in the pictures of the scene */
#define SCENE_PICTURE_OFFSET               0x282  /* row 16, byte 2 of the back buffer */
#define MELODY_LINE_2                      0x5646
#define TOWN_ITEMS_Y                       0xb0
#define TOWN_ITEMS_WIDTH                   0x101
#define TOWN_BAR_HEIGHT                    0x11
#define TOWN_ITEMS_FRAME_Y                 0xaf
#define TOWN_ITEMS_FRAME_WIDTH             0x103
#define TOWN_BAR_FRAME_HEIGHT              0x13
#define TOWN_NAME_X                        0x20
#define TOWN_NAME_Y                        0x98
#define TOWN_NAME_WIDTH                    0xa0
#define TOWN_NAME_FRAME_X                  0x1f
#define TOWN_NAME_FRAME_Y                  0x97
#define TOWN_NAME_FRAME_WIDTH              0xa3
#define TOWN_ITEMS_SHOWN                   8
#define TOWN_ITEM_ICONS_Y                  0xb1
#define TOWN_ITEM_SPACING                  0x10
#define TOWN_PORTRAITS_X                   0xc8
#define TOWN_PORTRAIT_Y                    0x98
#define TOWN_PORTRAIT_BYTES                0x110
#define TOWN_PORTRAIT_IMAGES               0x9ad8
#define TOWN_PORTRAIT_SPACING              0x18
#define TOWN_SLOT_ROW2_Y                   0xad
#define TOWN_SLOTS_LAST                    0x15
#define TOWN_BUTTONS_X                     0x109
#define COMMAND_ICON_COLOURS               0x19
#define TOWN_COMMANDS_X                    0x110
#define TOWN_COMMANDS_Y                    0x98
#define HERO_NAME_WIDTH_LAST               0x10
#define EQUIPPED_NAME_WIDTH_LAST           0x14
#define EQUIPPED_NAME_TEXT                 0x15b8  /* row 139, byte 0: text position */
#define SCENE_BORDER_COLOURS               0x9598  /* colour maps, 6 bytes each; the bytes at +36h/+37h select one per scene */
#define SCENE_COLOUR_OUTER                 0x36
#define SCENE_COLOUR_INNER                 0x37
#define SCENE_BORDER_OUTER                 0x9088
#define SCENE_BORDER_INNER                 0x9268
#define SCENE_RIGHT_X                      0x130
#define SCENE_BOTTOM_Y                     0x70
#define SCENE_BORDER_STEP                  0x20
#define SCENE_BORDER_EDGE_H                0x60
#define SCENE_BORDER_EDGE_V_STEP           0xc0
#define SCENE_RIGHT_IMAGE                  0x99d8  /* 16x32 picture at the right border, row 30h */
#define SCENE_RIGHT_IMAGE_Y                0x30
#define ANIMATION_MASK                     0x1f
#define ANIMATION_END                      0xff  /* script byte: the animation is over */
#define SCENE_MASK                         0xf
#define SCENE_SLOT_BYTES                   0x2ee0  /* each scene has 12000 bytes in save_block_segment */
#define SCENE_SLOTS_AFTER_SITE             4
#define PARTY_START_X                      0x99
#define PARTY_START_Y                      0x55
#define MOB_COUNT                          0x11  /* party, 8 patrols, 8 armies */
#define MOBS_WITHOUT_PARTY                 0x10
#define MOB_BYTES                          0x18
#define ARMY_COUNT                         8
#define MOB_ROUTE_MAX                      0xf  /* steps */
#define MOB_STRENGTH_MAX                   0x7f
#define SITE_LAST_GARRISON                 0x12  /* The King */
#define SITE_LAST_SPAWN                    0x11  /* armies start from sites 0-11h */
#define SITE_LAST                          0x17
#define SITES_WITH_GARRISON                0x12  /* sites 0-11h */
#define SITE_ROLL_MASK                     0x1f
#define SITES_ORDINARY                     0x12  /* sites 0-11h */
#define SITE_ROLL_LIMIT                    0x13
#define SITE_LAST_SPAWN_X2                 0x22
#define SITE_TYPE_KEEP                     6
#define SITE_TYPE_KEEP_X2                  0xc
#define SITE_TYPE_MASK                     0xf
#define SITE_TYPE_BALENHALM                0x47
#define SITE_TYPE_TREIHADWYL               0x27
#define SCENES_BLACKSMITH_TAVERN           0xa0d
#define SCENES_GUILD_ARTIFICER             0xe09
#define SCENES_TAVERN_APOTHECARY           0xb0d
#define GARRISON_ENEMY                     0x8000
#define GARRISON_MEN_MASK                  0x7fff
#define GARRISON_TARGET_LIMIT              0x80
#define GARRISON_TARGET_KEEP               0x32  /* a keep is filled up to 50 men only */
#define PATROL_EXTRA_MEN                   0xa
#define DISPATCH_FRAME_MASK                0x3f
#define SPAWN_FRAME_MASK                   0x1f
#define SIEGE_ROUND_FRAMES                 0x3f
#define TAKEOVER_FRAMES                    0x28
#define PATROL_ARRIVAL_FRAMES              0x19
#define PARTY_ARRIVAL_FRAMES               0x30  /* minus 8 per steed level */
#define MOB_ACCUMULATOR_MASK               0x1f
#define ENCOUNTER_DISTANCE                 3
#define BATTLE_ROOM_FIRST                  3
#define BATTLE_ENTRY_CELL                  4
#define MAP_LEVEL_CELLS                    0x100
#define LEVEL_BITMAP_WORDS                 0x10
#define TEMPLATE_EXIT_WORDS                0x20
#define PLACED_ROOMS_MAX                   0x40
#define MAP_NODE_NOT_ON_MAP                3  /* map y below 3: no node here */
#define OVERLAND_MAP_WORDS                 0xaf0  /* 140 rows of one plane */
#define OVERLAND_PLANE_REST                0x960  /* 60 rows of one plane */
#define OVERLAND_WINDOW_Y                  0x90
#define OVERLAND_WINDOW_WIDTH              0x130
#define OVERLAND_WINDOW_HEIGHT             0x31
#define OVERLAND_FRAME_TICKS               6
#define OVERLAND_MSG_TEXT                  0x1cc1  /* row 184, byte 1 */
#define OVERLAND_MSG_WORDS                 0x13
#define OVERLAND_MSG_WIDTH_LAST            0x25
#define OVERLAND_MSG_LINES                 3
#define OVERLAND_MSG_BOTTOM_Y              0xb8
#define OVERLAND_MSG_WIDTH                 0x130
#define OVERLAND_MSG_COLOUR                0xc
#define OVERLAND_MSG_PAPER                 0xe
#define MSG_FIRST_FRAMES                   0xfa
#define MSG_NEXT_FRAMES                    0x7d
#define DEFEAT_COUNTDOWN                   0x32  /* frames until the kingdom is lost */
#define GRID_CELLS                         0x100
#define GRID_WORDS                         0x80
#define WORK_ROADS                         0x4880  /* work buffer: 8 road direction bits per cell */
#define WORK_NODE_X                        0x4980  /* work buffer: big-endian map position per cell */
#define WORK_NODE_Y                        0x4982  /* work buffer: y + 3; below 3 = no node */
#define WORK_SUN                           0x4d80  /* work buffer: sun frames */
#define WORK_MOON                          0x6480  /* work buffer: moon frames */
#define WORK_PARTY_PICTURES                0x6a40
#define WORK_PATROL_PICTURES               0x6ab8
#define WORK_ARMY_PICTURES                 0x6c98
#define WORK_SITE_MARKERS                  0x7058
#define WORK_UNSHRINE_PICTURES             0x70b8
#define WORK_NO_ROAD                       0x7498  /* work buffer: ff = no road in the cell */
#define WORK_VISITED                       0x7598  /* work buffer: copy of the mask, then the direction back to the goal */
#define WORK_QUEUE_A                       0x7698
#define WORK_QUEUE_B                       0x7798
#define ROUTE_VISITED_BACK                 0x84  /* XOR: opposite direction + visited flag */
#define GRID_SIZE                          0x10
#define PACKED_HITMAP                      0x2f24  /* PACS\WORLD.PAC part: cell number per pixel */
#define PACKED_ROADS                       0x1adc  /* PACS\WORLD.PAC part: roads and node positions */
#define PACKED_OVERLAND_GFX                0x1e5c  /* PACS\WORLD.PAC part: sky, units, markers */
#define PACKED_MAP_PICTURE                 0x446c  /* PACS\WORLD.PAC part: map picture */
#define WORLD_COMMON_WORDS                 0x14c8
#define WORLD_PICTURE_BYTES                0x2c74  /* map picture for EGA, VGA, Tandy */
#define WORLD_PICTURE_BYTES_CGA            0x157e
#define OVERLAND_PALETTE_DAC               0x87ea
#define OVERLAND_PALETTE_DAC_HIGH          0x8802
#define MOB_PICTURE_BYTES                  0x78
#define MOB_PICTURE_DY                     0xe
#define SKY_FRAME_BYTES                    0x170
#define SKY_BAR_OFFSET                     0x2e
#define SKY_LEFT_COLUMNS                   0x18
#define SUNRISE_HOUR                       6
#define SUNSET_HOUR                        0x12
#define UNSHRINE_PICTURE_BYTES             0x68
#define MARKER_BYTES                       0x18
#define YEAR_BASE                          0x4b0  /* 1200 */
#define WEEKDAY_NAME_WORD                  0x67
#define GARRISON_LIGHTLY                   0x10
#define GARRISON_WELL                      0x20
#define GARRISON_HEAVILY                   0x40
#define HITMAP_TOP                         0x19
#define HITMAP_BOTTOM                      0x8d
#define HITMAP_ROW_BYTES                   0xa0  /* 4 planes of 40 bytes, interleaved by word */
#define HITMAP_BLOCK_MASK                  0xf8
#define MINUTES_PER_HOUR                   0x3c
#define HOURS_PER_DAY                      0x18
#define MONTHS_PER_YEAR                    0xc
#define EVIL_LEVEL_MAX                     0xc
#define EVIL_BASE_LIMIT                    0x27
#define EVIL_BASE_STEP                     5
#define UNSHRINE_FADING                    0xff07  /* unshrine_phase: picture 7, counting down */
#define UNSHRINE_HOUR                      7
#define OPEN_DELAY_LOOPS                   0x1000
#define PAC_CODES                          0x432  /* pair number -> code byte; tables in segment 1ca3 */
#define PAC_SECONDS                        0x532  /* pair number -> second byte */
#define PAC_FIRSTS                         0x632  /* pair number -> first byte */
#define PAC_LOOKUP                         0x732  /* byte -> 0 plain, 80h+n pair n, ff search */
#define PARTY_START_CELL_X                 7
#define PARTY_START_CELL_Y                 0xa
#define HERO_HP_FIELD                      0x22  /* offset of HeroRecord.hp */
#define HERO_HP_MAX_FIELD                  0x24  /* offset of HeroRecord.hp_max */
#define MAP_PALETTE_TABLE                  0xb84f  /* offset in the code segment of the 17 EGA palette registers for INT 10h AX=1002h */
#define DS_SCENE_COLOUR_MAP                0xaa30  /* offset of scene_colour_map in 34bf */
#define DS_OVERLAND_WINDOW_COLOURS         0xaa2c  /* offset of the colours of the overland window in 34bf */
#define SCENE_PICTURE_DIMS                 0x600a  /* rows, words: 160x96 animated picture of a scene */
#define SCENE_RIGHT_IMAGE_DIMS             0x2001  /* rows, words */
#define FRAME_CORNER_DIMS                  0x1001  /* rows, words: corner of the scene frame */
#define FRAME_EDGE_H_DIMS                  0x1002  /* rows, words: piece of the upper and lower edge */
#define FRAME_EDGE_V_DIMS                  0x2001  /* rows, words: piece of the left and right edge */
#define SKY_PART_DIMS                      0x1702  /* rows, words of a sun, moon or sky picture */
#define TOWN_PORTRAIT_DIMS                 0x1102  /* rows, words */
#define RECLOTHE_FRAME_DIMS                0x1c02  /* rows, words: one half of the frame around the hero */
#define MOB_PICTURE_DIMS                   0xf01  /* rows, words */
#define SCENE_HDR_PICTURES                 2  /* offset of SceneHeader.pictures in work_buffer_segment */
#define SCENE_HDR_START_CHANCE             4  /* offset of SceneHeader.start_chance */
#define SCENE_HDR_SCRIPTS                  6  /* offset of SceneHeader.script_offsets */
#define SCENE_HDR_FRAME_RECTS              8  /* offset of SceneHeader.frame_rects */
#define SCENE_HDR_EXCLUSIONS               0xa  /* offset of SceneHeader.exclusion_masks */
#define SCENE_HDR_INITIAL                  0xc  /* offset of SceneHeader.initial_animations */
#define ENEMY_MARKER_STEP                  0x30  /* the two markers of enemy-held sites follow the two friendly ones */
#define ANSWER_LAST                        0xd  /* last index of the typed answer */
#define SITES_TOTAL                        0x18  /* sites 0-17h */
#define SHOP_NAME_SCENE_OFFSET             0xf  /* name of a shop scene: word 46h + 0fh + scene */
#define TEMPLATE_OBJECTS                   0xe  /* RoomTemplate.objects */
#define NO_CREDIT_ROW                      0xa  /* text row of the No Credit line in the confirm pages */
#define ARMY_MOBS_FROM_PARTY               0xd8  /* army_mobs - party_mob */
#define TOWN_COMMAND_SPACING               0x18  /* distance of the four command icons */
#define HERO_ATTRIBUTE_BASE_FIELD          0x11  /* offset of HeroTrainingView.attributes[0].base */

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

/* ---- HeroClass: HeroRecord.class (not the hero slot order, see class_to_portrait) */
#define CLASS_BERSERKER                    0
#define CLASS_RUNEMASTER                   1
#define CLASS_TROUBADOUR                   2
#define CLASS_ASSASSIN                     3

/* ---- ActorFlags: Actor.flags of heroes; monsters use MonsterFlags */
#define ACTOR_NONE                         0
#define ACTOR_HASTE                        1  /* no action delay */
#define ACTOR_REGENERATION                 2  /* monsters: see MonsterFlags */
#define ACTOR_HIDDEN                       4
#define ACTOR_TELEPORT                     8  /* next move is a teleport */
#define ACTOR_ANTIMAGE                     0x10
#define ACTOR_BERSERK                      0x20
#define ACTOR_AIMING_SPELL                 0x40
#define ACTOR_TURNED_BACK                  0x80  /* monsters only */

/* ---- MonsterFlags: Monster.flags */
#define MONSTER_PLAIN                      0
#define MONSTER_HASTE                      1  /* no action delay */
#define MONSTER_CASTER                     2  /* casts spells */
#define MONSTER_PHANTOM                    4  /* blinks: teleports along its path at random */
#define MONSTER_TELEPORT                   8  /* next move is a teleport */
#define MONSTER_ANTIMAGE                   0x10
#define MONSTER_ERRATIC                    0x20  /* chases a random hero instead of the nearest */
#define MONSTER_ENTHRALLED                 0x40  /* fights other monsters for MonsterStats.controller */
#define MONSTER_FOLLOWER                   0x80  /* came along from the previous room (no loot, upgrades or new sprite) or already turned back once at a locked door */

/* ---- ActorAction: Actor.action; low nibble action, high nibble frame */
#define ACTION_WALKING                     0
#define ACTION_IDLE                        0xff

/* ---- ActionBits: HeroRecord.action_mode */
#define ACT_NONE                           0
#define ACT_PUSH                           1
#define ACT_TAKE                           2
#define ACT_LOOK                           4
#define ACT_OPEN                           8
#define ACT_SHUT                           0x10
#define ACT_CLASS                          0x20
#define ACT_USE_OFFHAND                    0x40
#define ACT_ATTACK                         0x80
#define ACT_USE_ITEM                       0x100
#define ACT_CALL_PARTY                     0x200

/* ---- Facing: Actor.facing */
#define FACE_NORTH                         0
#define FACE_EAST                          1
#define FACE_SOUTH                         2
#define FACE_WEST                          3

/* ---- SpellEffect: rune minus 4, index into spell_effect_handlers */
#define EFFECT_DAMAGE                      0
#define EFFECT_HEALING                     1
#define EFFECT_DISPELL                     2
#define EFFECT_SPEED                       3
#define EFFECT_PARALYZE                    4
#define EFFECT_ANTIMAGE                    5
#define EFFECT_THRALL                      6
#define EFFECT_MAKE_WEAPON                 7
#define EFFECT_TELEPORT                    8
#define EFFECT_REGENERATION                9
#define EFFECT_DISRUPT                     0xa
#define EFFECT_VIVIFY                      0xb

/* ---- Reagent: index into the reagent counters */
#define REAGENT_WING_OF_BAT                0
#define REAGENT_BRIMSTONE                  1
#define REAGENT_MANDRAKE                   2
#define REAGENT_CRYSTAL                    3
#define REAGENT_HEDJOG_VENOM               4
#define REAGENT_DRAGON_TOOTH               5
#define REAGENT_NIGHTSHADE                 6
#define REAGENT_PHOENIX_CLAW               7

/* ---- ItemFlags: ItemType.flags */
#define ITEMF_NONE                         0
#define ITEMF_NOT_BERSERKER                1
#define ITEMF_NOT_RUNEMASTER               2
#define ITEMF_NOT_TROUBADOUR               4
#define ITEMF_NOT_ASSASSIN                 8
#define ITEMF_TYPE_STAT                    0x10  /* stat bonus */
#define ITEMF_TYPE_SPELL                   0x20  /* casts a spell */
#define ITEMF_TYPE_SPECIAL                 0x30  /* special power */

/* ---- SteedType: party horses */
#define STEED_NONE                         0
#define STEED_NAG                          1
#define STEED_CHARGER                      2
#define STEED_DESTRIER                     3

/* ---- HeroIndex: Hero slot order in heroes[] */
#define HERO_BERSERKER                     0
#define HERO_TROUBADOUR                    1
#define HERO_ASSASSIN                      2
#define HERO_RUNEMASTER                    3

/* ---- RoomStateFlags: room_state_flags */
#define ROOM_BOSS_REQUESTED                8  /* set by trigger 14h; the next fixed room entered for the first time gets the boss, create_boss_encounter clears it */
#define ROOM_PARTY_RETREATING              0x10  /* party in flight: set by the retreat order or by monsters following into the next room; icon flashes, the next room starts as touched, waiting reserves always come, the party runs on to another exit if it can */
#define ROOM_PREVIOUS_UNTOUCHED            0x20  /* the previous room was untouched */
#define ROOM_FIRST_VISIT                   0x40  /* generate monsters and loot */
#define ROOM_UNTOUCHED                     0x80  /* nothing done here since entry; the previous room's bit is kept in ROOM_PREVIOUS_UNTOUCHED */

/* ---- FieldBattle: field_battle_flag */
#define FIELD_NONE                         0  /* dungeon */
#define FIELD_POPULATED                    0x80  /* wilderness battle, armies placed */
#define FIELD_NEW                          0xff  /* new wilderness battle */

/* ---- ScreenModeFlags: screen_mode_flags */
#define MODE_SAVE_FORBIDDEN                1  /* disk icon crossed out */
#define MODE_SPELL_MIXING                  0x10
#define MODE_INVENTORY                     0x20
#define MODE_LEFT_DUNGEON                  0x40  /* town or map after a dungeon or battle */
#define MODE_DUNGEON                       0x80

/* ---- PointerButtons: pointer_button_state */
#define POINTER_HELD                       0x40  /* button is down */
#define POINTER_CLICK                      0x80  /* new click, cleared by the consumer */

/* ---- PointerKeys: pointer_key_bits, same order as pointer_key_scancodes */
#define PKEY_UP                            1
#define PKEY_DOWN                          2
#define PKEY_LEFT                          4
#define PKEY_RIGHT                         8
#define PKEY_CTRL                          0x10  /* fire */
#define PKEY_KP5                           0x20  /* fire */

/* ---- DiskOperation: disk_operation; written only */
#define DISK_BUSY                          0  /* while a game is saved or loaded */
#define DISK_IDLE                          0xff

/* ---- ItemCategory: get_item_category; equals the equipment slot */
#define CATEGORY_HELM                      0
#define CATEGORY_AMULET                    1
#define CATEGORY_BOOTS                     2
#define CATEGORY_SHIELD                    3
#define CATEGORY_BODY                      4  /* robes, mail, bracers */
#define CATEGORY_HANDS                     5  /* gloves and rings */
#define CATEGORY_WEAPON                    6
#define CATEGORY_USABLE                    7  /* bags, staffs, wands, scrolls, keys, potions */
#define CATEGORY_INSTRUMENT                8  /* instruments and Mixing Bowl */

/* ---- EquipSlot: index into HeroRecord.equipment */
#define SLOT_HELM                          0
#define SLOT_AMULET                        1
#define SLOT_BOOTS                         2
#define SLOT_SHIELD                        3
#define SLOT_BODY                          4
#define SLOT_HANDS                         5
#define SLOT_WEAPON                        6
#define SLOT_OFFHAND                       7  /* usable item or key */
#define SLOT_INSTRUMENT                    8
#define SLOT_NONE                          0xff

/* ---- SoundEffect: play_sound_effect; only the numbers proven by their callers */
#define SFX_HERO_HURT                      0
#define SFX_BURST                          4  /* visual effect starting at frame 8 */
#define SFX_MELEE_HIT                      5
#define SFX_PRESSURE_PLATE                 9
#define SFX_RETREAT_ALARM                  0xf

/* ---- Song: active_song bits 0-2, bit number in songs_known */
#define SONG_DEXTERITY                     0
#define SONG_STRENGTH                      1
#define SONG_DEFENCE                       2
#define SONG_CONSTITUTION                  3
#define SONG_ARMOUR                        4
#define SONG_HEALING_RATE                  5
#define SONG_INTELLIGENCE                  6
#define SONG_SPEED                         7
#define SONG_NONE                          0xff
#define CS_POINTER_KEYS                    0x694  /* offset of pointer_key_scancodes in the code segment */
#define CS_OVAL_INSETS                     0xfa0  /* offset of the inset table of clear_portrait_oval in the code segment */
#define CS_FIXTURE_FILE_DIGITS             0x208b  /* offset of dungeon_fixture_file_digit in the code segment */
#define CS_FIXTURE_VARIANT_A               0x2093  /* offset of fixture_variant_block_a in the code segment */
#define CS_FIXTURE_VARIANT_B               0x209b  /* offset of fixture_variant_block_b in the code segment */

/* ---- OccupancyCode: occupancy_map; 80h+n fixture n, f0h+n actor n */
#define OCC_FREE                           0
#define OCC_FIXTURE                        0x80  /* first of 16 fixtures */
#define OCC_FIXTURE_END                    0x90
#define OCC_EXIT                           0xb0  /* exit tile */
#define OCC_TOGGLE_TILE                    0xb1  /* floor plate */
#define OCC_BLOCKED                        0xc0  /* solid or void tile */
#define OCC_ACTOR                          0xf0  /* first of 12 actors */
#define OCC_NOTHING                        0xff

/* ---- CommandResult: AH of the hero command handlers */
#define COMMAND_DONE                       0  /* command bit is cleared */
#define COMMAND_RETRY                      1  /* try again next frame */
#define COMMAND_CANCEL_ALL                 0xff  /* all commands are cancelled */

/* ---- PathStatus: result of the path search */
#define PATH_FOUND                         0
#define PATH_ACTOR_ABSENT                  0x80  /* actor not on the map */
#define PATH_NONE                          0xff  /* unreachable, or all waves done */

/* ---- TriggerType: RoomTrigger opcode, bits 0-5; 26 handlers at DS:721a, higher values do nothing */
#define TRIG_UNLOCK_DOOR                   0
#define TRIG_LOCK_DOOR                     1
#define TRIG_REMOVE_FIXTURE                2
#define TRIG_PLACE_FIXTURE                 3
#define TRIG_FLIP_FIXTURE                  4
#define TRIG_SET_TILE                      5
#define TRIG_SET_TILE_PAIR                 6
#define TRIG_MOVE_PLATFORM                 7
#define TRIG_CHANGE_DIRECTION_VAR          8
#define TRIG_TELEPORT_CELL                 9
#define TRIG_TELEPORT_STEPPER              0xa
#define TRIG_OPEN_MAP_SQUARE               0xb
#define TRIG_BLOCK_MAP_SQUARE              0xc
#define TRIG_SET_FIXED_ROOM                0xd
#define TRIG_CLEAR_FIXED_ROOM              0xe
#define TRIG_ROTATE_ROOM                   0xf
#define TRIG_ADVANCE_STORY                 0x10
#define TRIG_CAST_SPELL                    0x11
#define TRIG_SET_TRIGGER_TYPE              0x12
#define TRIG_WIN_GAME                      0x13
#define TRIG_REQUEST_BOSS                  0x14
#define TRIG_TOGGLE_VOID_CELLS             0x15
#define TRIG_FIXTURE_MISSILE               0x16
#define TRIG_RELAY_SPELL                   0x17
#define TRIG_ARMED_FIXTURE_MISSILE         0x18  /* fixture shoots a spell missile */
#define TRIG_ENABLE_REINFORCEMENTS         0x19
#define TRIG_DORMANT                       0x3f  /* no handler; a type 12h trigger writes the real type here later */
#define TRIG_ONE_SHOT                      0x40  /* flag */
#define TRIG_SPENT                         0x80  /* flag */

/* ---- PresentFlags: present_flags */
#define PRESENT_NONE                       0
#define PRESENT_MESSAGES_CLEARED           1
#define PRESENT_MESSAGE_AREA               0x40  /* 200 rows */
#define PRESENT_ACTION_BAR                 0x80  /* 176 rows */

/* ---- PickupResult: result of pick_up_floor_item */
#define PICKUP_TAKEN                       0
#define PICKUP_NO_PILE                     1
#define PICKUP_INVENTORY_FULL              0xff

/* ---- Side: side of a room, index into the exit tables (same order as Facing) */
#define SIDE_NORTH                         0
#define SIDE_EAST                          1
#define SIDE_SOUTH                         2
#define SIDE_WEST                          3
#define SIDE_NONE                          0xffff

/* ---- ActionIndex: bit number in HeroRecord.action_mode */
#define ACTION_PUSH                        0
#define ACTION_TAKE                        1
#define ACTION_LOOK                        2
#define ACTION_OPEN                        3
#define ACTION_SHUT                        4
#define ACTION_CLASS                       5
#define ACTION_USE_OFFHAND                 6
#define ACTION_ATTACK                      7
#define ACTION_USE_ITEM                    8
#define ACTION_CALL_PARTY                  9
#define ROW_STEP_UP                        0xffd8  /* -SCREEN_ROW_BYTES: the next row is the one above */
#define HUD_TILE_COLOURS_NORMAL            0xbf4a  /* hud_tile_colours_normal, DS is set later by set_colour_map */

/* ---- Rune: spell runes; 04h and up are effects; ffh ends a rune list */
#define RUNE_FORWARD                       0
#define RUNE_SURROUND                      1
#define RUNE_MISSILE                       2
#define RUNE_CONTINUOUS                    3
#define RUNE_DAMAGE                        4
#define RUNE_HEALING                       5
#define RUNE_DISPELL                       6
#define RUNE_SPEED                         7
#define RUNE_PARALYZE                      8
#define RUNE_ANTIMAGE                      9
#define RUNE_THRALL                        0xa
#define RUNE_MAKE_WEAPON                   0xb
#define RUNE_TELEPORT                      0xc
#define RUNE_REGENERATION                  0xd
#define RUNE_DISRUPT                       0xe
#define RUNE_VIVIFY                        0xf
#define RUNE_END                           0xff  /* end of a rune list, unused place */

/* ---- DriverTune: tune number of S00 (SongNumber there); the driver mailbox gets number + 1. Entries of song_tune_map, argument of play_music */
#define TUNE_WARRIORS_AWAKING              0
#define TUNE_SMITHIE_SONG                  1
#define TUNE_MARCH_OF_THE_BOLD_ONES        2
#define TUNE_BALLAD_ELEANOR                3
#define TUNE_DANCE_OF_THE_FAERIE_QUEEN     4
#define TUNE_KIJAMS_LITANY                 5
#define TUNE_THIEF_OF_DOLIK_PASS           6
#define TUNE_ADIEU_SWEET_DULLARD           7

/* ---- DriverSound: effect number of S00 (SongNumber there); the driver mailbox gets number + 1. Entries of sound_effect_map */
#define DRV_FLASH_4FRAME                   9  /* SoundEffect 4 */
#define DRV_FLASH_8FRAME_1                 0xd  /* SoundEffect 1 */
#define DRV_FLASH_8FRAME_2                 0xe  /* SoundEffect 2 */
#define DRV_FLASH_8FRAME_3                 0xf  /* SoundEffect 3 */
#define DRV_UNLOCK_DOOR_2                  0x10  /* SoundEffect 6 */
#define DRV_UNLOCK_DOOR_3                  0x11  /* SoundEffect 7 */
#define DRV_UNLOCK_DOOR_4                  0x12  /* SoundEffect 8 */
#define DRV_MELEE_HIT                      0x17  /* SoundEffect 5 */
#define DRV_PRESSURE_TILE                  0x18  /* SoundEffect 9 */
#define DRV_BUTTON                         0x1a  /* SoundEffect 0a */
#define DRV_LEVER                          0x1b  /* SoundEffect 0b */
#define DRV_DAMAGE                         0x1c  /* SoundEffect 0 and 0f */
#define DRV_MOVE_DOOR_2                    0x1d  /* SoundEffect 0c */
#define DRV_MOVE_DOOR_3                    0x1f  /* SoundEffect 0d, containers too */
#define DRV_MOVE_DOOR_4                    0x20  /* SoundEffect 0e */

/* ---- SiteId: site number; name = word 46h+n */
#define SITE_LEERCOTE                      0
#define SITE_ZORENDORF                     1
#define SITE_DELMORTIS                     2
#define SITE_CREYNDOR                      3
#define SITE_MARTINDALE                    4
#define SITE_HIGHTOWER                     5
#define SITE_SMATHOST                      6
#define SITE_TREIHADWYL                    7
#define SITE_GORIAH                        8
#define SITE_PONGBARN                      9
#define SITE_HILLS_END                     0xa
#define SITE_EBS_PASS                      0xb
#define SITE_GROGHURST                     0xc
#define SITE_BALENHALM                     0xd
#define SITE_TITANSHAL                     0xe
#define SITE_BOOT_HILL                     0xf
#define SITE_DAKS_POND                     0x10
#define SITE_BRODFIRD                      0x11
#define SITE_THE_KING                      0x12
#define SITE_FAGRANC                       0x13
#define SITE_MOONHENGE                     0x14
#define SITE_DARK_TOWER                    0x15
#define SITE_ANCIENT                       0x16
#define SITE_UNSHRINE                      0x17
#define SITE_LIST_END                      0xff  /* end of keep_aid_priority */

/* ---- SiteByte: site number; name = word 46h+n */
#define SITE_LEERCOTE                      0
#define SITE_ZORENDORF                     1
#define SITE_DELMORTIS                     2
#define SITE_CREYNDOR                      3
#define SITE_MARTINDALE                    4
#define SITE_HIGHTOWER                     5
#define SITE_SMATHOST                      6
#define SITE_TREIHADWYL                    7
#define SITE_GORIAH                        8
#define SITE_PONGBARN                      9
#define SITE_HILLS_END                     0xa
#define SITE_EBS_PASS                      0xb
#define SITE_GROGHURST                     0xc
#define SITE_BALENHALM                     0xd
#define SITE_TITANSHAL                     0xe
#define SITE_BOOT_HILL                     0xf
#define SITE_DAKS_POND                     0x10
#define SITE_BRODFIRD                      0x11
#define SITE_THE_KING                      0x12
#define SITE_FAGRANC                       0x13
#define SITE_MOONHENGE                     0x14
#define SITE_DARK_TOWER                    0x15
#define SITE_ANCIENT                       0x16
#define SITE_UNSHRINE                      0x17
#define SITE_LIST_END                      0xff  /* end of keep_aid_priority */

/* ---- SceneId: scene picture and menu; file PACS\A0n.PAC */
#define SCENE_KING                         0
#define SCENE_ANCIENT                      1
#define SCENE_FAGRANC                      2
#define SCENE_DARK_TOWER                   3
#define SCENE_MOONHENGE                    4
#define SCENE_UNSHRINE                     5
#define SCENE_KEEP                         6
#define SCENE_TOWN                         7
#define SCENE_VILLAGE                      8
#define SCENE_GUILD                        9
#define SCENE_BLACKSMITH                   0xa
#define SCENE_APOTHECARY                   0xb
#define SCENE_TEMPLE                       0xc
#define SCENE_TAVERN                       0xd
#define SCENE_ARTIFICER                    0xe
#define SCENE_ENEMY_BANNER                 0xf
#define SCENE_KING_AUDIENCE                0x10  /* second picture of The King; becomes SCENE_KING after AND 0fh */

/* ---- SceneByte: scene picture and menu; file PACS\A0n.PAC */
#define SCENE_KING                         0
#define SCENE_ANCIENT                      1
#define SCENE_FAGRANC                      2
#define SCENE_DARK_TOWER                   3
#define SCENE_MOONHENGE                    4
#define SCENE_UNSHRINE                     5
#define SCENE_KEEP                         6
#define SCENE_TOWN                         7
#define SCENE_VILLAGE                      8
#define SCENE_GUILD                        9
#define SCENE_BLACKSMITH                   0xa
#define SCENE_APOTHECARY                   0xb
#define SCENE_TEMPLE                       0xc
#define SCENE_TAVERN                       0xd
#define SCENE_ARTIFICER                    0xe
#define SCENE_ENEMY_BANNER                 0xf
#define SCENE_KING_AUDIENCE                0x10  /* second picture of The King; becomes SCENE_KING after AND 0fh */
#define SCENE_NOT_LOADED                   0xff

/* ---- DungeonId: dungeon_index */
#define DUNGEON_GUILD_CELLAR               0
#define DUNGEON_FAGRANC                    1
#define DUNGEON_DARK_TOWER                 2
#define DUNGEON_SEWER                      3  /* Ratmen sewer below Balenhalm */
#define DUNGEON_MOONHENGE                  4
#define DUNGEON_UNSHRINE                   5
#define DUNGEON_KINGS_CASTLE               6
#define DUNGEON_FIELD_BATTLE               0xf  /* wilderness battle, no level file */

/* ---- QuestStage: quest_stage: bits 0-6 the task of the moment, set by the code or by a type 10h trigger */
#define QUEST_START                        0
#define QUEST_SEE_KING                     1  /* Guild visited; the Permit admits the party to The King */
#define QUEST_FAGRANC_LEVEL_2              2  /* Ornate Key received; ends at the trigger in Fagranc level 2 */
#define QUEST_SEE_ANCIENT                  3  /* ends when the Ancient asks for his staff */
#define QUEST_DARK_TOWER                   4  /* ends at the trigger in Dark Tower level 4 */
#define QUEST_FAGRANC_LEVEL_4              5  /* ends at the trigger in Fagranc level 4 */
#define QUEST_SEWER                        6  /* ends at the trigger in the Ratmen sewer */
#define QUEST_DELIVER_CRYSTAL              7  /* ends when a crystal is given to a keep */
#define QUEST_MOONHENGE                    8  /* ends at the trigger in MoonHenge */
#define QUEST_FAGRANC_LEVEL_6              9  /* ends at the trigger in Fagranc level 6 */
#define QUEST_UNSHRINE                     0xa  /* ends at the trigger in the UnShrine */
#define QUEST_FAGRANC_LEVEL_7              0xb  /* ends at the trigger in Fagranc level 7 */
#define QUEST_DELIVER_CHAOS_CRYSTAL        0xc  /* giving the Chaos Crystal to a keep ends every stage */
#define QUEST_KILL_KING                    0xd
#define QUEST_FLAG_AUDIENCE                0x80  /* selects the second text of The King while his scene is drawn */
#define QUEST_FLAG_SEWER_OFFERED           0x4000  /* the Ratmen greeting of Balenhalm was shown */
#define QUEST_FLAG_RUMOUR_HEARD            0x8000  /* the barkeep already told the rumour of this stage */

/* ---- TownCommand: command of the town screens; keys and mouse lines are translated to it */
#define CMD_NONE                           0
#define CMD_1                              1
#define CMD_2                              2
#define CMD_3                              3
#define CMD_4                              4
#define CMD_5                              5
#define CMD_6                              6
#define CMD_7                              7
#define CMD_8                              8
#define CMD_YES                            9
#define CMD_NO                             0xa
#define CMD_PAGE_UP                        0xb
#define CMD_PAGE_DOWN                      0xc
#define CMD_ENTER                          0xd
#define CMD_MIX                            0xe  /* open spell mixing */
#define CMD_ESCAPE                         0xf
#define CMD_OTHER_KEY                      0x10  /* Space; also text lines without a function */
#define CMD_IGNORE                         0xff

/* ---- Weekday: weekday; name = word 67h+n */
#define DAY_MOONDY                         0
#define DAY_CHEWSDAY                       1
#define DAY_HISDAY                         2
#define DAY_HERSDAY                        3
#define DAY_FARSDY                         4
#define DAY_SADSDY                         5
#define DAY_BEAMDAY                        6  /* the UnShrine appears */

/* ---- Word: index into word_list (find_word) */
#define W_FORWARD                          0  /* Forward */
#define W_SURROUND                         1  /* Surround */
#define W_MISSILE                          2  /* Missile */
#define W_CONTINUOUS                       3  /* Continuous */
#define W_DAMAGE                           4  /* Damage */
#define W_HEALING                          5  /* Healing */
#define W_DISPELL                          6  /* Dispell */
#define W_SPEED                            7  /* Speed */
#define W_PARALYZE                         8  /* Paralyze */
#define W_ANTIMAGE                         9  /* Antimage */
#define W_THRALL                           0xa  /* Thrall */
#define W_MAKE_WEAPON                      0xb  /* Make Weapon */
#define W_TELEPORT                         0xc  /* Teleport */
#define W_REGENERATION                     0xd  /* Regeneration */
#define W_DISRUPT                          0xe  /* Disrupt */
#define W_VIVIFY                           0xf  /* Vivify */
#define W_WING_OF_BAT                      0x10  /* Wing of Bat */
#define W_BRIMSTONE                        0x11  /* Brimstone */
#define W_MANDRAKE                         0x12  /* Mandrake */
#define W_CRYSTAL                          0x13  /* Crystal */
#define W_HEDJOG_VENOM                     0x14  /* Hedjog Venom */
#define W_DRAGON_TOOTH                     0x15  /* Dragon Tooth */
#define W_NIGHTSHADE                       0x16  /* Nightshade */
#define W_PHOENIX_CLAW                     0x17  /* Phoenix Claw */
#define W_BERT                             0x18  /* Bert */
#define W_MANTRIC                          0x19  /* Mantric */
#define W_JAMES                            0x1a  /* James */
#define W_THE_ROSE                         0x1b  /* the Rose */
#define W_THAI_CHANG                       0x1c  /* Thai-Chang */
#define W_KRAYNE                           0x1d  /* Krayne */
#define W_ZOTHEN                           0x1e  /* Zothen */
#define W_RUNECASTER                       0x1f  /* Runecaster */
#define W_SMATHOST                         0x20  /* Smathost */
#define W_PONGBARN                         0x21  /* Pongbarn */
#define W_YINN                             0x22  /* Yinn */
#define W_PHROOL                           0x23  /* Phrool */
#define W_OF                               0x24  /* of */
#define W_BASHES                           0x25  /* bashes */
#define W_SMASHES                          0x26  /* smashes */
#define W_SLASHES                          0x27  /* slashes */
#define W_SWIPES                           0x28  /* swipes */
#define W_CHOPS                            0x29  /* chops */
#define W_JABS                             0x2a  /* jabs */
#define W_STABS                            0x2b  /* stabs */
#define W_SLICES                           0x2c  /* slices */
#define W_DODGE                            0x2d  /* dodge */
#define W_WARD                             0x2e  /* ward */
#define W_BLOCK                            0x2f  /* block */
#define W_PARRY                            0x30  /* parry */
#define W_LUCK                             0x31  /* luck */
#define W_DOES                             0x32  /* does */
#define W_A                                0x33  /* a */
#define W_FOR                              0x34  /* for */
#define W_JUST_RAN                         0x35  /* just ran */
#define W_OUT                              0x36  /* out */
#define W_BLASTS                           0x37  /* blasts */
#define W_TAKES                            0x38  /* takes */
#define W_SOME                             0x39  /* some */
#define W_SEES                             0x3a  /* sees */
#define W_NOTHING                          0x3b  /* nothing */
#define W_THERE                            0x3c  /* there */
#define W_CANNOT                           0x3d  /* cannot */
#define W_CARRY                            0x3e  /* carry */
#define W_MORE                             0x3f  /* more */
#define W_FINDS                            0x40  /* finds */
#define W_NO                               0x41  /* no */
#define W_TREASURE                         0x42  /* treasure */
#define W_MONSTERS                         0x43  /* monsters */
#define W_MONSTER                          0x44  /* Monster */
#define W_WILDERNESS                       0x45  /* Wilderness */
#define W_LEERCOTE                         0x46  /* Leercote */
#define W_ZORENDORF                        0x47  /* Zorendorf */
#define W_DELMORTIS                        0x48  /* Delmortis */
#define W_CREYNDOR                         0x49  /* Creyndor */
#define W_MARTINDALE                       0x4a  /* Martindale */
#define W_HIGHTOWER                        0x4b  /* Hightower */
#define W_SMATHOST_4C                      0x4c  /* Smathost */
#define W_TREIHADWYL                       0x4d  /* Treihadwyl */
#define W_GORIAH                           0x4e  /* Goriah */
#define W_PONGBARN_4F                      0x4f  /* Pongbarn */
#define W_HILL_END                         0x50  /* Hill's End */
#define W_EB_PASS                          0x51  /* Eb's Pass */
#define W_GROGHURST                        0x52  /* Groghurst */
#define W_BALENHALM                        0x53  /* Balenhalm */
#define W_TITANSHAL                        0x54  /* Titanshal */
#define W_BOOT_HILL                        0x55  /* Boot Hill */
#define W_DAK_POND                         0x56  /* Dak's Pond */
#define W_BRODFIRD                         0x57  /* Brodfird */
#define W_THE_KING                         0x58  /* The King */
#define W_FAGRANC                          0x59  /* Fagranc */
#define W_MOONHENGE                        0x5a  /* MoonHenge */
#define W_THE_DARK_TOWER                   0x5b  /* The Dark Tower */
#define W_THE_ANCIENT                      0x5c  /* The Ancient */
#define W_THE_UNSHRINE                     0x5d  /* The UnShrine */
#define W_THE_GUILD                        0x5e  /* The Guild */
#define W_BLACKSMITH                       0x5f  /* Blacksmith */
#define W_APOTHECARY                       0x60  /* Apothecary */
#define W_HOLY_TEMPLE                      0x61  /* Holy Temple */
#define W_TAVERN                           0x62  /* Tavern */
#define W_ARTIFICER                        0x63  /* Artificer */
#define W_ENEMY_BANNER                     0x64  /* Enemy Banner */
#define W_NO_CREDIT                        0x65  /* No Credit! */
#define W_MOONDY                           0x67  /* Moondy */
#define W_CHEWSDAY                         0x68  /* Chewsday */
#define W_HISDAY                           0x69  /* Hisday */
#define W_HERSDAY                          0x6a  /* Hersday */
#define W_FARSDY                           0x6b  /* Farsdy */
#define W_SADSDY                           0x6c  /* Sadsdy */
#define W_BEAMDAY                          0x6d  /* Beamday */
#define W_DJINUARY                         0x6e  /* Djinuary */
#define W_FEVERY                           0x6f  /* Fevery */
#define W_MAGE                             0x70  /* Mage */
#define W_AMPLE                            0x71  /* Ample */
#define W_MAYBE                            0x72  /* Maybe */
#define W_JOIN                             0x73  /* Join */
#define W_JEWEL                            0x74  /* Jewel */
#define W_HAGCURSED                        0x75  /* Hagcursed */
#define W_CRYPTUNDER                       0x76  /* Cryptunder */
#define W_ORCTOGRE                         0x77  /* Orctogre */
#define W_NEWVENDOR                        0x78  /* Newvendor */
#define W_DRAKKENDER                       0x79  /* Drakkender */
#define W_THE                              0x7a  /* the */
#define W_ST                               0x7b  /* st */
#define W_ND                               0x7c  /* nd */
#define W_RD                               0x7d  /* rd */
#define W_TH                               0x7e  /* th */
#define W_IS                               0x7f  /* is */
#define W_UNDER                            0x80  /* under */
#define W_SIEGE                            0x81  /* siege */
#define W_EVIL                             0x82  /* Evil */
#define W_ATTACK                           0x83  /* attack */
#define W_FALLS                            0x84  /* falls */
#define W_TO                               0x85  /* to */
#define W_DESTROYS                         0x86  /* destroys */
#define W_HOARDES                          0x87  /* hoardes */
#define W_BARELY                           0x88  /* Barely */
#define W_LIGHTLY                          0x89  /* Lightly */
#define W_WELL                             0x8a  /* Well */
#define W_HEAVILY                          0x8b  /* Heavily */
#define W_DEFENDED                         0x8c  /* Defended */
#define W_ENEMY                            0x8d  /* Enemy */
#define W_OCCUPIED                         0x8e  /* Occupied */
#define W_THE_THIEF_OF                     0x8f  /* The Thief of */
#define W_DOLIK_PASS                       0x90  /* Dolik Pass */
#define W_WARRIORS                         0x91  /* Warriors */
#define W_AWAKING                          0x92  /* Awaking */
#define W_THE_BALLAD                       0x93  /* The Ballad */
#define W_ELEANOR                          0x94  /* Eleanor */
#define W_KIJAMS                           0x95  /* Kijam's */
#define W_LITANY                           0x96  /* Litany */
#define W_THE_SMITHIE                      0x97  /* The Smithie */
#define W_SONG                             0x98  /* Song */
#define W_MARCH_OF_THE                     0x99  /* March of the */
#define W_BOLD_ONES                        0x9a  /* Bold Ones */
#define W_ADIEU_SWEET                      0x9b  /* Adieu Sweet */
#define W_DULLARD                          0x9c  /* Dullard */
#define W_DANCE_OF_THE                     0x9d  /* Dance of the */
#define W_FAERIE_QUEEN                     0x9e  /* Faerie Queen */
#define W_DEXTERITY                        0x9f  /* dexterity */
#define W_STRENGTH                         0xa0  /* strength */
#define W_DODGE_ABILITY                    0xa1  /* dodge ability */
#define W_CONSTITUTION                     0xa2  /* constitution */
#define W_ARMOUR_CLASS                     0xa3  /* armour class */
#define W_HEALING_RATE                     0xa4  /* healing rate */
#define W_INTELLIGENCE                     0xa5  /* intelligence */
#define W_SPEED_A6                         0xa6  /* speed */
#define W_BERSERKER                        0xa7  /* Berserker */
#define W_TROUBADOUR                       0xa8  /* Troubadour */
#define W_ASSASSIN                         0xa9  /* Assassin */
#define W_RUNEMASTER                       0xaa  /* Runemaster */
#define W_YOU_ARE_APPROACHING              0xab  /* You are approaching */
#define W_THE_MEN                          0xac  /* The men */
#define W_REACH                            0xad  /* reach */
#define W_ARE                              0xae  /* are */
#define W_REPULSED                         0xaf  /* repulsed */
#define W_LIBERATED                        0xb0  /* liberated */
#define W_REINFORCED                       0xb1  /* reinforced */
#define W_BUY_NAGS                         0xb2  /* Buy Nags */
#define W_BUY_CHARGERS                     0xb3  /* Buy Chargers */
#define W_BUY_DESTRIERS                    0xb4  /* Buy Destriers */
#define W_NONE                             0xb5  /* None */
#define W_NAG                              0xb6  /* Nag */
#define W_CHARGER                          0xb7  /* Charger */
#define W_DESTRIER                         0xb8  /* Destrier */
#define W_THE_DOOR                         0xb9  /* The door */
#define W_LOCKED_WITH                      0xba  /* locked with */
#define W_WILL_NOT_BUDGE                   0xbb  /* will not budge */

/* ---- Item: item number, index into item_defs; name taken from its two item_word_list indices */
#define ITEM_NONE                          0  /* empty inventory place */
#define ITEM_HELM                          1  /* Helm */
#define ITEM_GOLDEN_HELM                   2  /* Golden Helm (casts FORWARD DAMAGE DAMAGE DAMAGE DAMAGE, 7 charges) */
#define ITEM_FROST_HELM                    3  /* Frost Helm (casts SURROUND PARALYZE, 7 charges) */
#define ITEM_MITHRIL_HELM                  4  /* Mithril Helm */
#define ITEM_BLOOD_HELM                    5  /* Blood Helm (casts SURROUND DAMAGE DAMAGE DAMAGE DAMAGE, 7 charges) */
#define ITEM_CLOUD_HELM                    6  /* Cloud Helm (casts TELEPORT, 7 charges) */
#define ITEM_ANGEL_HELM                    7  /* Angel Helm (casts TELEPORT SPEED, 7 charges) */
#define ITEM_DRAGON_HELM                   8  /* Dragon Helm (casts SURROUND DISRUPT DISRUPT, 7 charges) */
#define ITEM_HOLY_HELM                     9  /* Holy Helm (casts SURROUND THRALL, 7 charges) */
#define ITEM_WINGED_HELM                   0xa  /* Winged Helm */
#define ITEM_SERPENT_HELM                  0xb  /* Serpent Helm (casts HEALING HEALING SURROUND HEALING, 7 charges) */
#define ITEM_HERO_HELM                     0xc  /* Hero Helm */
#define ITEM_WAR_HELM                      0xd  /* War Helm */
#define ITEM_DOOM_HELM                     0xe  /* Doom Helm */
#define ITEM_CHAOS_HELM                    0xf  /* Chaos Helm (casts FORWARD VIVIFY, 7 charges) */
#define ITEM_DEATH_HELM                    0x10  /* Death Helm */
#define ITEM_SUN_AMULET                    0x11  /* Sun Amulet */
#define ITEM_MOON_AMULET                   0x12  /* Moon Amulet */
#define ITEM_SERPENT_AMULET                0x13  /* Serpent Amulet */
#define ITEM_AMBER_AMULET                  0x14  /* Amber Amulet */
#define ITEM_DRAGON_AMULET                 0x15  /* Dragon Amulet */
#define ITEM_CLOUD_AMULET                  0x16  /* Cloud Amulet */
#define ITEM_LEATHER_BOOTS                 0x17  /* Leather Boots */
#define ITEM_IRON_BOOTS                    0x18  /* Iron Boots */
#define ITEM_ELF_BOOTS                     0x19  /* Elf Boots */
#define ITEM_GOLDEN_BOOTS                  0x1a  /* Golden Boots */
#define ITEM_CRYSTAL_BOOTS                 0x1b  /* Crystal Boots */
#define ITEM_CLOUD_BOOTS                   0x1c  /* Cloud Boots */
#define ITEM_LEATHER_BUCKLER               0x1d  /* Leather Buckler */
#define ITEM_BUCKLER                       0x1e  /* Buckler */
#define ITEM_ARC_SHIELD                    0x1f  /* Arc Shield */
#define ITEM_BATTLE_BANE                   0x20  /* Battle Bane */
#define ITEM_IRON_SHIELD                   0x21  /* Iron Shield */
#define ITEM_GOLDEN_SHIELD                 0x22  /* Golden Shield (casts FORWARD DAMAGE DAMAGE DAMAGE DAMAGE, 7 charges) */
#define ITEM_BANE_SHIELD                   0x23  /* Bane Shield (casts MAKE_WEAPON, 7 charges) */
#define ITEM_DRAGON_SHIELD                 0x24  /* Dragon Shield (casts SURROUND DAMAGE DAMAGE DAMAGE DAMAGE, 7 charges) */
#define ITEM_WAR_SHIELD                    0x25  /* War Shield */
#define ITEM_SERPENT_SHIELD                0x26  /* Serpent Shield */
#define ITEM_HERON_SHIELD                  0x27  /* Heron Shield */
#define ITEM_ROBES                         0x28  /* Robes */
#define ITEM_LEATHERS                      0x29  /* Leathers */
#define ITEM_CHAIN_MAIL                    0x2a  /* Chain Mail */
#define ITEM_PLATE_MAIL                    0x2b  /* Plate Mail */
#define ITEM_BRACERS                       0x2c  /* Bracers */
#define ITEM_ARCANE_BRACERS                0x2d  /* Arcane Bracers */
#define ITEM_MITHRIL_CHAIN                 0x2e  /* Mithril Chain */
#define ITEM_MITHRIL_PLATE                 0x2f  /* Mithril Plate */
#define ITEM_STEALTH_BRACERS               0x30  /* Stealth Bracers */
#define ITEM_BLOOD_LEATHERS                0x31  /* Blood Leathers */
#define ITEM_CRYSTAL_CHAIN                 0x32  /* Crystal Chain */
#define ITEM_CRYSTAL_PLATE                 0x33  /* Crystal Plate */
#define ITEM_HOLY_CRYSTAL                  0x34  /* Holy Crystal */
#define ITEM_LEATHER_GLOVES                0x35  /* Leather Gloves */
#define ITEM_AMBER_RING                    0x36  /* Amber Ring (casts ANTIMAGE, 7 charges) */
#define ITEM_GAUNTLETS                     0x37  /* Gauntlets */
#define ITEM_CHAOS_GLOVES                  0x38  /* Chaos Gloves */
#define ITEM_SERPENT_RING                  0x39  /* Serpent Ring (casts HEALING, 7 charges) */
#define ITEM_CLOUD_RING                    0x3a  /* Cloud Ring (casts TELEPORT, 7 charges) */
#define ITEM_DRAGON_RING                   0x3b  /* Dragon Ring (casts SURROUND DAMAGE DAMAGE DAMAGE DAMAGE, 7 charges) */
#define ITEM_BLOOD_RING                    0x3c  /* Blood Ring */
#define ITEM_STEALTH_GLOVES                0x3d  /* Stealth Gloves */
#define ITEM_SUN_RING                      0x3e  /* Sun Ring (casts REGENERATION, 7 charges) */
#define ITEM_MOON_RING                     0x3f  /* Moon Ring */
#define ITEM_MITHRIL_GLOVES                0x40  /* Mithril Gloves */
#define ITEM_BATTLE_GLOVES                 0x41  /* Battle Gloves */
#define ITEM_DAGGER                        0x42  /* Dagger */
#define ITEM_SHORT_SWORD                   0x43  /* Short Sword */
#define ITEM_STAFF                         0x44  /* Staff */
#define ITEM_BROAD_SWORD                   0x45  /* Broad Sword */
#define ITEM_MITHRIL_DAGGER                0x46  /* Mithril Dagger */
#define ITEM_BATTLE_STAFF                  0x47  /* Battle Staff */
#define ITEM_BATTLE_AXE                    0x48  /* Battle Axe */
#define ITEM_MITHRIL_BLADE                 0x49  /* Mithril Blade */
#define ITEM_MITHRIL_SWORD                 0x4a  /* Mithril Sword */
#define ITEM_MITHRIL_AXE                   0x4b  /* Mithril Axe */
#define ITEM_BROAD_AXE                     0x4c  /* Broad Axe */
#define ITEM_HERO_STAFF                    0x4d  /* Hero Staff */
#define ITEM_HERON_BLADE                   0x4e  /* Heron Blade */
#define ITEM_DEATH_AXE                     0x4f  /* Death Axe */
#define ITEM_STEALTH_BLADE                 0x50  /* Stealth Blade */
#define ITEM_DEATH_BLADE                   0x51  /* Death Blade */
#define ITEM_ARCANE_SWORD                  0x52  /* Arcane Sword */
#define ITEM_DOOM_BLADE                    0x53  /* Doom Blade */
#define ITEM_BLOOD_AXE                     0x54  /* Blood Axe */
#define ITEM_VORPAL_BLADE                  0x55  /* Vorpal Blade */
#define ITEM_SLUGGER                       0x56  /* Slugger */
#define ITEM_CRYSTAL_BLADE                 0x57  /* Crystal Blade */
#define ITEM_ANCIENT_STAFF                 0x58  /* Ancient Staff */
#define ITEM_MYSTIC_AXE                    0x59  /* Mystic Axe */
#define ITEM_MYSTIC_SWORD                  0x5a  /* Mystic Sword */
#define ITEM_MYSTIC_DAGGER                 0x5b  /* Mystic Dagger */
#define ITEM_MYSTIC_STAFF                  0x5c  /* Mystic Staff */
#define ITEM_BAG_OF_GOLD                   0x5d  /* Bag of Gold */
#define ITEM_BAG_OF_BAT_WINGS              0x5e  /* Bag of bat wings */
#define ITEM_BAG_OF_SULPHUR                0x5f  /* Bag of sulphur */
#define ITEM_BAG_OF_ROOTS                  0x60  /* Bag of roots */
#define ITEM_BAG_OF_CRYSTALS               0x61  /* Bag of crystals */
#define ITEM_BAG_OF_VENOM_SACS             0x62  /* Bag of venom sacs */
#define ITEM_BAG_OF_UGLY_TEETH             0x63  /* Bag of ugly teeth */
#define ITEM_BAG_OF_BERRIES                0x64  /* Bag of berries */
#define ITEM_BAG_OF_FIERY_CLAWS            0x65  /* Bag of fiery claws */
#define ITEM_AMBER_STAFF                   0x66  /* Amber Staff (casts REGENERATION SPEED ANTIMAGE SURROUND REGENERATION SPEED ANTIMAGE, 7 charges) */
#define ITEM_MOON_STAFF                    0x67  /* Moon Staff (casts MAKE_WEAPON SURROUND MAKE_WEAPON, 7 charges) */
#define ITEM_CRYSTAL_STAFF                 0x68  /* Crystal Staff (casts MISSILE DISPELL PARALYZE CONTINUOUS PARALYZE, 7 charges) */
#define ITEM_SERPENT_STAFF                 0x69  /* Serpent Staff (casts CONTINUOUS VIVIFY HEALING, 7 charges) */
#define ITEM_SUN_STAFF                     0x6a  /* Sun Staff (casts ANTIMAGE SURROUND DAMAGE DAMAGE MISSILE DAMAGE DAMAGE SURROUND DAMAGE DAMAGE DAMAGE MISSILE DAMAGE DAMAGE DAMAGE, 7 charges) */
#define ITEM_DRAGON_STAFF                  0x6b  /* Dragon Staff (casts MISSILE DISRUPT DISRUPT SURROUND DISRUPT DISRUPT, 7 charges) */
#define ITEM_AMBER_WAND                    0x6c  /* Amber Wand (casts MISSILE DAMAGE DAMAGE DAMAGE, 7 charges) */
#define ITEM_MOON_WAND                     0x6d  /* Moon Wand (casts SURROUND THRALL, 7 charges) */
#define ITEM_CLOUD_WAND                    0x6e  /* Cloud Wand (casts TELEPORT, 7 charges) */
#define ITEM_DRAGON_WAND                   0x6f  /* Dragon Wand (casts MISSILE DAMAGE DAMAGE DAMAGE DAMAGE SURROUND DAMAGE DAMAGE DAMAGE DAMAGE, 7 charges) */
#define ITEM_SERPENT_WAND                  0x70  /* Serpent Wand (casts MISSILE VIVIFY HEALING HEALING HEALING, 7 charges) */
#define ITEM_SUN_WAND                      0x71  /* Sun Wand (casts MISSILE DAMAGE DAMAGE DAMAGE SURROUND MISSILE DAMAGE DAMAGE DAMAGE DAMAGE, 7 charges) */
#define ITEM_CRYSTAL_WAND                  0x72  /* Crystal Wand (casts MISSILE DISRUPT DISRUPT DISRUPT, 7 charges) */
#define ITEM_SCROLL_HEALING                0x73  /* Scroll (casts HEALING, 1 charge) */
#define ITEM_SCROLL_DISPELL                0x74  /* Scroll (casts FORWARD DISPELL, 1 charge) */
#define ITEM_SCROLL_THRALL_AROUND          0x75  /* Scroll (casts SURROUND THRALL, 1 charge) */
#define ITEM_SCROLL_MAKE_WEAPON            0x76  /* Scroll (casts MAKE_WEAPON, 1 charge) */
#define ITEM_SCROLL_PARALYZE_AROUND        0x77  /* Scroll (casts SURROUND PARALYZE, 1 charge) */
#define ITEM_SCROLL_PARALYZE               0x78  /* Scroll (casts FORWARD PARALYZE, 1 charge) */
#define ITEM_SCROLL_HEALING_79             0x79  /* Scroll (casts HEALING, 1 charge) */
#define ITEM_SCROLL_DAMAGE_AROUND          0x7a  /* Scroll (casts SURROUND DAMAGE DAMAGE DAMAGE DAMAGE, 1 charge) */
#define ITEM_HERO_SCROLL                   0x7b  /* Hero Scroll */
#define ITEM_SCROLL_ANTIMAGE_AROUND        0x7c  /* Scroll (casts ANTIMAGE SURROUND ANTIMAGE, 1 charge) */
#define ITEM_SCROLL_DAMAGE                 0x7d  /* Scroll (casts FORWARD DAMAGE DAMAGE DAMAGE DAMAGE, 1 charge) */
#define ITEM_SCROLL_HEALING_7E             0x7e  /* Scroll (casts HEALING, 1 charge) */
#define ITEM_SCROLL_REGENERATION_AROUND    0x7f  /* Scroll (casts REGENERATION SURROUND REGENERATION, 1 charge) */
#define ITEM_SCROLL_DISRUPT                0x80  /* Scroll (casts FORWARD DISRUPT DISRUPT, 1 charge) */
#define ITEM_SCROLL_HEALING_AROUND         0x81  /* Scroll (casts HEALING HEALING SURROUND HEALING, 1 charge) */
#define ITEM_SCROLL_VIVIFY                 0x82  /* Scroll (casts FORWARD VIVIFY, 1 charge) */
#define ITEM_CRAVEN_IMAGE                  0x83  /* Craven Image */
#define ITEM_HOLY_RELIC                    0x84  /* Holy Relic */
#define ITEM_SKULL_KEY                     0x85  /* Skull Key */
#define ITEM_IRON_KEY                      0x86  /* Iron Key */
#define ITEM_SILVER_KEY                    0x87  /* Silver Key */
#define ITEM_BRONZE_KEY                    0x88  /* Bronze Key */
#define ITEM_GOLD_KEY                      0x89  /* Gold Key */
#define ITEM_DIAMOND_KEY                   0x8a  /* Diamond Key */
#define ITEM_CRYSTAL_KEY                   0x8b  /* Crystal Key */
#define ITEM_AZURE_KEY                     0x8c  /* Azure Key */
#define ITEM_EMERALD_KEY                   0x8d  /* Emerald Key */
#define ITEM_RUBY_KEY                      0x8e  /* Ruby Key */
#define ITEM_TOPAZ_KEY                     0x8f  /* Topaz Key */
#define ITEM_ORNATE_KEY                    0x90  /* Ornate Key */
#define ITEM_DARK_KEY                      0x91  /* Dark Key */
#define ITEM_MOON_KEY                      0x92  /* Moon Key */
#define ITEM_UNKEY                         0x93  /* UnKey */
#define ITEM_PERMIT                        0x94  /* Permit */
#define ITEM_SERPENT_CRYSTAL               0x95  /* Serpent Crystal */
#define ITEM_MOON_CRYSTAL                  0x96  /* Moon Crystal */
#define ITEM_DRAGON_CRYSTAL                0x97  /* Dragon Crystal */
#define ITEM_CHAOS_CRYSTAL                 0x98  /* Chaos Crystal */
#define ITEM_BERT_CORPSE                   0x99  /* Bert's Corpse */
#define ITEM_JAMES_CORPSE                  0x9a  /* James's Corpse */
#define ITEM_THAI_CHANG_CORPSE             0x9b  /* Thai-Chang's Corpse */
#define ITEM_ZOTHEN_CORPSE                 0x9c  /* Zothen's Corpse */
#define ITEM_SERPENT_POTION                0x9d  /* Serpent Potion (casts HEALING, 1 charge) */
#define ITEM_POWER_POTION                  0x9e  /* Power Potion (casts TELEPORT SPEED, 1 charge) */
#define ITEM_CLOUD_POTION                  0x9f  /* Cloud Potion (casts TELEPORT, 1 charge) */
#define ITEM_MOON_POTION                   0xa0  /* Moon Potion */
#define ITEM_AMBER_POTION                  0xa1  /* Amber Potion (casts ANTIMAGE, 1 charge) */
#define ITEM_SERPENT_POTION_A2             0xa2  /* Serpent Potion (casts HEALING, 1 charge) */
#define ITEM_HERO_POTION                   0xa3  /* Hero Potion */
#define ITEM_GOLDEN_POTION                 0xa4  /* Golden Potion (casts REGENERATION, 1 charge) */
#define ITEM_SERPENT_POTION_A5             0xa5  /* Serpent Potion (casts HEALING, 1 charge) */
#define ITEM_BRONZE_POTION                 0xa6  /* Bronze Potion (casts SPEED, 1 charge) */
#define ITEM_SERPENT_POTION_A7             0xa7  /* Serpent Potion */
#define ITEM_DRAGON_POTION                 0xa8  /* Dragon Potion (casts REGENERATION SPEED ANTIMAGE, 1 charge) */
#define ITEM_HORN                          0xa9  /* Horn */
#define ITEM_LYRE                          0xaa  /* Lyre */
#define ITEM_MANDOLIN                      0xab  /* Mandolin */
#define ITEM_HARMONIC_LYRE                 0xac  /* Harmonic Lyre (casts REGENERATION SURROUND REGENERATION, 7 charges) */
#define ITEM_CRYSTAL_MANDOLIN              0xad  /* Crystal Mandolin (casts TELEPORT, 7 charges) */
#define ITEM_DIAMOND_HORN                  0xae  /* Diamond Horn (casts TELEPORT SPEED, 7 charges) */
#define ITEM_BATTLE_HORN                   0xaf  /* Battle Horn */
#define ITEM_ARCANE_MANDOLIN               0xb0  /* Arcane Mandolin (casts SURROUND MISSILE DISRUPT DISRUPT, 7 charges) */
#define ITEM_ANGEL_HARP                    0xb1  /* Angel Harp (casts REGENERATION SPEED ANTIMAGE, 7 charges) */
#define ITEM_MIXING_BOWL                   0xb2  /* Mixing Bowl */

/* ---- ItemSpell: built-in rune programs of items, index into item_spell_ptrs (ItemType.param & 1fh) */
#define ISPELL_00                          0  /* HEALING */
#define ISPELL_01                          1  /* HEALING HEALING SURROUND HEALING */
#define ISPELL_02                          2  /* REGENERATION */
#define ISPELL_03                          3  /* ANTIMAGE */
#define ISPELL_04                          4  /* SPEED */
#define ISPELL_05                          5  /* MAKE_WEAPON */
#define ISPELL_06                          6  /* REGENERATION SURROUND REGENERATION */
#define ISPELL_07                          7  /* ANTIMAGE SURROUND ANTIMAGE */
#define ISPELL_08                          8  /* TELEPORT SPEED */
#define ISPELL_09                          9  /* MAKE_WEAPON SURROUND MAKE_WEAPON */
#define ISPELL_0A                          0xa  /* FORWARD DAMAGE DAMAGE DAMAGE DAMAGE */
#define ISPELL_0B                          0xb  /* FORWARD DISRUPT DISRUPT */
#define ISPELL_0C                          0xc  /* FORWARD DISPELL */
#define ISPELL_0D                          0xd  /* FORWARD PARALYZE */
#define ISPELL_0E                          0xe  /* SURROUND PARALYZE */
#define ISPELL_0F                          0xf  /* REGENERATION SPEED ANTIMAGE */
#define ISPELL_10                          0x10  /* SURROUND THRALL */
#define ISPELL_11                          0x11  /* MISSILE DAMAGE DAMAGE DAMAGE */
#define ISPELL_12                          0x12  /* MISSILE DISRUPT DISRUPT DISRUPT */
#define ISPELL_13                          0x13  /* SURROUND DAMAGE DAMAGE DAMAGE DAMAGE */
#define ISPELL_14                          0x14  /* SURROUND DISRUPT DISRUPT */
#define ISPELL_15                          0x15  /* TELEPORT */
#define ISPELL_16                          0x16  /* REGENERATION SPEED ANTIMAGE SURROUND REGENERATION SPEED ANTIMAGE */
#define ISPELL_17                          0x17  /* MISSILE DAMAGE DAMAGE DAMAGE DAMAGE SURROUND DAMAGE DAMAGE DAMAGE DAMAGE */
#define ISPELL_18                          0x18  /* MISSILE DISRUPT DISRUPT SURROUND DISRUPT DISRUPT */
#define ISPELL_19                          0x19  /* FORWARD VIVIFY */
#define ISPELL_1A                          0x1a  /* MISSILE VIVIFY HEALING HEALING HEALING */
#define ISPELL_1B                          0x1b  /* CONTINUOUS VIVIFY HEALING */
#define ISPELL_1C                          0x1c  /* MISSILE DAMAGE DAMAGE DAMAGE SURROUND MISSILE DAMAGE DAMAGE DAMAGE DAMAGE */
#define ISPELL_1D                          0x1d  /* SURROUND MISSILE DISRUPT DISRUPT */
#define ISPELL_1E                          0x1e  /* ANTIMAGE SURROUND DAMAGE DAMAGE MISSILE DAMAGE DAMAGE SURROUND DAMAGE DAMAGE DAMAGE MISSILE DAMAGE DAMAGE DAMAGE */
#define ISPELL_1F                          0x1f  /* MISSILE DISPELL PARALYZE CONTINUOUS PARALYZE */

#endif
