/* The check number of the machine, ROUTE= in LEGEND.CFG: a check sum of BIOS date, machine type and size of the first hard disk. INTRO
   computes it again (src/intro/machine.c). Assembly in the original */
#include "setup.h"

#define INT_SYSTEM 0x15
#define ROM_DATE_SEGMENT 0xffff
#define MONTH_MAX 12
#define DAY_MAX 31
#define YEAR_MIN 70
#define YEAR_MAX 99
#define FEATURES_USED 0xfe
#define INT_CRITICAL_ERROR 0x24
#define BIOS_GET_CONFIG 0xc0
#define BIOS_CONFIG_SHORT 6             /* length of the table without the feature byte */
#define DOS_GET_DRIVE_INFO 0x1c         /* functions of int 21h */
#define DOS_IS_FIXED 0x4408
#define DOS_GET_PSP 0x62
#define PSP_ENVIRONMENT 0x2c
#define MEDIA_FIXED_DISK 0xf8
#define ENV_SCAN_BYTES 0x2000
#define ENV_PROGRAM_PATH_MIN 0x81
#define DRIVES_PER_MASK 16
#define CRC16_POLYNOMIAL 0xa001         /* reversed */

static struct {
    uint8_t bios_model, bios_submodel, bios_revision, features;
    char month, day, year;              /* of the BIOS */
    uint8_t sectors_per_cluster;
    uint16_t total_clusters, bytes_per_sector;
} fingerprint;
static uint16_t drive_mask_low, drive_mask_high;        /* A..P, Q..Z */
static int16_t scan_drive;              /* 1 = A */

/* int 24h while the drives are examined: ignore the error */
static void interrupt ignore_critical_error(uint16_t bp, uint16_t di, uint16_t si, uint16_t ds, uint16_t es, uint16_t dx, uint16_t cx, uint16_t bx, uint16_t ax)
{
    ax &= ~LOW_BYTE;                    /* AL 0: ignore */
}

#define TWO_DIGITS(p) (((p)[0] - '0') * 10 + (p)[1] - '0')

static void read_bios_date(void)
{
    char far *date = MK_FP(ROM_DATE_SEGMENT, 5);                  /* MM/DD/YY */

    fingerprint.month = TWO_DIGITS(date);
    fingerprint.day = TWO_DIGITS(date + 3);
    fingerprint.year = TWO_DIGITS(date + 6);
    if (fingerprint.month < 1 || fingerprint.month > MONTH_MAX || fingerprint.day < 1 || fingerprint.day > DAY_MAX
        || fingerprint.year < YEAR_MIN || fingerprint.year > YEAR_MAX)
        fingerprint.month = fingerprint.day = fingerprint.year = 0;
}

static void read_bios_model(void)
{
    union REGS regs;
    struct SREGS segregs;
    uint8_t far *table;

    segread(&segregs);
    regs.h.ah = BIOS_GET_CONFIG;
    int86x(INT_SYSTEM, &regs, &regs, &segregs);
    if (regs.x.cflag & 1) return;
    table = MK_FP(segregs.es, regs.x.bx);
    if (*(int16_t far *)table < BIOS_CONFIG_SHORT) return;
    if (*(int16_t far *)table > BIOS_CONFIG_SHORT) fingerprint.features = table[5] & FEATURES_USED;
    fingerprint.bios_revision = table[4];
    fingerprint.bios_submodel = table[3];
    fingerprint.bios_model = table[2];
}

/* Notes the drive of a path like C:\DOS in the masks */
static void add_drive_bit(char far *path)
{
    int16_t drive = path[0];

    if (drive < 'A') return;
    if (drive > 'Z') drive -= 'a' - 'A';
    if (drive > 'Z' || path[1] != ':') return;
    drive -= 'A';
    if (drive < DRIVES_PER_MASK) drive_mask_low |= drive < 0 ? 0 : 1 << drive;                  /* [ to ` give no bit */
    else drive_mask_high |= 1 << (drive - DRIVES_PER_MASK);
}

/* Counts the characters of a name that agree so far; after a difference length + 1, and never length again */
#define MATCH(name, matched) (matched = ch == name[matched] ? matched + 1 : (int16_t)sizeof(name))

