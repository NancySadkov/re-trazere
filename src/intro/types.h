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

typedef struct BiosCommArea BiosCommArea;
typedef struct FarVector FarVector;
typedef struct MachineFingerprint MachineFingerprint;
typedef struct ConfigTag ConfigTag;
typedef struct RomConfig RomConfig;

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
/* 12 bytes hashed into ROUTE= */
struct MachineFingerprint {  /* 0xc bytes */
    uint8_t bios_model;               /* +00 INT15h C0 table byte 2 */
    uint8_t bios_submodel;            /* +01 byte 3 */
    uint8_t bios_revision;            /* +02 byte 4 */
    uint8_t feature_flags;            /* +03 byte 5 AND FEh (only when table length > 6) */
    uint8_t bios_date_month;          /* +04  */
    uint8_t bios_date_day;            /* +05  */
    uint8_t bios_date_year;           /* +06 two digits */
    uint8_t disk_sectors_per_cluster; /* +07  */
    uint16_t disk_total_clusters;     /* +08  */
    uint16_t disk_bytes_per_sector;   /* +0a  */
};
/* name searched in LEGEND.CFG */
struct ConfigTag {  /* 0x7 bytes */
    uint8_t length;                   /* +00  */
    char text[6];                     /* +01 8 characters in tag_locator */
};
/* start of the INT 15h AH=C0h table */
struct RomConfig {  /* 0x6 bytes */
    uint16_t length;                  /* +00  */
    uint8_t model;                    /* +02  */
    uint8_t submodel;                 /* +03  */
    uint8_t revision;                 /* +04  */
    uint8_t features;                 /* +05  */
};

#endif
