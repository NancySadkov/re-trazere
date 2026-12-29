#ifndef TYPES_H
#define TYPES_H

#include <address.h>
#include <platform.h>

typedef uint8_t bool8;                  /* true or false */
typedef uint16_t handler;        /* routine number in a table, see handlers.h */
#define true 1
#define false 0

typedef uint8_t VideoType;              /* BiosCommArea.video_type */
typedef uint8_t LocatorType;            /* BiosCommArea.locator */
typedef uint8_t SoundType;              /* BiosCommArea.sound_type */
typedef uint8_t ScanCode;               /* PC XT keyboard make codes */
typedef uint8_t TextCode;               /* control bytes in text strings */
typedef uint8_t HeroClass;              /* HeroRecord.class (not the hero slot order, see class_to_portrait) */
typedef uint8_t ActorFlags;             /* Actor.flags of heroes; monsters use MonsterFlags */
typedef uint8_t MonsterFlags;           /* Monster.flags */
typedef uint8_t ActorAction;            /* Actor.action; low nibble action, high nibble frame */
typedef uint16_t ActionBits;            /* HeroRecord.action_mode */
typedef uint8_t Facing;                 /* Actor.facing */
typedef uint8_t SpellEffect;            /* rune minus 4, index into spell_effect_handlers */
typedef uint8_t Reagent;                /* index into the reagent counters */
typedef uint8_t ItemFlags;              /* ItemType.flags */
typedef uint8_t SteedType;              /* party horses */
typedef uint8_t HeroIndex;              /* Hero slot order in heroes[] */
typedef uint8_t RoomStateFlags;         /* room_state_flags */
typedef uint8_t FieldBattle;            /* field_battle_flag */
typedef uint8_t ScreenModeFlags;        /* screen_mode_flags */
typedef uint8_t PointerButtons;         /* pointer_button_state */
typedef uint8_t PointerKeys;            /* pointer_key_bits, same order as pointer_key_scancodes */
typedef uint8_t DiskOperation;          /* disk_operation; written only */
typedef uint16_t ItemCategory;          /* get_item_category; equals the equipment slot */
typedef uint8_t EquipSlot;              /* index into HeroRecord.equipment */
typedef uint8_t SoundEffect;            /* play_sound_effect; only the numbers proven by their callers */
typedef uint8_t Song;                   /* active_song bits 0-2, bit number in songs_known */
typedef uint8_t OccupancyCode;          /* occupancy_map; 80h+n fixture n, f0h+n actor n */
typedef uint8_t CommandResult;          /* AH of the hero command handlers */
typedef uint8_t PathStatus;             /* result of the path search */
typedef uint8_t TriggerType;            /* RoomTrigger opcode, bits 0-5; 26 handlers at DS:721a, higher values do nothing */
typedef uint8_t PresentFlags;           /* present_flags */
typedef uint8_t PickupResult;           /* result of pick_up_floor_item */
typedef uint16_t Side;                  /* side of a room, index into the exit tables (same order as Facing) */
typedef uint16_t ActionIndex;           /* bit number in HeroRecord.action_mode */
typedef uint8_t Rune;                   /* spell runes; 04h and up are effects; ffh ends a rune list */
typedef uint8_t DriverTune;             /* tune number of S00 (SongNumber there); the driver mailbox gets number + 1. Entries of song_tune_map, argument of play_music */
typedef uint8_t DriverSound;            /* effect number of S00 (SongNumber there); the driver mailbox gets number + 1. Entries of sound_effect_map */
typedef uint16_t SiteId;                /* site number; name = word 46h+n */
typedef uint8_t SiteByte;               /* site number; name = word 46h+n */
typedef uint16_t SceneId;               /* scene picture and menu; file PACS\A0n.PAC */
typedef uint8_t SceneByte;              /* scene picture and menu; file PACS\A0n.PAC */
typedef uint16_t DungeonId;             /* dungeon_index */
typedef uint16_t QuestStage;            /* quest_stage: bits 0-6 the task of the moment, set by the code or by a type 10h trigger */
typedef uint8_t TownCommand;            /* command of the town screens; keys and mouse lines are translated to it */
typedef uint8_t Weekday;                /* weekday; name = word 67h+n */
typedef uint8_t Word;                   /* index into word_list (find_word) */
typedef uint8_t Item;                   /* item number, index into item_defs; name taken from its two item_word_list indices */
typedef uint8_t ItemSpell;              /* built-in rune programs of items, index into item_spell_ptrs (ItemType.param & 1fh) */

