/* Included by every module of LEGGO.EXE. Borland C++ 2.0: bcc -mm! (medium model, stack segment <> data segment). */
#ifndef LEG_H
#define LEG_H

#include <address.h>
#include "types.h"
#include "consts.h"
#include "globals.h"
#include "protos.h"
#include "handlers.h"
#include "system.h"

#define HIGH(w) ((uint8_t)((uint16_t)(w) >> 8))
#define LOW(w)  ((uint8_t)(w))
#define WORD(hi, lo) ((uint16_t)(((uint16_t)(uint8_t)(hi) << 8) | (uint8_t)(lo)))
#define SWAP(w) ((uint16_t)(((uint16_t)(w) << 8) | ((uint16_t)(w) >> 8)))

/* Numbers of the C language and the processor, not of the game */
#define BYTE_MAX 0xff
#define SIGN_BIT 0x80                       /* set in a byte: negative, or an end mark, or "none" */
#define WITHOUT_SIGN_BIT 0x7f
#define SIGN_BIT_WORD 0x8000
#define WORD_BITS 16
#define WORD_ALL_PIXELS 0xffff              /* 16 pixels of a plane */

/* Numbers of the game that need no name in the original code: Ghidra sees them only as instructions like OR AL,AL or as parts of others */
#define SOUND_TICK_ON 0xff                  /* sound_tick_enabled */
#define LIST_END 0xffff                     /* shop_stock */
#define NO_DESTINATION 0xff                 /* MapMob.dest.each.x */
#define NO_PREY 0xff                        /* MonsterStats.prey, paralysing_hero */
#define PREY_INDEX_MASK 0x7f                /* without PREY_NONE */
#define WEAPON_DAMAGE_MASK 0x7f             /* WeaponStats.flat_damage without WEAPON_NO_BACKSTAB */
#define CELL_HIGH_NIBBLE 0xf0               /* column of a packed cell */
#define ROOM_ENTERED 0xff                   /* MonsterStats.entered_room */
#define LOCK_TABLE_END 0xff                 /* LockedDoor.dungeon_level */
#define EMPTY_SQUARE 0xffff                 /* level_room_map */
#define RESERVE_UNLIMITED 0xffff            /* monster_reserve, set by a trigger */
#define ACTION_NUMBER_MASK 15               /* Actor.action: the high half byte is the picture */
#define ACTION_PICTURE_STEP 0x10
#define MARGIN_LOW_MASK 0xf                 /* armour counts one point more for 0 and 8-15 */
#define LEVEL_EXPERIENCE 16                 /* for every hero, per level of a killed monster */
#define STEP_ASIDE_AXIS_ORDER 0xff          /* find_path: odd, the y axis first */
#define DOOR_PHASES 16                      /* object_anim_frames per door type */
#define ACT_CLASS_FIRST_TILE 0x40           /* ACT_ bit of the first quick tile */
#define STORED_DUNGEONS 8                   /* the field battle has no level map to save */
#define INSCRIPTION_FILE_FIRST 0x80         /* SPIT\M80.PAC is the file of dungeon 0 */
#define COLOUR_LOOK 14
#define COLOUR_LOOK_CGA 13
#define SKY_FLICKER_STEPS 0xc               /* random step of 1, 5, 9 or 13 frames */
#define SKY_FLICKER_MASK 0xf
#define CHART_FIRST_REAGENT_X 0x10
#define FLAG_CHOICES 16                     /* entries of spawn_flags_major, monster_flags_second, monster_effect_runes, monster_upgrade_choice */
#define ONE_IN_16_MASK 15
#define LEVEL_VISITED_ROOM_0 0x80
#define VILLAGE_SHOPS_MASK 0xe              /* site_type >> 3: number of the pair * 2 */
#define TOWN_SHOPS_MASK 0xc                 /* site_type >> 2: number of the set * 4 */
#define EXIT_SCAN_MASK 0xf
#define TILE_KEEPS_UNDERLAY 0x80            /* TileProperty.colour_map */
#define SCENERY_ROLL_MASK 15
#define DOOR_NOT_CHOSEN 0xff                /* random_room_door_locks */
#define NODE_BLOCKED 0xff                   /* visited nodes of a route search */
#define SCENE_CORNER_SIZE 16
#define UNSHRINE_PICTURE_ROWS 13
#define SFX_NUMBER_MASK 0x7f                /* bit 7 is ignored */
#define HEX_DIGIT_MASK 0xf
#define TRAINING_HP_MASK 0xf                /* random part of the new hit points */
#define COMMAND_ICON_ROWS 16
#define PRICE_HIGH_LIMIT 0x10               /* high byte of a price */
#define ANSWER_MOONHENGE_2 10               /* answer_moonhenge: place of "druid" */
#define DIRECTION_VAR_SET 0x80              /* RoomTrigger.args[1]: the variable got its first value */
#define CELL_UNUSED 0xff                    /* RoomTrigger.args: no cell */

/* Addresses in the data that mean "none" */
#define NO_ADDRESS(type) DATA_PTR(type, NO_POINTER)

/* START.ASM */
void restart_at(int16_t place);             /* empties the stack and calls program_loop(place); never returns */
enum { AT_DUNGEON_FRAME, AT_DUNGEON_VIEW, AT_INVENTORY, AT_INVENTORY_POLL, AT_TOWN_INPUT, AT_TOWN_REENTER, AT_TOWN_AFTER_DUNGEON, AT_OVERLAND, AT_OVERLAND_FRAME };

/* Interrupts and register calls, also in START.ASM. All fields are loaded, so set ds and es to something valid (SEG_DATA). Only for system.c */
typedef struct { uint16_t ax, bx, cx, dx, si, di, bp, ds, es, flags; } Registers;
#define FLAG_CARRY 1
extern uint8_t far program_stack[];           /* the stack segment; the original had its stack at the end of segment 1ca3 */
#define SEG_STACK SEGMENT_OF(program_stack)
#define ON_PROGRAM_STACK ON_STACK(SEG_STACK)
#define NO_SEGMENT SEGMENT(0)
void call_interrupt(int16_t number, Registers far *registers);          /* 10h, 13h, 21h, 33h */
void call_with_registers(void far *routine, Registers far *registers);

#endif
