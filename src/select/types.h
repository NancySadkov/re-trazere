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
typedef uint8_t SelectClass;            /* class and hero slot number of SELECT and SelectBlock (LEGGO's HeroClass differs) */
typedef uint8_t HeroChoice;             /* class_flags */
typedef uint8_t UiFlags;                /* ui_flags */
typedef uint8_t ButtonState;            /* button_state */
typedef uint8_t DirectionKeys;          /* held_direction_keys */
typedef uint16_t NumberFlags;           /* flags in the high word of a TXT_NUMBER value */

typedef struct BiosCommArea BiosCommArea;
typedef struct FarVector FarVector;
typedef struct ClassStats ClassStats;
typedef struct SelectBlock SelectBlock;
typedef struct StatModifiers StatModifiers;
typedef struct StatNumberText StatNumberText;
typedef struct EditField EditField;
typedef struct CharacterName CharacterName;
typedef struct CursorBackground CursorBackground;
typedef struct HotArea HotArea;
typedef struct TandyCursorRow TandyCursorRow;
typedef struct CgaCursorRow CgaCursorRow;
typedef struct HeldKeys HeldKeys;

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
/* 8 byte-sized stats, order used by SELECT and LEGGO */
struct ClassStats {  /* 0x8 bytes */
    uint8_t armour_bonus;             /* +00 shown as Ac = 10 - value */
    uint8_t strength;                 /* +01  */
    uint8_t intelligence;             /* +02  */
    uint8_t speed;                    /* +03  */
    uint8_t dexterity;                /* +04  */
    uint8_t constitution;             /* +05  */
    uint8_t luck;                     /* +06  */
    uint8_t hits;                     /* +07  */
};
/* Block at segment [0000:04F4] handed to LEGGO (FUN 1000:01a1) for a new game */
struct SelectBlock {  /* 0x9c bytes */
    uint8_t class_flags[4];           /* +00 order Berserker Troubadour Assassin Runemaster: bits 0-3 earth/fire/air/water, 10h female, 80h ignored */
    uint8_t stats[32];                /* +04 4 x ClassStats, element modifiers already applied */
    uint8_t names[120];               /* +24 4 x 30 bytes: FC 16 04 common FF rest FC 19 05 from FF; no valid FC end marker follows (SELECT bug) */
};
/* signed changes, same order as ClassStats */
struct StatModifiers {  /* 0x8 bytes */
    int8_t armour_bonus;              /* +00  */
    int8_t strength;                  /* +01  */
    int8_t intelligence;              /* +02  */
    int8_t speed;                     /* +03  */
    int8_t dexterity;                 /* +04  */
    int8_t constitution;              /* +05  */
    int8_t luck;                      /* +06  */
    int8_t hits;                      /* +07  */
};
/* one number in stat_number_text */
struct StatNumberText {  /* 0x8 bytes */
    TextCode cursor_code;             /* +00  */
    uint8_t col;                      /* +01  */
    uint8_t row;                      /* +02  */
    TextCode number_code;             /* +03  */
    NumberFlags value_high;           /* +04 high word: flags and value bits 16-29 */
    uint16_t value;                   /* +06  */
};
/* control-coded text of the line editor */
struct EditField {  /* 0x12 bytes */
    TextCode colour_code;             /* +00  */
    uint8_t colour;                   /* +01  */
    TextCode cursor_code;             /* +02  */
    uint8_t col;                      /* +03  */
    uint8_t row;                      /* +04  */
    char text[13];                    /* +05 up to 15 bytes in edit_rest_of_name, ends with FF */
};
/* 30-byte name */
struct CharacterName {  /* 0x1e bytes */
    TextCode cursor_code;             /* +00  */
    uint8_t col;                      /* +01  */
    uint8_t row;                      /* +02  */
    char text[27];                    /* +03 common name FF rest FC 19 05 from FF */
};
/* screen content under the pointer */
struct CursorBackground {  /* 0x82 bytes */
    Offset screen_offset;           /* +00  */
    uint16_t pixels[64];              /* +02 EGA: 4 planes x 16 rows; Tandy and CGA use the first 80 or 48 bytes */
};
/* mouse rectangle */
struct HotArea {  /* 0x8 bytes */
    uint16_t x0;                      /* +00  */
    uint16_t x1;                      /* +02 exclusive */
    uint16_t y0;                      /* +04  */
    uint16_t y1;                      /* +06 exclusive */
};
/* one row of a 16x16 Tandy cursor picture; the 80 bytes of mask follow the 80 bytes of colour */
struct TandyCursorRow {  /* 0x55 bytes */
    uint16_t colour_0;                /* +00  */
    uint16_t colour_1;                /* +02  */
    uint8_t colour_2;                 /* +04  */
    uint8_t gap_05[75];               /* +05  */
    uint16_t mask_0;                  /* +50  */
    uint16_t mask_1;                  /* +52  */
    uint8_t mask_2;                   /* +54  */
};
/* one row of a 24x16 CGA cursor picture; the 48 bytes of mask follow the 48 bytes of colour */
struct CgaCursorRow {  /* 0x33 bytes */
    uint16_t colour_0;                /* +00  */
    uint8_t colour_1;                 /* +02  */
    uint8_t gap_03[45];               /* +03  */
    uint16_t mask_0;                  /* +30  */
    uint8_t mask_1;                   /* +32  */
};
/* pointer keys, read as one word */
struct HeldKeys {  /* 0x2 bytes */
    DirectionKeys now;                /* +00  */
    DirectionKeys previous;           /* +01 held keys of the previous frame */
};

#endif