typedef struct BiosCommArea BiosCommArea;
typedef struct FarVector FarVector;
typedef union ActorOrder ActorOrder;
typedef struct Cell Cell;
typedef struct Actor Actor;
typedef struct Monster Monster;
typedef struct LockedDoor LockedDoor;
typedef struct CombatScratch CombatScratch;
typedef struct WeaponStats WeaponStats;
typedef struct HeroRecord HeroRecord;
typedef struct MonsterStats MonsterStats;
typedef struct ItemType ItemType;
typedef struct MissilePayload MissilePayload;
typedef struct RoomObject RoomObject;
typedef struct TemplateObject TemplateObject;
typedef struct RoomTemplate RoomTemplate;
typedef struct SoundMailbox SoundMailbox;
typedef struct MissileEntry MissileEntry;
typedef struct NumberField NumberField;
typedef struct ExperienceGoldLine ExperienceGoldLine;
typedef struct StatisticsText StatisticsText;
typedef struct PointerRowTandy PointerRowTandy;
typedef struct PointerRowCga PointerRowCga;
typedef struct PointerSaveUnder PointerSaveUnder;
typedef struct CharacterNameLine CharacterNameLine;
typedef struct LevelLine LevelLine;
typedef struct MapTownLine MapTownLine;
typedef struct MapLevelLine MapLevelLine;
typedef struct PointerKeyState PointerKeyState;
typedef union DriverPointer DriverPointer;
typedef struct HeroStatView HeroStatView;
typedef struct DrawEntry DrawEntry;
typedef struct TextWindow TextWindow;
typedef struct HeroBlock HeroBlock;
typedef struct DamagePopup DamagePopup;
typedef struct ScreenXY ScreenXY;
typedef struct HitMessage HitMessage;
typedef struct LuckMessage LuckMessage;
typedef struct OutOfLuckMessage OutOfLuckMessage;
typedef struct Inscription Inscription;
typedef struct ItemCategoryRange ItemCategoryRange;
typedef struct RoomTrigger RoomTrigger;
typedef struct Pixels3 Pixels3;
typedef struct FloorRecord FloorRecord;
typedef struct FloorItem FloorItem;
typedef struct FloorPile FloorPile;
typedef struct TileProperty TileProperty;
typedef struct HudPart HudPart;
typedef struct InitialItem InitialItem;
typedef union SideOrObject SideOrObject;
typedef struct AdjoiningSearch AdjoiningSearch;
typedef struct PlanarWords PlanarWords;
typedef struct PlanarBytes PlanarBytes;
typedef struct Pixels4 Pixels4;
typedef struct MaskRow32 MaskRow32;
typedef struct ColourMap ColourMap;
typedef struct ObjectFrame ObjectFrame;
typedef struct SpellProgram SpellProgram;
typedef struct SpellPower SpellPower;
typedef struct SpellNode SpellNode;
typedef struct ContinuousSpell ContinuousSpell;
typedef struct EffectFlash EffectFlash;
typedef struct MixingPart MixingPart;
typedef struct IconButton IconButton;
typedef struct HotArea HotArea;
typedef struct GridXY GridXY;
typedef union GridCell GridCell;
typedef struct SiteShops SiteShops;
typedef struct TextField TextField;
typedef struct DungeonEntry DungeonEntry;
typedef struct MapMob MapMob;
typedef struct SceneHeader SceneHeader;
typedef struct SceneFrameRect SceneFrameRect;
typedef struct ActiveAnim ActiveAnim;
typedef struct AttributePair AttributePair;
typedef struct HeroTrainingView HeroTrainingView;
typedef struct SceneBorderColours SceneBorderColours;

/* at 0000:04F0, shared by all programs */
struct BiosCommArea {  /* 0x8 bytes */
    VideoType video_type;             /* +00 0=CGA 2=Tandy 6=EGA 7=VGA (mode 0Dh), 8 = MCGA mode 13h accepted by LEGGO but never set by INTRO; FFh = INTRO check failed (LBOOT exits) */
    LocatorType locator;              /* +01 0=keyboard 1=mouse */
    SoundType sound_type;             /* +02 0=AdLib(S00) 1=Roland MT-32(S00) 2=speaker (LEGGO fallback when memory is short) 3=speaker/other or Roland init failed, 4=none */
    uint8_t saved_video_mode;         /* +03 BIOS mode before INTRO, restored by LEGGO */
    Segment save_segment;            /* +04 0xF00-paragraph block allocated by LBOOT: first word ABCDh = show menu; 1F 2E 3D 4C = a saved game was loaded; else SELECT character block */
    POLLED(uint16_t) tick_countdown;          /* +06 decremented to 0 by LBOOT's timer ISR at 54.6 Hz */
};
/* real-mode far pointer or interrupt vector whose halves are used one by one */
struct FarVector {  /* 0x4 bytes */
    Offset offset;                  /* +00  */
    Segment segment;                 /* +02  */
};

