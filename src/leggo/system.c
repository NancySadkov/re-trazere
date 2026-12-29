/* Calls of DOS, BIOS, mouse driver and sound driver, and the entries of the interrupts. The Windows build answers them in port/src */
#include "leg.h"

#define VECTOR_TIMER 8

/* All registers that a call does not use are 0, the segments point to the data */
static void clear_registers(Registers far *r)
{
    r->ax = r->bx = r->cx = r->dx = r->si = r->di = r->bp = 0;
    r->ds = r->es = PARAGRAPH(SEG_DATA);
}

static DosResult dos_call(uint16_t ax, uint16_t bx, uint16_t cx, void far *data)
{
    Registers r;
    DosResult result;

    clear_registers(&r);
    r.ax = ax;
    r.bx = bx;
    r.cx = cx;
    r.dx = FP_OFF(data);
    r.ds = FP_SEG(data);
    call_interrupt(INT_DOS, &r);
    result.value = r.ax;
    result.failed = r.flags & FLAG_CARRY;
    return result;
}

DosResult dos_open(void far *name)
{
    return dos_call(DOS_OPEN_RDONLY, 0, 0, name);
}

DosResult dos_create(void far *name)
{
    return dos_call(WORD(DOS_CREATE, 0), 0, 0, name);
}

DosResult dos_read(uint16_t handle, uint16_t byte_count, void far *buffer)
{
    return dos_call(WORD(DOS_READ, 0), handle, byte_count, buffer);
}

DosResult dos_write(uint16_t handle, uint16_t byte_count, void far *data)
{
    return dos_call(WORD(DOS_WRITE, 0), handle, byte_count, data);
}

DosResult dos_close(uint16_t handle)
{
    return dos_call(WORD(DOS_CLOSE, 0), handle, 0, save_magic);
}

void dos_delete(void far *name)
{
    dos_call(WORD(DOS_DELETE, 0), 0, 0, name);
}

uint16_t dos_free_kilobytes(void)
{
    Registers r;

    clear_registers(&r);
    r.ax = WORD(DOS_DISK_FREE, 0);
    call_interrupt(INT_DOS, &r);
    return (uint16_t)((uint32_t)(uint16_t)(r.ax * r.bx) * r.cx / BYTES_PER_KB);
}

bool8 dos_allocate(uint16_t paragraphs, Segment far *block)
{
    DosResult result = dos_call(WORD(DOS_ALLOC, 0), paragraphs, 0, save_magic);

    *block = SEGMENT(result.value);                             /* after an error the error number, as in the original */
    return result.failed;
}

static void change_block(uint16_t ax, Segment block, uint16_t paragraphs)
{
    Registers r;

    clear_registers(&r);
    r.ax = ax;
    r.bx = paragraphs;
    r.es = PARAGRAPH(block);
    call_interrupt(INT_DOS, &r);
}

void dos_free(Segment block)
{
    change_block(WORD(DOS_FREE, 0), block, 0);
}

void dos_resize(Segment block, uint16_t paragraphs)
{
    change_block(WORD(DOS_RESIZE, 0), block, paragraphs);
}

void dos_exit(uint8_t code)
{
    dos_call(WORD(DOS_EXIT, code), 0, 0, save_magic);
}

void reset_disk_drive(void)
{
    Registers r;

    clear_registers(&r);
    call_interrupt(INT_DISK, &r);
}

static uint16_t video_call(uint16_t ax, uint16_t bx, uint16_t cx, void far *table)
{
    Registers r;

    clear_registers(&r);
    r.ax = ax;
    r.bx = bx;
    r.cx = cx;
    r.dx = FP_OFF(table);
    r.es = FP_SEG(table);
    call_interrupt(INT_VIDEO, &r);
    return r.ax;
}

uint8_t set_video_mode(uint16_t mode, uint16_t bx)
{
    return LOW(video_call(mode, bx, 0, FARPTR(void, SEG_DATA, 0)));
}

