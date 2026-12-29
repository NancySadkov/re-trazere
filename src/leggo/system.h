#ifndef SYSTEM_H
#define SYSTEM_H

/* Calls of DOS, BIOS, mouse driver and sound driver (system.c). The Windows build answers them in port/src */

typedef struct DosResult {
    uint16_t value;                     /* AX: handle, bytes or error number */
    bool8 failed;                       /* carry flag */
} DosResult;

typedef struct MouseState {
    uint16_t x, y;                      /* 0-638, 0-199 */
    uint16_t buttons;
} MouseState;

DosResult dos_open(void far *name);
DosResult dos_create(void far *name);
DosResult dos_read(uint16_t handle, uint16_t byte_count, void far *buffer);
DosResult dos_write(uint16_t handle, uint16_t byte_count, void far *data);
DosResult dos_close(uint16_t handle);
void dos_delete(void far *name);
uint16_t dos_free_kilobytes(void);
bool8 dos_allocate(uint16_t paragraphs, Segment far *block);        /* true if there is not enough memory */
void dos_free(Segment block);
void dos_resize(Segment block, uint16_t paragraphs);
void dos_exit(uint8_t code);
void reset_disk_drive(void);

uint8_t set_video_mode(uint16_t mode, uint16_t bx);                 /* returns AL */
void set_dac_registers(uint16_t first, uint16_t count, uint8_t *table);
void set_ega_registers(uint16_t bx, uint8_t far *table);            /* 16 palette registers and the border */
void set_cga_palette(uint8_t *table);                               /* palette 0; the table is not used */

MouseState read_mouse(void);
void hook_keyboard(void);                                           /* and critical errors */
void unhook_keyboard(void);
void hook_timer(void);
void unhook_timer(void);
void call_bios_timer(void);

void call_sound_driver(uint16_t ax, uint16_t bx, Segment music);    /* function number in AH */

#endif