union ActorOrder {
    ActionBits action_mode;
    NEAR_PTR(MonsterStats) monster;
};
/* cell of the 10x10 room, handled as one word */
struct Cell {  /* 0x2 bytes */
    uint8_t x;                        /* +00 column 0-9; bit7 = not on the map yet */
    uint8_t y;                        /* +01 row 0-9; bit7 = dead or absent */
};
/* First 10h bytes of hero records and whole monster record (see Monster) */
struct Actor {  /* 0x10 bytes */
    Cell cell;                        /* +00 x bit7 = still entering, not on map; y bit7 = dead/removed */
    Cell target;                      /* +02 destination, x ff none */
    ActorAction action;               /* +04 ff idle, 0 walking, low nibble 1-12 combat action, high nibble frame */
    uint8_t sprite_frame;             /* +05 (0-3 idle dir, 4-13h walk (dir+1)*4+phase, 14h+dir*5+n action) */
    uint16_t path_hi;                 /* +06 16 2-bit directions in path_hi:path_lo, next step in the top bits */
    uint16_t path_lo;                 /* +08 while a hero aims a spell: low byte power, high byte spell slot (bit7 item spell) */
    uint8_t path_steps_left;          /* +0a (ff no path) */
    uint8_t delay;                    /* +0b (frames until next action, ff frozen/not present) */
    Facing facing;                    /* +0c 0-3 */
    ActorFlags flags;                 /* +0d 01 haste, 02 regeneration (monster: spell caster), 04 hidden (monster: phantom, blinks), 08 may teleport, 10 antimage, 20 berserk (monster: erratic targets), 40 hero aiming spell / monster charmed, 80 monster turned back at a locked exit */
    ActorOrder order;                 /* +0e pending command bits 0 push,1 take,2 look,3 open,4 shut,5 class ability,7 attack,6/8/9 other buttons; monsters: near pointer to MonsterStats */
};
/* Actor record of a monster (monster_actors) */
struct Monster {  /* 0x10 bytes */
    Cell cell;                        /* +00 x bit7 = still entering, y bit7 = dead/removed */
    Cell target;                      /* +02 destination, x ff none */
    ActorAction action;               /* +04  */
    uint8_t sprite_frame;             /* +05  */
    uint16_t path_hi;                 /* +06  */
    uint16_t path_lo;                 /* +08  */
    uint8_t path_steps_left;          /* +0a ff no path */
    uint8_t delay;                    /* +0b frames until next action, ff frozen */
    Facing facing;                    /* +0c  */
    MonsterFlags flags;               /* +0d  */
    NEAR_PTR(MonsterStats) stats;              /* +0e  */
};
/* Locked door */
struct LockedDoor {  /* 0x4 bytes */
    uint8_t dungeon_level;            /* +00 dungeon<<4 OR level */
    uint8_t room;                     /* +01  */
    uint8_t cell_xy;                  /* +02  */
    uint8_t key;                      /* +03 id (item-85h), 7f unopenable, ff unlocked */
};
/* at SS:0000 (1ca3:0000), addressed with BP=0 */
struct CombatScratch {  /* 0x10 bytes */
    uint16_t damage;                  /* +00 final damage, 0 = miss */
    int16_t attack;                   /* +02 attack score */
    int16_t defence;                  /* +04 defence score */
    uint8_t damage_die;               /* +06 attacker weapon die */
    uint8_t gap_07[1];                /* +07  */
    uint8_t level_term;               /* +08 attacker */
    uint8_t strength;                 /* +09 attacker */
    uint8_t flat_damage;              /* +0a attacker weapon */
    uint8_t attacker_parry;           /* +0b attacker weapon parry, written only */
    uint8_t parry;                    /* +0c defender weapon parry */
    uint8_t armour;                   /* +0d defender */
    uint8_t attacker_index;           /* +0e 0-3 hero, 4-0b monster, >=0c other */
    uint8_t target_index;             /* +0f same coding, ff none */
};
/* weapon items 42h-5ch */
struct WeaponStats {  /* 0x4 bytes */
    uint8_t damage_die;               /* +00  */
    uint8_t flat_damage;              /* +01 bit7 = can backstab (daggers, Stealth/Death/Crystal Blade) */
    uint8_t to_hit;                   /* +02  */
    uint8_t parry;                    /* +03  */
};
/* Hero (monster figures share +00..+0f) */
struct HeroRecord {  /* 0x80 bytes */
    Cell cell;                        /* +00 x bit7 just entered/not placed, y bit7 dead or absent */
    Cell target;                      /* +02 destination, x ff none */
    ActorAction action;               /* +04 ff idle, 0 walking, low nibble 1-12 combat action, high nibble frame */
    uint8_t sprite_frame;             /* +05 14h+5*facing = casting pose */
    uint16_t path_hi;                 /* +06 see Actor */
    uint8_t queued_power;             /* +08 power of an aimed item spell */
    uint8_t queued_spell;             /* +09 prepared slot, or 80h OR ItemSpell */
    uint8_t path_steps_left;          /* +0a ff no path */
    uint8_t delay;                    /* +0b frames until next action, 0 ready, ff waiting for cast or not in the room */
    Facing facing;                    /* +0c 0 N 1 E 2 S 3 W */
    ActorFlags flags;                 /* +0d bit0 haste, bit1 regeneration, bit2 hidden, bit3 teleport, bit4 antimage, bit5 rage, bit6 aiming a spell (monster: thrall) */
    ActorOrder order;                 /* +0e bits 0 push,1 take,2 look,3 open,4 shut,5 class action,6 use off-hand,7 weapon,8 use selected item,9 call party (monster figure: pointer to MonsterStats) */
    uint8_t armour;                   /* +10  */
    uint8_t armour_base;              /* +11  */
    uint8_t strength;                 /* +12  */
    uint8_t strength_base;            /* +13  */
    uint8_t intelligence;             /* +14  */
    uint8_t intelligence_base;        /* +15  */
    uint8_t speed;                    /* +16  */
    uint8_t speed_base;               /* +17  */
    uint8_t dexterity;                /* +18  */
    uint8_t dexterity_base;           /* +19  */
    uint8_t constitution;             /* +1a above 12 weakens spells on the hero */
    uint8_t constitution_base;        /* +1b  */
    uint8_t luck;                     /* +1c  */
    uint8_t luck_max;                 /* +1d  */
    uint16_t defence_bonus;           /* +1e  */
    uint16_t attack_bonus;            /* +20  */
    uint16_t hp;                      /* +22  */
    uint16_t hp_max;                  /* +24  */
    Item inventory[16];               /* +26 item numbers, 0 empty */
    uint8_t equipment[9];             /* +36 inventory index per slot, ff none; slot 6 weapon (+3c), 7 off-hand (+3d), 8 instrument (+3e) */
    uint8_t held_index;               /* +3f inventory index picked up in the inventory screen */
    uint8_t selected_slot;            /* +40 equipment slot shown as quick item */
    uint8_t level;                    /* +41  */
    uint16_t gold_lo;                 /* +42  */
    uint16_t gold_hi;                 /* +44  */
    uint16_t experience_lo;           /* +46 shown divided by 8 */
    uint16_t experience_hi;           /* +48  */
    HeroClass hero_class;             /* +4a 0 Berserker 1 Runemaster 2 Troubadour 3 Assassin */
    uint8_t health_level;             /* +4b cached heads 0-9 */
    uint8_t misc_flags;               /* +4c bit7 invulnerable cheat, bit4 alternate portrait set */
    uint8_t gap_4d[51];               /* +4d  */
};
/* Node pointed to by monster figure +0e */
struct MonsterStats {  /* 0x10 bytes */
    uint16_t hp;                      /* +00  */
    uint8_t level;                    /* +02  */
    uint8_t prey;                     /* +03 hero number, bit7 none */
    uint8_t controller;               /* +04 hero that thralled it, ff none */
    uint8_t speed;                    /* +05  */
    uint8_t sprite_bank;              /* +06 index into DS:0272 */
    uint8_t colour_map;               /* +07  */
    Item carried_item;                /* +08 ff none, dropped on death */
    uint8_t entered_room;             /* +09 ff after the step into the room, 0 = turned back in the doorway */
    uint8_t type_flags;               /* +0a bit7 set: can be paralysed/disrupted and takes full lethal spell damage; 0 = boss */
    uint8_t paralysing_hero;          /* +0b hero that gets half of the experience while the monster is paralysed, ff none */
    uint16_t hp_max;                  /* +0c  */
    uint8_t gap_0e[2];                /* +0e  */
};
/* Item definition, DS:61c0+8*n */
struct ItemType {  /* 0x8 bytes */
    uint8_t icon;                     /* +00  */
    uint8_t colour_map;               /* +01  */
    uint8_t name_word1;               /* +02 item_word_list index */
    uint8_t name_word2;               /* +03  */
    ItemFlags flags;                  /* +04 bits0-3 class may not use it, bits4-5 type 10h stat bonus/20h casts spell/30h special power, bits6-7 spell power +16 each */
    uint8_t param;                    /* +05 type 10h: bits0-2 stat, bits3-7 bonus; type 20h: bits0-4 ItemSpell; type 30h: bits0-4 index of item_power_handlers; bits5-7 charges (0 = unlimited, 1 = single use, else 20 percent wear per use) */
    uint8_t quick_icon;               /* +06  */
    uint8_t quick_colour_map;         /* +07 bit7 none */
};
/* missile_payload entry */
struct MissilePayload {  /* 0x4 bytes */
    uint16_t target_cell;             /* +00 FFFF none */
    uint8_t power;                    /* +02  */
    uint8_t caster;                   /* +03  */
};
/* Door or fixture in the room */
struct RoomObject {  /* 0x4 bytes */
    uint8_t cell_xy;                  /* +00 packed (x<<4)+y */
    uint8_t gfx;                      /* +01 displayed type, bit7 = flipped/other axis */
    uint8_t gfx_other;                /* +02 real/next type; doors 1 open, 2-4 plain, >=4c locked = type+4a; fixtures 36/37 plaque, 38-4b lever */
    uint8_t state;                    /* +03 doors: low nibble 0 shut, 1-7 opening, 8 open, 9-15 closing */
};
/* object of a room template; a zero word ends the list */
struct TemplateObject {  /* 0x2 bytes */
    uint8_t cell_xy;                  /* +00 packed (x<<4)+y */
    uint8_t gfx;                      /* +01 type, bit7 = flipped */
};
/* Fixed room of the current level */
struct RoomTemplate {  /* 0x80 bytes */
    uint8_t tiles[100];               /* +00 y*10+x */
    TemplateObject objects[14];       /* +64 a zero word ends the list */
};
/* Start of an R4x.PAC driver (sound types 2 and 3), written instead of calling it */
struct SoundMailbox {  /* 0xe bytes */
    uint8_t gap_00[4];                /* +00  */
    uint8_t init_entry;               /* +04 far entry for init and shutdown */
    uint8_t gap_05[3];                /* +05  */
    uint16_t music_number;            /* +08 tune+1, 0ffh stops */
    uint8_t effect_number;            /* +0a driver sound+1 */
    uint8_t stop_effect;              /* +0b ff stops */
    uint8_t gap_0c[2];                /* +0c  */
};
/* missile_list entry */
struct MissileEntry {  /* 0x2 bytes */
    uint8_t cell_xy;                  /* +00 packed (x<<4)+y */
    uint8_t motion;                   /* +01 bit7 half step, bits 4-6 direction, low nibble missile_spell_nodes index */
};
/* Operand of text code f7 */
struct NumberField {  /* 0x4 bytes */
    uint8_t number_hi;                /* +00  */
    uint8_t blanks;                   /* +01 bits 16-23.. of the number; bit7 and bit6 replace leading digits by blanks */
    uint16_t number_lo;               /* +02  */
};
/* txt_experience_gold_line */
struct ExperienceGoldLine {  /* 0x2c bytes */
    uint8_t gap_00[20];               /* +00  */
    uint16_t experience_hi;           /* +14  */
    uint16_t experience_lo;           /* +16  */
    uint8_t gap_18[14];               /* +18  */
    uint16_t gold_hi;                 /* +26  */
    uint16_t gold_lo;                 /* +28  */
    uint8_t gap_2a[2];                /* +2a  */
};
/* txt_statistics; the numbers are placed by stat_display_layout */
struct StatisticsText {  /* 0xa9 bytes */
    uint8_t gap_00[43];               /* +00  */
    char armour_sign;                 /* +2b  */
    uint8_t gap_2c[1];                /* +2c  */
    uint8_t armour_hi;                /* +2d  */
    uint8_t armour_blanks;            /* +2e  */
    uint8_t armour_value;             /* +2f  */
    uint8_t gap_30[121];              /* +30  */
};
/* one row of the mouse pointer, 10 pixels of 4 bits */
struct PointerRowTandy {  /* 0x5 bytes */
    uint16_t left;                    /* +00  */
    uint16_t middle;                  /* +02  */
    uint8_t right;                    /* +04  */
};
/* one row of the mouse pointer, 12 pixels of 2 bits */
struct PointerRowCga {  /* 0x3 bytes */
    uint16_t left;                    /* +00  */
    uint8_t right;                    /* +02  */
};
/* screen contents under the mouse pointer */
struct PointerSaveUnder {  /* 0x82 bytes */
    Offset screen_offset;           /* +00  */
    uint8_t pixels[128];              /* +02 rows of the video type; EGA 4 planes of 16 words */
};
/* txt_character_name_line, text of the inventory header */
struct CharacterNameLine {  /* 0xc bytes */
    uint8_t gap_00[7];                /* +00  */
    uint8_t first_name_word;          /* +07  */
    uint8_t last_name_word;           /* +08  */
    uint8_t gap_09[1];                /* +09  */
    uint8_t home_word;                /* +0a  */
    uint8_t gap_0b[1];                /* +0b  */
};
/* txt_level_line */
struct LevelLine {  /* 0x14 bytes */
    uint8_t gap_00[16];               /* +00  */
    uint8_t level;                    /* +10  */
    uint8_t gap_11[3];                /* +11  */
};
/* txt_map_town_name */
struct MapTownLine {  /* 0xa bytes */
    uint8_t gap_00[1];                /* +00  */
    uint8_t column;                   /* +01  */
    uint8_t gap_02[5];                /* +02  */
    uint8_t town_word;                /* +07  */
    uint8_t gap_08[2];                /* +08  */
};
/* txt_map_level */
struct MapLevelLine {  /* 0xb bytes */
    uint8_t gap_00[9];                /* +00  */
    uint8_t digit;                    /* +09  */
    uint8_t gap_0a[1];                /* +0a  */
};
/* pointer keys, updated by INT 9 and read as one word by poll_pointer_input */
struct PointerKeyState {  /* 0x2 bytes */
    PointerKeys now;                  /* +00 keys down */
    PointerKeys previous;             /* +01 keys down at the last poll */
};

