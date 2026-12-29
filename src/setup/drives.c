/* Which drives the machine has, requests for disks, volume labels as disk names; loop over the archives of the full installation.
   Defines the variables of the configuration as well. */
#include "setup.h"
#include <ctype.h>
#include <errno.h>

#define MSCDEX_DRIVE_CHECK 0x150b
#define MSCDEX_PRESENT 0xadad
#define DRIVE_IS_REMOTE 0x1000
#define FLOPPY_TYPE_BITS 0xff01         /* original bug, see find_second_floppy_drive */
#define DOS_FLUSH_THEN 0x0c             /* int 21h: empties the keyboard buffer, then does the function in AL */
#define DOS_DIRECT_CONSOLE 6
#define CONSOLE_INPUT 0xff
#define ROW_REQUEST 12                  /* rows of the messages */
#define ROW_WRONG_DISK 11
#define DISK_CHECK_NOT_RUN 13           /* start values: neither passed nor failed, and each one different */
#define DISK_CHECK_NOT_COPIED 12
#define TRACK_CHECK_NOT_RUN 15
#define LABEL_TEXT_SIZE 60
#define REQUEST_SIZE 600                /* "This is not the right disk" and the request */
#define PRODUCTS_MAX 6                  /* of play_disk_checked; the tables of texts.c have as many columns */
#define DISKS_PER_PRODUCT 6
#define DIGIT_MARKERS 10                /* the name of the file on the disk has a digit up to disk 9, then a letter */
#define DRIVE_PRESENT LOW_BYTE          /* drive_class_table: without the type */

int16_t disk_check_result = DISK_CHECK_NOT_RUN, disk_check_copy = DISK_CHECK_NOT_COPIED;   /* original-disk check: 1 = passed */
int16_t protected_track_checked = TRACK_CHECK_NOT_RUN;   /* FFh after verify_protected_track */
int16_t source_drive = -1, dest_drive = -1; /* 0 = A */
int16_t source_media = -1, dest_media = MEDIA_NONE;
int16_t unused_media = -1;
int16_t second_floppy_drive = -1;
int16_t video_card = CARD_UNKNOWN;
int16_t video_display = -1;             /* display code of detect_video_system - 1 */
int16_t machine_class = 0;
int16_t free_memory_kb = 0;
char is_fast_cpu = 0;
int16_t route_code = 0;                 /* ROUTE= of LEGEND.CFG */
int16_t hash_method = 0;
char sound_card = 0;
int16_t controller = 0;
char base_dir[MAXPATH] = "";
char install_path[MAXPATH] = "";
int32_t bytes_written = 0;
char unused_config[8] = { 0 };
int16_t last_product_index = -1;

int16_t forced_hash_method;             /* HASH_AUTOMATIC, HASH_BIOS_ROM with QEMM */
int16_t old_video_card;                 /* never written; video card of an earlier installation for delete_rule_files */
int16_t startup_drive;                  /* drive of SETUP.EXE */
int16_t unused_drive;
char drive_count[2];                    /* never written */
uint16_t drive_class_table[DRIVE_COUNT]; /* DRIVE_ values */

