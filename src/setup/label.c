/* The volume label of a disk, with extended file control blocks. drive: 1 = A, 0 = the current drive */
#include "setup.h"
#include <mem.h>
#include <ctype.h>

#define FCB_FLAG_EXTENDED 0xff
#define FCB_CLOSE 0x10                  /* functions of int 21h */
#define FCB_FIND_FIRST 0x11
#define FCB_DELETE 0x13
#define FCB_CREATE 0x16
#define FCB_RENAME 0x17
#define DOS_SET_DTA 0x1a
#define DOS_GET_DTA 0x2f
#define FCB_NEW_NAME 17                 /* of the new name for FCB_RENAME, counted from the drive byte */

char far *get_dta(void);
void set_dta(char far *dta);

/* 0: the label is in label_out. 1: no label, or an error */
int16_t get_volume_label(int16_t drive, char *label_out)
{
    char far *saved_dta;
    int16_t i;
    int16_t saved_error_popup;
    union REGS regs;
    struct xfcb fcb, found;

    saved_error_popup = critical_error_popup;
    critical_error_popup = 0;
    critical_error_seen = 0;
    mute_bios_vectors(1);
    memset(&fcb, 0, sizeof(fcb));
    memset(&found, 0, sizeof(found));
    saved_dta = get_dta();
    set_dta((char far *)&found);
    fcb.xfcb_flag = FCB_FLAG_EXTENDED;
    fcb.xfcb_attr = FA_LABEL;
    fcb.xfcb_fcb.fcb_drive = drive;
    memset(fcb.xfcb_fcb.fcb_name, '?', VOLUME_LABEL_LENGTH);
    regs.h.ah = FCB_FIND_FIRST;
    regs.x.dx = (uint16_t)&fcb;
    intdos(&regs, &regs);
    set_dta(saved_dta);
    for (i = 0; i < VOLUME_LABEL_LENGTH; i++) label_out[i] = found.xfcb_fcb.fcb_name[i];
    label_out[i] = 0;
    mute_bios_vectors(0);
    critical_error_popup = saved_error_popup;
    if (critical_error_seen == 0) return regs.h.al != 0 ? 1 : 0;
    return 1;
}

/* 0 or the error of DOS */
int16_t create_volume_label(int16_t drive, char *label)
{
    int16_t i;
    int16_t saved_error_popup;
    union REGS regs;
    struct xfcb fcb;

    saved_error_popup = critical_error_popup;
    critical_error_popup = 0;
    critical_error_seen = 0;
    mute_bios_vectors(1);
    memset(&fcb, 0, sizeof(fcb));
    fcb.xfcb_flag = FCB_FLAG_EXTENDED;
    fcb.xfcb_attr = FA_LABEL;
    fcb.xfcb_fcb.fcb_drive = drive;
    for (i = 0; i < VOLUME_LABEL_LENGTH; i++) {
        if (*label == 0) fcb.xfcb_fcb.fcb_name[i] = ' ';
        else fcb.xfcb_fcb.fcb_name[i] = toupper(*label++);
    }
    regs.h.ah = FCB_CREATE;
    regs.x.dx = (uint16_t)&fcb;
    intdos(&regs, &regs);
    mute_bios_vectors(0);
    critical_error_popup = saved_error_popup;
    if (regs.h.al != 0) return regs.h.al;
    regs.h.ah = FCB_CLOSE;
    regs.x.dx = (uint16_t)&fcb;
    intdos(&regs, &regs);
    return 0;
}

/* Not used */
int16_t delete_volume_label(int16_t drive, char *label)
{
    int16_t i;
    int16_t saved_error_popup;
    union REGS regs;
    struct xfcb fcb;

    saved_error_popup = critical_error_popup;
    critical_error_popup = 0;
    critical_error_seen = 0;
    mute_bios_vectors(1);
    memset(&fcb, 0, sizeof(fcb));
    fcb.xfcb_flag = FCB_FLAG_EXTENDED;
    fcb.xfcb_attr = FA_LABEL;
    fcb.xfcb_fcb.fcb_drive = drive;
    for (i = 0; i < VOLUME_LABEL_LENGTH; i++) {
        if (*label == 0) fcb.xfcb_fcb.fcb_name[i] = ' ';
        else fcb.xfcb_fcb.fcb_name[i] = toupper(*label++);
    }
    regs.h.ah = FCB_DELETE;
    regs.x.dx = (uint16_t)&fcb;
    intdos(&regs, &regs);
    mute_bios_vectors(0);
    critical_error_popup = saved_error_popup;
    if (critical_error_seen == 0) return regs.h.al != 0 ? 1 : 0;
    return 1;
}

int16_t rename_volume_label(int16_t drive, char *old_label, char *new_label)
{
    int16_t i;
    char *new_field, *old_field;
    int16_t saved_error_popup;
    union REGS regs;
    struct xfcb fcb;

    saved_error_popup = critical_error_popup;
    critical_error_popup = 0;
    critical_error_seen = 0;
    mute_bios_vectors(1);
    memset(&fcb, 0, sizeof(fcb));
    fcb.xfcb_flag = FCB_FLAG_EXTENDED;
    fcb.xfcb_attr = FA_LABEL;
    fcb.xfcb_fcb.fcb_drive = drive;
    old_field = new_field = (char *)&fcb.xfcb_fcb;
    old_field++;
    new_field += FCB_NEW_NAME;
    for (i = 0; i < VOLUME_LABEL_LENGTH; i++) {
        if (*old_label == 0) old_field[i] = ' ';
        else old_field[i] = toupper(*old_label++);
        if (*new_label == 0) new_field[i] = ' ';
        else new_field[i] = toupper(*new_label++);
    }
    regs.h.ah = FCB_RENAME;
    regs.x.dx = (uint16_t)&fcb;
    intdos(&regs, &regs);
    mute_bios_vectors(0);
    critical_error_popup = saved_error_popup;
    if (critical_error_seen == 0) return regs.h.al != 0 ? 1 : 0;
    return 1;
}

char far *get_dta(void)
{
    struct SREGS segregs;
    union REGS regs;

    regs.h.ah = DOS_GET_DTA;
    intdosx(&regs, &regs, &segregs);
    return MK_FP(segregs.es, regs.x.bx);
}

void set_dta(char far *dta)
{
    struct SREGS segregs;
    union REGS regs;

    regs.h.ah = DOS_SET_DTA;
    regs.x.dx = FP_OFF(dta);
    segregs.ds = FP_SEG(dta);
    intdosx(&regs, &regs, &segregs);
}