union DriverPointer {
    FAR_PTR(SoundMailbox) mailbox;
    FarVector half;
};
/* HeroRecord with its attributes +10..+1d as bytes, for code that picks one by byte offset */
struct HeroStatView {  /* 0x80 bytes */
    uint8_t actor_part[16];           /* +00 first 10h bytes, see Actor */
    uint8_t stat_bytes[14];           /* +10 current and base value in turn: armour, strength, intelligence, speed, dexterity, constitution, luck */
    uint16_t defence_bonus;           /* +1e  */
    uint16_t attack_bonus;            /* +20  */
    uint16_t hp;                      /* +22  */
    uint16_t hp_max;                  /* +24  */
    Item inventory[16];               /* +26  */
    uint8_t equipment[9];             /* +36 inventory index per EquipSlot, ff none */
    uint8_t held_index;               /* +3f  */
    uint8_t gap_40[10];               /* +40  */
    HeroClass hero_class;             /* +4a  */
    uint8_t gap_4b[53];               /* +4b  */
};
/* draw_list entry */
struct DrawEntry {  /* 0x2 bytes */
    uint8_t cell_xy;                  /* +00 x<<4 or y */
    uint8_t id;                       /* +01 10h+ effect flash, 40h+ continuous spell, 50h+ missile, f0-f3 hero, f4-fb monster */
};
/* framed text window; the text follows, ended by ff */
struct TextWindow {  /* 0x4 bytes */
    uint8_t columns;                  /* +00 width in 8 pixel units */
    uint8_t rows;                     /* +01 height */
    uint8_t column;                   /* +02 left edge, counted from 1 */
    uint8_t row;                      /* +03 top edge, counted from 1 */
};
/* address 80h*hero_index in DS: the record starts 4 bytes later */
struct HeroBlock {  /* 0x84 bytes */
    uint16_t before[2];               /* +00  */
    HeroRecord hero;                  /* +04  */
};
/* damage_popups entry */
struct DamagePopup {  /* 0x4 bytes */
    uint16_t damage;                  /* +00 last damage */
    int16_t timer;                    /* +02 frames left */
};