/* Collects the drives in SHELL=, COMSPEC=, PATH= and the path of the program itself, which DOS keeps behind the environment */
static void read_environment_drives(void)
{
    static char shell[] = "SHELL=", comspec[] = "COMSPEC=", path[] = "PATH=";
    int16_t shell_matched = 0, comspec_matched = 0, path_matched = 0;
    uint16_t bytes_left = ENV_SCAN_BYTES;
    union REGS regs;
    char far *p;
    char ch;

    drive_mask_low = drive_mask_high = 0;
    regs.h.ah = DOS_GET_PSP;
    intdos(&regs, &regs);
    p = MK_FP(*(uint16_t far *)MK_FP(regs.x.bx, PSP_ENVIRONMENT), 0);
    ch = *p++;
    if (ch < ' ') goto program_path;
    for (;;) {
        for (;;) {                                      /* the name of a variable */
            MATCH(shell, shell_matched);
            MATCH(comspec, comspec_matched);
            MATCH(path, path_matched);
            if (ch == '=') break;
            ch = *p++;
            if (ch < ' ') goto program_path;
        }
        if (shell_matched == sizeof(shell) - 1 || comspec_matched == sizeof(comspec) - 1) add_drive_bit(p);
        else if (path_matched == sizeof(path) - 1)
            while (*p != 0) {                           /* every letter in front of a colon */
                add_drive_bit(p++);
                if (--bytes_left == 0) goto program_path;
            }
        shell_matched = comspec_matched = path_matched = 0;
        while (bytes_left != 0) {                       /* to the end of this variable */
            bytes_left--;
            if (*p++ == 0) break;
        }
        if (bytes_left == 0) break;
        ch = *p;
        if (ch == 0) break;                             /* end of the environment */
        p++;
        if (--bytes_left == 0) break;
    }
program_path:
    p += 3;                                             /* 0 and the word 1 */
    /* original bug: misses the path behind a short environment */
    if ((int16_t)FP_OFF(p) < ENV_PROGRAM_PATH_MIN) p = MK_FP(FP_SEG(p), ENV_PROGRAM_PATH_MIN);
    add_drive_bit(p);
}

/* The next drive of the masks in scan_drive. Original bug: the drives Q to Z get the wrong number when the low mask becomes empty
   before its 16th bit */
static int16_t next_candidate_drive(void)
{
    uint16_t bit;

    if (scan_drive < DRIVES_PER_MASK)
        do {
            bit = drive_mask_low & 1;
            drive_mask_low >>= 1;
            scan_drive++;
            if (bit) return 1;
        } while (drive_mask_low != 0);
    do {
        bit = drive_mask_high & 1;
        drive_mask_high >>= 1;
        scan_drive++;
        if (bit) return 1;
    } while (drive_mask_high != 0);
    return 0;
}

/* Size of the first fixed disk among the drives */
static void read_disk_size(void)
{
    union REGS regs;
    struct SREGS segregs;

    scan_drive = 0;
    while (next_candidate_drive()) {
        segread(&segregs);
        regs.h.ah = DOS_GET_DRIVE_INFO;
        regs.x.dx = scan_drive;
        intdosx(&regs, &regs, &segregs);
        if (*(uint8_t far *)MK_FP(segregs.ds, regs.x.bx) != MEDIA_FIXED_DISK) continue;
        fingerprint.sectors_per_cluster = regs.h.al;
        fingerprint.bytes_per_sector = regs.x.cx;
        fingerprint.total_clusters = regs.x.dx;
        regs.x.ax = DOS_IS_FIXED;
        regs.x.bx = scan_drive;
        intdos(&regs, &regs);
        if ((regs.x.cflag & 1) || regs.x.ax != 0) return;
        fingerprint.sectors_per_cluster = 0;            /* removable */
        fingerprint.bytes_per_sector = 0;
        fingerprint.total_clusters = 0;
    }
}

static uint16_t crc16(uint8_t *data, int16_t length)
{
    uint16_t crc = 0;
    int16_t bit;

    while (length-- != 0) {
        crc ^= *data++;
        for (bit = 0; bit < 8; bit++) crc = crc & 1 ? (crc >> 1) ^ CRC16_POLYNOMIAL : crc >> 1;
    }
    return crc;
}

/* Original bug: the vector of int 10h is saved and later written to int 24h; so from here on a critical error, for example
   a write-protected disk when LEGEND.CFG is written, calls the video BIOS and not critical_error_handler */
uint16_t compute_route_fingerprint(void)
{
    void interrupt (far *saved_int10)() = getvect(INT_VIDEO);
    uint16_t crc;

    setvect(INT_CRITICAL_ERROR, ignore_critical_error);
    memset(&fingerprint, 0, sizeof(fingerprint));
    read_bios_date();
    read_bios_model();
    read_environment_drives();
    read_disk_size();
    crc = crc16((uint8_t *)&fingerprint, sizeof(fingerprint));
    setvect(INT_CRITICAL_ERROR, saved_int10);
    return crc;
}
