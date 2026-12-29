/* The machine check: a check sum of BIOS date, machine type and size of the first hard disk. SETUP writes the same
   number as ROUTE= into LEGEND.CFG. In the original this is a linked far routine with its own data segment. */
#include "program.h"

#define AS_SIGNED(value) ((int8_t)(value))

/* INT 24h while the drives are examined: ignore the error */
static void interrupt far ignore_critical_error(uint16_t bp, uint16_t di, uint16_t si, uint16_t ds, uint16_t es, uint16_t dx, uint16_t cx, uint16_t bx, uint16_t ax)
{
    ax &= KEEP_HIGH_BYTE;
}

static uint8_t near two_digits(uint8_t tens, uint8_t ones)
{
    return (tens - CHAR_0) * DECIMAL_BASE + ones - CHAR_0;
}

static void near read_bios_date(void)
{
    machine_fingerprint.bios_date_month = two_digits(rom_bios_date[0], rom_bios_date[1]);
    machine_fingerprint.bios_date_day = two_digits(rom_bios_date[3], rom_bios_date[4]);
    machine_fingerprint.bios_date_year = two_digits(rom_bios_date[6], rom_bios_date[7]);
    if (AS_SIGNED(machine_fingerprint.bios_date_month) < 1 || AS_SIGNED(machine_fingerprint.bios_date_month) > MONTH_MAX
        || AS_SIGNED(machine_fingerprint.bios_date_day) < 1 || AS_SIGNED(machine_fingerprint.bios_date_day) > DAY_MAX
        || AS_SIGNED(machine_fingerprint.bios_date_year) < YEAR_MIN || AS_SIGNED(machine_fingerprint.bios_date_year) > YEAR_MAX) {
        machine_fingerprint.bios_date_month = 0;
        machine_fingerprint.bios_date_day = 0;
        machine_fingerprint.bios_date_year = 0;
    }
}

static void near read_bios_model(void)
{
    Registers r;
    uint8_t far *table;
    int16_t length;

    r.ax = DOS_FUNCTION(BIOS_GET_CONFIG);
    r.bx = r.cx = r.dx = r.si = r.di = r.bp = 0;
    r.ds = r.es = PARAGRAPH(SEG_DATA);
    call_interrupt(INT_SYSTEM, &r);
    if (r.flags & FLAG_CARRY) return;
    table = FARPTR(uint8_t, SEGMENT(r.es), r.bx);
    length = *(int16_t far *)table;
    if (length < BIOS_CONFIG_SHORT) return;
    if (length > BIOS_CONFIG_SHORT) machine_fingerprint.feature_flags = table[5] & FEATURE_BITS_USED;
    machine_fingerprint.bios_revision = table[4];
    machine_fingerprint.bios_submodel = table[3];
    machine_fingerprint.bios_model = table[2];
}

/* Notes the drive of a path like C:\DOS in the masks */
static void near add_drive_bit(char far *path)
{
    int16_t drive = (int8_t)path[0];

    if (drive < CHAR_UPPER_A) return;
    if (drive > CHAR_UPPER_Z) drive -= TO_LOWER_BIT;
    if (drive > CHAR_UPPER_Z || path[1] != CHAR_COLON) return;
    drive -= CHAR_UPPER_A;
    if (drive < DRIVES_PER_MASK) drive_mask_lo |= drive < 0 ? 0 : 1 << drive;   /* [ to ` give no bit */
    else drive_mask_hi |= 1 << (drive - DRIVES_PER_MASK);
}

/* Counts the characters of a name that agree so far; after a difference length + 1, and never length again */
static uint16_t near match_name(char ch, char far *name, uint16_t matched, uint16_t length)
{
    return ch == name[matched] ? matched + 1 : length + 1;
}

/* Collects the drives in SHELL=, COMSPEC=, PATH= and the path of the program itself, which DOS keeps behind the environment */
static void near read_environment_drives(void)
{
    Offset position = 0;
    uint16_t bytes_left = ENV_SCAN_BYTES;
    Segment environment;
    Registers r;
    char ch;

    drive_mask_lo = 0;
    drive_mask_hi = 0;
    r.ax = DOS_FUNCTION(DOS_GET_PSP);
    r.bx = r.cx = r.dx = r.si = r.di = r.bp = 0;
    r.ds = r.es = PARAGRAPH(SEG_DATA);
    call_interrupt(INT_DOS, &r);
    environment = *FARPTR(Segment, SEGMENT(r.bx), PSP_ENVIRONMENT);
#define ENV(offset) FARPTR(char, environment, offset)

    shell_match_index = comspec_match_index = path_match_index = 0;
    ch = *ENV(position++);
    if (ch < CHAR_SPACE) goto program_path;
    for (;;) {
        for (;;) {                                                              /* the name of a variable */
            shell_match_index = match_name(ch, env_name_shell, shell_match_index, ENV_SHELL_LEN);
            comspec_match_index = match_name(ch, env_name_comspec, comspec_match_index, ENV_COMSPEC_LEN);
            path_match_index = match_name(ch, env_name_path, path_match_index, ENV_PATH_LEN);
            if (ch == CHAR_EQUALS) break;
            ch = *ENV(position++);
            if (ch < CHAR_SPACE) goto program_path;
        }
        if (shell_match_index == ENV_SHELL_LEN || comspec_match_index == ENV_COMSPEC_LEN)
            add_drive_bit(ENV(position));
        else if (path_match_index == ENV_PATH_LEN)
            while (*ENV(position) != 0) {                                       /* every letter in front of a colon */
                add_drive_bit(ENV(position));
                position++;
                if (--bytes_left == 0) goto program_path;
            }
        shell_match_index = comspec_match_index = path_match_index = 0;
        while (bytes_left != 0) {                                               /* to the end of this variable */
            bytes_left--;
            if (*ENV(position++) == 0) break;
        }
        if (bytes_left == 0) break;
        ch = *ENV(position);
        if (ch == 0) break;                                                     /* end of the environment */
        position++;
        if (--bytes_left == 0) break;
    }
program_path:
    position += 3;                                                              /* 0 and the word 1 */
    if ((int16_t)position < ENV_PROGRAM_PATH_MIN) position = ENV_PROGRAM_PATH_MIN;  /* original bug: misses the path behind a short environment */
    add_drive_bit(ENV(position));
}