struct ScreenXY {  /* 0x4 bytes */
    uint16_t x;                       /* +00  */
    uint16_t y;                       /* +02  */
};
/* msg_hits_for */
struct HitMessage {  /* 0x7 bytes */
    uint8_t name_word;                /* +00  */
    uint8_t verb_word;                /* +01  */
    uint8_t for_text[2];              /* +02 word "for", then a number */
    uint16_t damage;                  /* +04  */
    uint8_t end;                      /* +06  */
};
/* msg_luck_save */
struct LuckMessage {  /* 0x8 bytes */
    uint8_t name_word;                /* +00  */
    uint8_t text[5];                  /* +01  */
    uint8_t dodge_word;               /* +06  */
    uint8_t end;                      /* +07  */
};
/* msg_out_of_luck */
struct OutOfLuckMessage {  /* 0x9 bytes */
    uint8_t name_word;                /* +00  */
    uint8_t text[8];                  /* +01  */
};
/* room_inscriptions entry; a level with bit7 ends the list */
struct Inscription {  /* 0x4 bytes */
    uint8_t level;                    /* +00  */
    uint8_t room;                     /* +01  */
    uint8_t cell_xy;                  /* +02  */
    uint8_t text_index;               /* +03 into inscription_offsets */
};

struct ItemCategoryRange {  /* 0x2 bytes */
    Item first_item;                  /* +00  */
    uint8_t last_index;               /* +01 number of items - 1 */
};
/* Room script trigger, dispatched at 3b2c */
struct RoomTrigger {  /* 0x8 bytes */
    uint8_t dungeon_level;            /* +00 dungeon<<4 plus level */
    uint8_t room;                     /* +01 room template */
    uint8_t cell_xy;                  /* +02 packed (x<<4)+y */
    TriggerType opcode;               /* +03 0-19h, 3fh dormant; bit6 one-shot, bit7 spent (list ends with a byte >=80) */
    uint8_t args[4];                  /* +04  */
};
/* 16 pixels of a 3-plane picture; colour 0 transparent, 1 outline, 2-7 through the colour map */
struct Pixels3 {  /* 0x6 bytes */
    uint16_t plane0;                  /* +00  */
    uint16_t plane1;                  /* +02  */
    uint16_t plane2;                  /* +04  */
};
/* Items lying in one room; FloorPile records follow. The current room is the last record of floor_items_db */
struct FloorRecord {  /* 0x4 bytes */
    uint8_t map_xy;                   /* +00 x<<4 OR y */
    uint8_t dungeon_level;            /* +01 dungeon<<4 OR level, f0 battlefield */
    uint16_t size;                    /* +02 bytes, header included */
};