/* 0239: fills drive_class_table, returns the number of drives. BIOS disk calls only for A and B */
int16_t scan_dos_drives(void)
{
    int16_t saved_drive;
    int16_t drive, found;
    union REGS regs;

    saved_drive = getdisk();
    found = 0;
    for (drive = DRIVE_COUNT - 1; drive >= 0; drive--) {
        regs.x.ax = DOS_SET_LOGICAL_DRIVE;             /* set logical drive: A and B each on their own */
        regs.x.bx = drive + 1;
        int86(INT_DOS, &regs, &regs);
        drive_class_table[drive] = DRIVE_ABSENT;
    }
    for (drive = 0; drive < DRIVE_COUNT; drive++) {
        regs.x.ax = DOS_SELECT_DRIVE;             /* select the drive; it exists if it is the current one then */
        regs.x.dx = drive;
        int86(INT_DOS, &regs, &regs);
        regs.x.ax = DOS_CURRENT_DRIVE;
        int86(INT_DOS, &regs, &regs);
        if (regs.h.al != drive) continue;
        regs.x.ax = DOS_LOGICAL_DRIVE;             /* get logical drive: AL = 0 if there is only one letter */
        regs.x.bx = drive + 1;
        int86(INT_DOS, &regs, &regs);
        if (regs.x.cflag == 0 && (regs.h.al == drive + 1 || regs.h.al == 0)) {
            drive_class_table[drive] = DRIVE_HARD_DISK;
            found++;
            if (drive == 0 || drive == 1) {
                drive_class_table[drive] = DRIVE_FLOPPY_360K;
                regs.h.ah = 8;          /* get drive parameters: BL = type */
                regs.h.dl = drive;
                int86(INT_DISK, &regs, &regs);
                if (regs.x.cflag == 0) {
                    drive_class_table[drive] &= DRIVE_PRESENT;
                    drive_class_table[drive] |= regs.h.bl << 8;
                }
            }
        } else {
            regs.x.ax = MSCDEX_DRIVE_CHECK;         /* MSCDEX: is it a CD drive? */
            regs.x.bx = 0;
            regs.x.cx = drive;
            int86(INT_MULTIPLEX, &regs, &regs);
            if (regs.x.ax != 0 && regs.x.bx == MSCDEX_PRESENT) {
                drive_class_table[drive] = DRIVE_CDROM;
                found++;
            } else {
                regs.x.ax = DOS_IS_REMOTE;     /* is the drive remote? */
                regs.h.bl = drive + 1;
                int86(INT_DOS, &regs, &regs);
                if (regs.x.cflag == 0 && regs.x.dx & DRIVE_IS_REMOTE) {
                    drive_class_table[drive] = DRIVE_NETWORK;
                    found++;
                } else {
                    regs.x.ax = DOS_LOGICAL_DRIVE;
                    regs.x.bx = drive + 1;
                    int86(INT_DOS, &regs, &regs);
                    if (regs.x.cflag == 1 && regs.h.al == 1) {
                        drive_class_table[drive] = DRIVE_FIXED_OTHER;
                        found++;
                    }
                }
            }
        }
    }
    setdisk(saved_drive);
    return found;
}

/* 041a: not used */
int16_t get_drive_count_45f4(void)
{
    return drive_count[0];
}

/* 0423: also true for network drives */
int16_t is_hard_drive(int16_t drive)
{
    if (drive_class_table[drive] == DRIVE_HARD_DISK || drive_class_table[drive] == DRIVE_NETWORK ||
        drive_class_table[drive] == DRIVE_FIXED_OTHER) return 1;
    return 0;
}

/* 0457: first drive for this medium, -1 none */
int16_t find_drive_by_media(int16_t media)
{
    int16_t drive;

    switch (media) {
    case MEDIA_360K:      media = DRIVE_FLOPPY_360K; break;
    case MEDIA_720K:      media = DRIVE_FLOPPY_720K; break;
    case MEDIA_1200K:     media = DRIVE_FLOPPY_1200K; break;
    case MEDIA_1440K:     media = DRIVE_FLOPPY_1440K; break;
    case MEDIA_HARD_DISK: media = DRIVE_HARD_DISK; break;
    case MEDIA_CDROM:     media = DRIVE_CDROM; break;
    }
    for (drive = 0; drive < DRIVE_COUNT; drive++)
        if (drive_class_table[drive] == media) return drive;
    return DRIVE_NONE;
}

/* 04b4: 0 if there is a floppy drive besides source_drive */
int16_t no_other_floppy_drive(void)
{
    int16_t drive;

    for (drive = 0; drive < DRIVE_COUNT; drive++)
        if (drive != source_drive && drive_class_table[drive] <= DRIVE_FLOPPY_1440K && drive_class_table[drive] >= DRIVE_FLOPPY_360K) return 0;
    return 1;
}

/* 04ea: another drive for a disk of dest_media, -1 none. Bug: the mask FF01h keeps the type of a floppy drive, so only
   a hard disk (class 0001h) can reach a case, and it is taken for a 360K drive */
int16_t find_second_floppy_drive(void)
{
    int16_t drive;

    for (drive = 0; drive < DRIVE_COUNT; drive++) {
        if (drive == dest_drive) continue;
        switch (drive_class_table[drive] & FLOPPY_TYPE_BITS) {
        case 2:
            if (dest_media == MEDIA_1200K) return drive;
        case 1:
            if (dest_media == MEDIA_360K) return drive;
            break;
        case 4:
            if (dest_media == MEDIA_1440K) return drive;
        case 3:
            if (dest_media == MEDIA_720K) return drive;
        }
    }
    return DRIVE_NONE;
}