static void set_palette(uint16_t ax, uint16_t bx, uint16_t cx, void far *table)
{
    disable();
    video_call(ax, bx, cx, table);
    enable();
}

void set_dac_registers(uint16_t first, uint16_t count, uint8_t *table)
{
    set_palette(VIDEO_PALETTE_12H, first, count, table);
}

void set_ega_registers(uint16_t bx, uint8_t far *table)
{
    set_palette(WORD(VIDEO_PALETTE_FN, VIDEO_PALETTE_ALL_REGS), bx, 0, table);
}

void set_cga_palette(uint8_t *table)
{
    set_palette(WORD(VIDEO_SET_BORDER, 0), VIDEO_CGA_PALETTE_0, 0, table);
}

MouseState read_mouse(void)
{
    MouseState state;
    Registers r;

    clear_registers(&r);
    r.ax = MOUSE_GET_STATE;
    call_interrupt(INT_MOUSE, &r);
    state.x = r.cx;
    state.y = r.dx;
    state.buttons = r.bx;
    return state;
}

/* Interrupt entries. The work is done in the functions with the original names, which end with RET instead of IRET. */
static void interrupt far timer_interrupt(void)
{
    int8_timer_handler();
}

static void interrupt far keyboard_interrupt(void)
{
    int9_keyboard_handler();
}

static void interrupt far critical_error_interrupt(uint16_t bp, uint16_t di, uint16_t si, uint16_t ds, uint16_t es, uint16_t dx, uint16_t cx, uint16_t bx, uint16_t ax)
{
    ax = WORD(HIGH(ax), int24_critical_error_handler());
}

void hook_keyboard(void)
{
    saved_int9_segment = ivt_int9_segment;
    saved_int9_offset = ivt_int9_offset;
    ivt_int9_offset = FP_OFF((void far *)keyboard_interrupt);
    ivt_int9_segment = SEGMENT(FP_SEG((void far *)keyboard_interrupt));
    saved_int24_segment = ivt_int24_segment;
    saved_int24_offset = ivt_int24_offset;
    ivt_int24_offset = FP_OFF((void far *)critical_error_interrupt);
    ivt_int24_segment = SEGMENT(FP_SEG((void far *)critical_error_interrupt));
    ivt_int80_offset = 0;
    ivt_int80_segment = IRET_STUB_SEGMENT;
}

void unhook_keyboard(void)
{
    ivt_int9_offset = saved_int9_offset;
    ivt_int9_segment = saved_int9_segment;
    ivt_int24_offset = saved_int24_offset;
    ivt_int24_segment = saved_int24_segment;
}

static void set_timer(void far *handler_address, uint8_t divisor_byte)
{
    dos_call(WORD(DOS_SET_VECTOR, VECTOR_TIMER), 0, 0, handler_address);
    outportb(PORT_PIT_CONTROL, PIT_CH0_MODE3);
    outportb(PORT_PIT_CH0, divisor_byte);
    outportb(PORT_PIT_CH0, divisor_byte);
}

/* 54.6 instead of 18.2 interrupts per second */
void hook_timer(void)
{
    Registers r;

    clear_registers(&r);
    r.ax = WORD(DOS_GET_VECTOR, VECTOR_TIMER);
    call_interrupt(INT_DOS, &r);
    saved_int8_vector = MK_FP(r.es, r.bx);
    set_timer((void far *)timer_interrupt, PIT_DIVISOR_BYTE);
}

void unhook_timer(void)
{
    set_timer(saved_int8_vector, PIT_FULL_BYTE);
}

void call_bios_timer(void)
{
    CALL_INTERRUPT_ROUTINE(saved_int8_vector);
    disable();
}

void call_sound_driver(uint16_t ax, uint16_t bx, Segment music)
{
    Registers r;

    clear_registers(&r);
    r.ax = ax;
    r.bx = bx;
    r.dx = PARAGRAPH(music);
    call_with_registers(sound_driver.mailbox, &r);
}