struct FloorItem {  /* 0x2 bytes */
    uint8_t item;                     /* +00  */
    uint8_t count;                    /* +01  */
};
/* Items on one cell */
struct FloorPile {  /* 0x4 bytes */
    uint8_t cell_xy;                  /* +00  */
    uint8_t last_entry;               /* +01 number of entries-1 */
    FloorItem first_item;             /* +02 more entries follow */
};
/* tile_property_table entry */
struct TileProperty {  /* 0x2 bytes */
    uint8_t graphic;                  /* +00 bits 0-6 shape number in floor_shapes, bit7 = solid */
    uint8_t colour_map;               /* +01 bits 0-6 colour map, ff = random by room seed (788a); bit7 set but not ff = void walls beside it stay closed (5556) */
};
/* part of a HUD object */
struct HudPart {  /* 0x4 bytes */
    uint8_t image;                    /* +00 bit7 = mirrored */
    uint16_t x;                       /* +01  */
    uint8_t y;                        /* +03  */
};
/* item lying in a dungeon at the start of a game; list at DS:3b76, ended by a byte with bit7 */
struct InitialItem {  /* 0x4 bytes */
    uint8_t dungeon_level;            /* +00 dungeon<<4 OR level */
    uint8_t map_xy;                   /* +01 x<<4 OR y */
    uint8_t cell_xy;                  /* +02  */
    uint8_t item;                     /* +03  */
};