static void interrupt (far *saved_int10)();
static void interrupt (far *saved_int16)();
int16_t current_dest_disk_number;       /* play disk that is written */

/* 0551: full installation: unpacks the archives of all distribution disks. Not called */
void install_all_archives(void)
{
    int16_t i, first_disk, last_disk, search;
    struct ffblk found;
    char archive_file[MAXPATH], search_path[MAXPATH];

    i = 0;
    switch (source_media) {
    case MEDIA_360K:
        first_disk = first_source_disk_360k[product_index];
        last_disk = last_source_disk_360k[product_index];
        break;
    case MEDIA_720K:
        first_disk = first_source_disk_720k[product_index];
        last_disk = last_source_disk_720k[product_index];
        break;
    case MEDIA_1200K:
        first_disk = first_source_disk_1200k[product_index];
        last_disk = last_source_disk_1200k[product_index];
        break;
    }
    if (dest_media == MEDIA_HARD_DISK) make_directory_path(install_path, 1);
    if (protected_track_checked != PROTECTED_TRACK_CHECKED) exit_with_message(text_disk_check_failed);
    current_dest_disk_number = 1;
    for (source_disk_number = first_disk; source_disk_number <= last_disk; source_disk_number++) {
        prompt_insert_disk(DISK_DISTRIBUTION, source_disk_number, source_drive + 'A', source_media);
        sprintf(search_path, "%c:\\*.TZF", source_drive + 'A');
        search = findfirst(search_path, &found, 0);
        while (search != -1) {
            strcpy(archive_file, found.ff_name);
            search = findnext(&found);
            do {
                for (i = 0; stricmp(archive_names[i], archive_file) != 0 && *archive_names[i] != 0; i++);
                if (*archive_names[i] != 0) {
                    *archive_names[i] = '!';            /* done */
                    current_archive_index = i;
                    unpack_archive(archive_file);
                }
            } while (*archive_names[i] != 0);
            if (search != -1) prompt_insert_disk(DISK_DISTRIBUTION, source_disk_number, source_drive + 'A', source_media);
        }
    }
    show_copy_progress(COPY_CLOSE, 0, 0, 0);
}

/* 06e9: 1 if the disk in dest_drive is not the play disk of this number */
int16_t check_dest_disk_label(int16_t disk_number)
{
    char expected[LABEL_TEXT_SIZE], label[VOLUME_LABEL_LENGTH + 1];

    if (dest_media != MEDIA_HARD_DISK) {
        get_volume_label(dest_drive + 1, label);
        sprintf(expected, "%s%1d   ", disk_label_prefixes[product_index], disk_number);
        if (strnicmp(expected, label, 6) != 0) return 1;
    }
    return 0;
}

/* 0741: 1 once after a change of product_index */
int16_t product_changed(void)
{
    if (last_product_index != product_index && last_product_index != -1) {
        last_product_index = product_index;
        return 1;
    }
    last_product_index = product_index;
    return 0;
}

/* 0769: 0 if DOS reports a critical error for the drive */
int16_t test_drive_ready(int16_t drive)
{
    int16_t saved_popup;
    struct ffblk found;

    saved_popup = critical_error_popup;
    critical_error_popup = 0;
    critical_error_seen = 0;
    mute_bios_vectors(1);
    setdisk(drive);
    findfirst("\\*.*", &found, 0);
    mute_bios_vectors(0);
    critical_error_popup = saved_popup;
    if (critical_error_seen == 0) return 1;
    return 0;
}

/* 07c3, 07dd: replace INT 10h and 16h while a drive is tested, so that DOS cannot write "Insert disk for drive B:" and wait for a key */
void interrupt null_int10_handler(void)
{
}

void interrupt null_int16_handler(void)
{
}

/* 07f7: 1: no output and no keys through the BIOS, 0: as before */
void mute_bios_vectors(int16_t mute)
{
    switch (mute) {
    case 0:
        setvect(INT_VIDEO, saved_int10);
        setvect(INT_KEYBOARD, saved_int16);
        break;
    case 1:
        saved_int10 = getvect(INT_VIDEO);
        saved_int16 = getvect(INT_KEYBOARD);
        setvect(INT_VIDEO, null_int10_handler);
        setvect(INT_KEYBOARD, null_int16_handler);
        break;
    }
}

