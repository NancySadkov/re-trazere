/* The copy protection of the original disk: track 39 has sectors of 1024 bytes, and sector 10 is unreadable.
   Nobody calls it, because the check of the original disk is patched out. */
#include "setup.h"
#include <mem.h>
#include <bios.h>

#define LAST_SECTOR 15                  /* exists only on 1.2 MB and 1.44 MB disks */
#define BIOS_VERIFY 4                   /* biosdisk commands */
#define BIOS_RESET 0
#define PROTECTED_TRACK 39
#define PROTECTED_BAD_SECTOR 10         /* must fail on an original disk */
#define SECTOR_CODE_1024 3
#define DISK_TIMEOUT 0x80
#define INT1E_VECTOR_OFFSET (0x1e * 4)  /* diskette parameters */
#define DISKETTE_PARAMS_SIZE 11

#define VERIFY(sector) biosdisk(BIOS_VERIFY, bios_drive, 0, PROTECTED_TRACK, sector, 1, NULL)
#define RESTORE_DISKETTE_PARAMS() movedata(_DS, (uint16_t)&saved_params, 0, INT1E_VECTOR_OFFSET, sizeof(saved_params))

/* 1: the original disk, 0: a copy, -1: the drive does not answer */
int16_t verify_protected_track(int16_t bios_drive)
{
    void far *saved_params;
    int16_t disk_status;
    uint8_t disk_params[DISKETTE_PARAMS_SIZE];          /* 3 = code of the sector size */

    movedata(0, INT1E_VECTOR_OFFSET, _DS, (uint16_t)&saved_params, sizeof(saved_params));
    movedata(FP_SEG(saved_params), FP_OFF(saved_params), _DS, (uint16_t)disk_params, DISKETTE_PARAMS_SIZE);
    disk_params[3] = SECTOR_CODE_1024;
    protected_track_checked = PROTECTED_TRACK_CHECKED;
    *(uint16_t far *)MK_FP(0, INT1E_VECTOR_OFFSET) = (uint16_t)disk_params;
    *(uint16_t far *)MK_FP(0, INT1E_VECTOR_OFFSET + 2) = _DS;
    if (VERIFY(LAST_SECTOR) != 0) {
        biosdisk(BIOS_RESET, bios_drive, 0, 0, 0, 0, NULL);
        if (VERIFY(LAST_SECTOR) != 0 && (disk_status = VERIFY(LAST_SECTOR)) != 0) {
            RESTORE_DISKETTE_PARAMS();
            return disk_status & DISK_TIMEOUT ? -1 : 0;
        }
    }
    if (VERIFY(3) != 0 || VERIFY(5) != 0 || VERIFY(7) != 0 || VERIFY(PROTECTED_BAD_SECTOR) == 0) {
        RESTORE_DISKETTE_PARAMS();
        return 0;
    }
    RESTORE_DISKETTE_PARAMS();
    if (VERIFY(2) != 0 || VERIFY(4) != 0 || VERIFY(6) != 0 || VERIFY(8) != 0) return 0;
    return 1;
}