/* Next drive of the masks in scan_drive_number (1 = A). Original bug: the drives Q to Z get the wrong number when the low mask
   becomes empty before its 16th bit */
static bool8 near next_candidate_drive(void)
{
    uint16_t bit;

    if ((int16_t)scan_drive_number < DRIVES_PER_MASK)
        do {
            bit = drive_mask_lo & 1;
            drive_mask_lo >>= 1;
            scan_drive_number++;
            if (bit) return TRUE;
        } while (drive_mask_lo != 0);
    do {
        bit = drive_mask_hi & 1;
        drive_mask_hi >>= 1;
        scan_drive_number++;
        if (bit) return TRUE;
    } while (drive_mask_hi != 0);
    return FALSE;
}

/* Size of the first fixed disk among the drives */
static void near read_disk_size(void)
{
    Registers r;

    scan_drive_number = 0;
    while (next_candidate_drive()) {
        r.ax = DOS_FUNCTION(DOS_GET_DRIVE_INFO);
        r.dx = scan_drive_number;
        r.bx = r.cx = r.si = r.di = r.bp = 0;
        r.ds = r.es = PARAGRAPH(SEG_FINGERPRINT_DATA);
        call_interrupt(INT_DOS, &r);
        if (*FARPTR(uint8_t, SEGMENT(r.ds), r.bx) != MEDIA_FIXED_DISK) continue;
        machine_fingerprint.disk_sectors_per_cluster = LOW(r.ax);
        machine_fingerprint.disk_bytes_per_sector = r.cx;
        machine_fingerprint.disk_total_clusters = r.dx;
        r.ax = DOS_IOCTL_08H;                                                   /* removable? AX = 0 */
        r.bx = scan_drive_number;
        r.ds = r.es = PARAGRAPH(SEG_FINGERPRINT_DATA);
        call_interrupt(INT_DOS, &r);
        if ((r.flags & FLAG_CARRY) || r.ax != 0) return;
        machine_fingerprint.disk_sectors_per_cluster = 0;
        machine_fingerprint.disk_bytes_per_sector = 0;
        machine_fingerprint.disk_total_clusters = 0;
    }
}

/* CRC-16 with the reversed polynomial a001h, start value 0 */
static uint16_t near crc16(uint8_t far *data, uint16_t length)
{
    uint16_t crc = 0, value, bit;

    while (length-- != 0) {
        value = *data++;
        for (bit = 0; bit < CRC_BITS_PER_BYTE; bit++) {
            if ((value ^ crc) & 1) crc = (crc >> 1) ^ CRC16_POLYNOMIAL;
            else crc >>= 1;
            value >>= 1;
        }
    }
    return crc;
}

/* 104a:0000 Check sum of this machine. Original bug: the vector of INT 10h is saved and later written to INT 24h; this does no
   harm because DOS restores INT 24h at the end of the program */
uint16_t machine_fingerprint_crc(void)
{
    void far *old_handler = dos_get_vector(INT_VIDEO);
    uint16_t i;

    saved_int10_offset = POINTER_OFFSET(old_handler);
    saved_int10_segment = POINTER_SEGMENT(old_handler);
    disable();
    dos_set_vector(INT_CRITICAL_ERROR, (void far *)ignore_critical_error);
    fingerprint_busy = TRUE;
    enable();
    for (i = 0; i < FINGERPRINT_BYTES; i++) ((uint8_t far *)&machine_fingerprint)[i] = 0;
    read_bios_date();
    read_bios_model();
    read_environment_drives();
    read_disk_size();
    fingerprint_crc = crc16((uint8_t far *)&machine_fingerprint, FINGERPRINT_BYTES);
    disable();
    dos_set_vector(INT_CRITICAL_ERROR, MK_FP(saved_int10_segment, saved_int10_offset));
    fingerprint_busy = FALSE;
    enable();
    return fingerprint_crc;
}