/* 0864: changes the current drive through COMMAND.COM */
void log_to_drive(int16_t drive)
{
    char command[3] = "X:";

    command[0] = drive + 'A';
    system(command);
}

/* 088f: replaces * and ? of dest_pattern by the characters that they stand for in the source name */
void expand_wildcard_name(char *out, char *source_pattern, char *dest_pattern, char *actual_name)
{
    char *position, *name, *wildcard, *p;
    int16_t offset, length;
    char pattern[MAXPATH];

    position = pattern;
    name = strrchr(source_pattern, '\\');
    if (name != 0) strcpy(pattern, name + 1);
    else strcpy(pattern, source_pattern);
    while (*dest_pattern != 0) {
        switch (*dest_pattern) {
        case '?':
            wildcard = strchr(position, '?');
            offset = wildcard - pattern;
            *out++ = actual_name[offset];
            position = wildcard + 1;
            break;
        case '*':
            wildcard = strchr(position, '*');
            offset = wildcard - pattern;
            p = actual_name + offset;
            length = strlen(pattern);
            while (*p != 0 && *p != '.') {              /* the pattern gets a blank for each character, so that places stay comparable */
                *out++ = *p++;
                memmove(pattern + 1, pattern, length++);
                pattern[0] = ' ';
                wildcard++;
            }
            memmove(pattern, pattern + 1, length);
            position = wildcard;
            break;
        default:
            *out++ = *dest_pattern;
        }
        dest_pattern++;
    }
    *out = 0;
}

/* 09ac */
void flush_keyboard_buffer(void)
{
    union REGS regs;

    regs.h.ah = DOS_FLUSH_THEN;
    regs.h.al = DOS_DIRECT_CONSOLE;
    regs.h.dl = CONSOLE_INPUT;
    intdos(&regs, &regs);
}

int16_t current_source_disk = -1;       /* the disk that is in the drive */
char current_source_letter = -1;
int16_t current_dest_disk = -1;
char current_dest_letter = -1;