union SideOrObject {
    uint16_t side;
    NEAR_PTR(TemplateObject) object;
};
/* AdjoiningDoor while it is being built: BX holds first the side number, then the object */
struct AdjoiningSearch {  /* 0x4 bytes */
    SideOrObject at;                  /* +00  */
    uint8_t template_no;              /* +02  */
    bool8 not_found;                  /* +03  */
};
/* one 320x200 4-plane buffer (segment 4176 or the work buffer) seen from a word inside plane 0 */
struct PlanarWords {  /* 0x7d00 bytes */
    uint16_t plane0[4000];            /* +00  */
    uint16_t plane1[4000];            /* +1f40  */
    uint16_t plane2[4000];            /* +3e80  */
    uint16_t plane3[4000];            /* +5dc0  */
};
/* same buffer seen from a byte inside plane 0 */
struct PlanarBytes {  /* 0x7d00 bytes */
    uint8_t plane0[8000];             /* +00  */
    uint8_t plane1[8000];             /* +1f40  */
    uint8_t plane2[8000];             /* +3e80  */
    uint8_t plane3[8000];             /* +5dc0  */
};
/* 16 pixels of a 4-plane picture */
struct Pixels4 {  /* 0x8 bytes */
    uint16_t plane0;                  /* +00  */
    uint16_t plane1;                  /* +02  */
    uint16_t plane2;                  /* +04  */
    uint16_t plane3;                  /* +06  */
};
/* 32-pixel wide mask row, 0 bits are cleared */
struct MaskRow32 {  /* 0x4 bytes */
    uint16_t left;                    /* +00  */
    uint16_t right;                   /* +02  */
};
/* logical colours for source colours 2-7 of a 3-plane picture */
struct ColourMap {  /* 0x6 bytes */
    uint8_t colours[6];               /* +00  */
};
/* 29f4:0000, door or fixture picture (F?.PAC) */
struct ObjectFrame {  /* 0x4 bytes */
    uint8_t image_a;                  /* +00 image number, ff none */
    uint8_t image_b;                  /* +01 second image to the right, ff none */
    uint8_t flags;                    /* +02 bit7 = stops missiles */
    uint8_t animation;                /* +03 low nibble = object_cycle_frames sequence, 0 = still */
};
/* 16-byte node of a missile or continuous spell */
struct SpellProgram {  /* 0x10 bytes */
    int8_t refs_minus_1;              /* +00 entries that use the program minus 1; freed when it goes negative */
    Rune runes[15];                   /* +01  */
};
/* the same node while it is free */
struct SpellNode {  /* 0x10 bytes */
    NEAR_PTR(SpellNode) next;         /* +00 next free node */
    uint8_t gap_02[14];               /* +02  */
};
/* power and caster of a continuous spell */
struct SpellPower {  /* 0x2 bytes */
    uint8_t power;                    /* +00  */
    uint8_t caster;                   /* +01  */
};
/* continuous_spell_list entry */
struct ContinuousSpell {  /* 0x2 bytes */
    uint8_t cell_xy;                  /* +00 x<<4 or y */
    uint8_t slot;                     /* +01 index of continuous_spell_nodes */
};
/* effect_flashes entry */
struct EffectFlash {  /* 0x2 bytes */
    uint8_t cell_xy;                  /* +00 x<<4 or y */
    uint8_t frame;                    /* +01 colour nibble, frame nibble */
};
/* body part of the figure in the mixing screen */
struct MixingPart {  /* 0x3 bytes */
    uint8_t sprite;                   /* +00 index of mixing_sprite_sizes */
    uint8_t x;                        /* +01  */
    uint8_t y;                        /* +02  */
};
/* button icon */
struct IconButton {  /* 0x2 bytes */
    uint8_t colour_map;               /* +00  */
    uint8_t icon;                     /* +01  */
};
/* mouse rectangle */
struct HotArea {  /* 0x8 bytes */
    uint16_t x0;                      /* +00  */
    uint16_t x1;                      /* +02 exclusive */
    uint16_t y0;                      /* +04  */
    uint16_t y1;                      /* +06 exclusive */
};
/* cell of the 16x16 overland grid */
struct GridXY {  /* 0x2 bytes */
    uint8_t x;                        /* +00  */
    uint8_t y;                        /* +01  */
};