/* 09cd: asks for a distribution or play disk until the right one is in the drive. A fresh play disk gets its volume label */
void prompt_insert_disk(int16_t kind, int16_t disk_number, char drive_letter, int16_t media)
{
    int16_t i;
    char *request;
    int16_t labels_per_product, prefix_length;
    char **play_labels;
    char wrong_message[REQUEST_SIZE];
    char wrong_disk[] = "This is not the right disk.  ";
    static char play_disk_checked[PRODUCTS_MAX * DISKS_PER_PRODUCT] = { 0 };          /* by product and disk number (from 1) */
    char label[VOLUME_LABEL_LENGTH + 3], new_label[LABEL_TEXT_SIZE];
    char *wrong;

    switch (dest_media) {
    case MEDIA_720K:  labels_per_product = play_labels_per_product_720k;  play_labels = play_labels_720k; break;
    case MEDIA_360K:  labels_per_product = play_labels_per_product_360k;  play_labels = play_labels_360k; break;
    case MEDIA_1440K: labels_per_product = play_labels_per_product_1440k; play_labels = play_labels_1440k; break;
    case MEDIA_1200K: labels_per_product = play_labels_per_product_1200k; play_labels = play_labels_1200k; break;
    }
    strcpy(wrong_message, wrong_disk);
    wrong = wrong_message;
    request = wrong_message + strlen(wrong_message);
    if (disk_check_copy != 1) exit_with_message(text_disk_check_failed);

    if (kind == DISK_DISTRIBUTION) {
        char marker_base;

        if (current_source_disk == disk_number && current_source_letter != (char)-1) return;
        current_source_disk = disk_number;
        current_source_letter = drive_letter;
        if (drive_letter == current_dest_letter) current_dest_letter = -1;
        sprintf(request, "Please insert the distribution copy of\n\n%s\n\ninto disk drive %c.",
            media == MEDIA_720K ? source_labels_720k[disk_number - 1] : source_labels_360k[disk_number - 1], toupper(drive_letter));
        show_copy_progress(COPY_CLOSE, 0, 0, 0);
        putchar(BELL);
        flush_keyboard_buffer();
        message_box(request, ROW_REQUEST, 0);
        log_to_drive(drive_letter - 'A');
        flush_keyboard_buffer();
        if (disk_marker_name[0] != 0) {                 /* X:\DI1.QPZ */
            marker_base = disk_number < DIGIT_MARKERS ? '0' : '7'; /* disk 10 = 'A' */
            errno = 0;
            disk_marker_name[0] = source_drive + 'A';
            disk_marker_name[5] = disk_number + marker_base;
            while (!file_exists_quiet(disk_marker_name)) {
                putchar(BELL);
                message_box(wrong, ROW_WRONG_DISK, 0);
                flush_keyboard_buffer();
            }
        }
        return;
    }

    if (current_dest_disk == disk_number && current_dest_letter != (char)-1 && !product_changed()) return;
    current_dest_disk = disk_number;
    current_dest_letter = drive_letter;
    product_changed();
    if (drive_letter == current_source_letter) current_source_letter = -1;
    if (media == MEDIA_HARD_DISK) return;
    sprintf(request, "Insert the disk labeled\n\n\"%s\"\n\ninto drive %c.",
        play_labels[disk_number + labels_per_product*product_index - 1], drive_letter);
    show_copy_progress(COPY_CLOSE, 0, 0, 0);
    putchar(BELL);
    flush_keyboard_buffer();
    do message_box(request, ROW_REQUEST, 0);
    while (!test_drive_ready(drive_letter));            /* bug: the drive number is meant, not the letter */
    log_to_drive(drive_letter - 'A');
    flush_keyboard_buffer();
    if (disk_marker_name[0] != 0) disk_marker_name[0] = dest_drive + 'A';
    if (!play_disk_checked[product_index*DISKS_PER_PRODUCT + disk_number]) {
        int16_t label_found, label_disk_number;

        play_disk_checked[product_index*DISKS_PER_PRODUCT + disk_number] = 1;
        label[0] = 0;
        disk_marker_name[5] = '?';
again:
        i = 0;
        flush_keyboard_buffer();
        label_found = get_volume_label(dest_drive + 1, label) == 0 ? 1 : 0;
        trim_spaces(label);
        if (strlen(label) > 1) {
            while (i < product_count) {                 /* the disk of another product? */
                if (strnicmp(disk_label_prefixes[i], label, 3) != 0 || i == product_index) i++;
                else if (label[4] != disk_number + '0') {
                    putchar(BELL);
                    message_box(wrong, ROW_WRONG_DISK, 0);
                    i = 0;
                    break;
                } else i++;
            }
            if (i == 0) goto again;
            if (strnicmp(disk_label_prefixes[product_index], label, prefix_length = strlen(disk_label_prefixes[product_index])) == 0) {
                /* bug: the digit is behind the prefix, not its last character: the number is always 0, so a disk
                   with a label of this program is never accepted here */
                if (label[prefix_length - 1] >= '0' && label[prefix_length - 1] <= '9') label_disk_number = label[prefix_length - 1] - '0';
                else label_disk_number = 0;
                if (label_disk_number != disk_number) {
                    putchar(BELL);
                    message_box(wrong, ROW_WRONG_DISK, 0);
                    goto again;
                }
            }
            if (file_exists_quiet(disk_marker_name)) {  /* a distribution disk */
                putchar(BELL);
                message_box(wrong, ROW_WRONG_DISK, 0);
                goto again;
            }
        }
        sprintf(new_label, "%s%1d", disk_label_prefixes[product_index], disk_number);
        if (label_found) rename_volume_label(dest_drive + 1, label, new_label);
        else create_volume_label(dest_drive + 1, new_label);
    }
    while (file_exists_quiet(disk_marker_name) || check_dest_disk_label(disk_number)) {
        putchar(BELL);
        message_box(wrong, ROW_WRONG_DISK, 0);
        log_to_drive(drive_letter - 'A');
        flush_keyboard_buffer();
    }
}

/* 0ec3 */
int16_t file_exists_quiet(char *path)
{
    int16_t saved_popup;
    union REGS regs;
    struct SREGS segregs;

    saved_popup = critical_error_popup;
    critical_error_popup = 0;
    critical_error_seen = 0;
    mute_bios_vectors(1);
    regs.x.ax = DOS_GET_ATTRIBUTES;                 /* get attributes */
    segregs.ds = FP_SEG(path);
    regs.x.dx = FP_OFF(path);
    int86x(INT_DOS, &regs, &regs, &segregs);
    mute_bios_vectors(0);
    critical_error_popup = saved_popup;
    if (critical_error_seen == 0) return !regs.x.cflag;
    return 0;
}