union GridCell {
    uint16_t xy;
    GridXY each;
};
/* shop scenes of a site; option n of its menu loads slot n */
struct SiteShops {  /* 0x4 bytes */
    SceneByte shop[4];                /* +00 SCENE_NOT_LOADED ends */
};
/* input_text_field: cursor code followed by the edited text */
struct TextField {  /* 0x4 bytes */
    TextCode code;                    /* +00 TXT_CURSOR */
    uint8_t column;                   /* +01  */
    uint8_t row;                      /* +02  */
    char text[1];                     /* +03 max_length characters, then TXT_END */
};
/* dungeon_entry_table entry */
struct DungeonEntry {  /* 0x4 bytes */
    uint8_t start_level;              /* +00  */
    uint8_t room;                     /* +01 x<<4 OR y */
    uint8_t party_cell;               /* +02 x<<4 OR y */
    uint8_t level_xor;                /* +03 level direction XOR */
};
/* overland moving unit; 17 records at DS:0378 (party, 8 patrols, 8 armies) */
struct MapMob {  /* 0x18 bytes */
    uint16_t x;                       /* +00  */
    uint16_t y;                       /* +02  */
    uint16_t target_x;                /* +04  */
    uint16_t target_y;                /* +06  */
    GridCell grid;                    /* +08  */
    GridCell dest;                    /* +0a x = ff none */
    uint8_t unused_0c;                /* +0c never accessed here */
    int8_t strength;                  /* +0d 0..7f, negative = inactive */
    uint16_t route[3];                /* +0e 16 three-bit directions, next in top bits of +0e */
    int8_t steps_left;                /* +14 (negative none) */
    uint8_t speed;                    /* +15 in 1/32 pixel per frame */
    uint8_t move_accumulator;         /* +16 0..1f */
    int8_t wait_timer;                /* +17 frames to arrival or battle round, negative none */
};
/* unpacked A0x.PAC scene at [068d]:0, big-endian words */
struct SceneHeader {  /* 0xe bytes */
    Offset frame_offsets;           /* +00 (relative to pictures) */
    uint16_t pictures;                /* +02 (background first, 96 rows x 20 bytes x 4 planes) */
    uint16_t start_chance;            /* +04 (32 bytes, starts when below rand byte) */
    Offset script_offsets;          /* +06  */
    uint16_t frame_rects;             /* +08  */
    uint16_t exclusion_masks;         /* +0a (4 bytes per animation) */
    uint16_t initial_animations;      /* +0c  */
};
/* placement of animation frame n at frame_rects+8*(n-1); big-endian words */
struct SceneFrameRect {  /* 0x8 bytes */
    uint8_t width_high;               /* +00 always 0 when used: only the low byte is read */
    uint8_t width_words_minus_1;      /* +01  */
    uint8_t height_high;              /* +02  */
    uint8_t height_minus_1;           /* +03  */
    uint16_t x;                       /* +04 big-endian, relative to the picture at 16,16 */
    uint16_t y;                       /* +06 big-endian */
};
/* active_anims entry; list ended by anim_id ffff */
struct ActiveAnim {  /* 0x4 bytes */
    uint16_t anim_id;                 /* +00  */
    uint16_t script_pos;              /* +02  */
};
/* one hero attribute */
struct AttributePair {  /* 0x2 bytes */
    uint8_t current;                  /* +00  */
    uint8_t base;                     /* +01  */
};
/* HeroRecord with its attributes +10..+1d as an array, for code that picks an attribute by number (0 armour, 1 strength, 2 intelligence, 3 speed, 4 dexterity, 5 constitution, 6 luck) */
struct HeroTrainingView {  /* 0x80 bytes */
    uint8_t gap_00[16];               /* +00  */
    AttributePair attributes[7];      /* +10  */
    uint8_t gap_1e[4];                /* +1e  */
    uint16_t hp;                      /* +22  */
    uint16_t hp_max;                  /* +24  */
    uint8_t gap_26[27];               /* +26  */
    uint8_t level;                    /* +41  */
    uint16_t gold_lo;                 /* +42  */
    uint16_t gold_hi;                 /* +44  */
    uint8_t gap_46[6];                /* +46  */
    uint8_t misc_flags;               /* +4c  */
    uint8_t gap_4d[51];               /* +4d  */
};
/* colour maps of the picture frame of a scene */
struct SceneBorderColours {  /* 0x2 bytes */
    uint8_t outer;                    /* +00 index in border_colour_maps */
    uint8_t inner;                    /* +01  */
};
typedef uint16_t ImageOffset;  /* near offset of planar pixels in the segment DS holds at the call (usually 1ca3-relative graphics such as 29f4 or 1d47, not the 34bf data) */

#endif
