/* DOS and BIOS calls */
#include "program.h"

/* DOS call with BX, CX and DS:DX */
DosResult dos_call(uint16_t ax, uint16_t bx, uint16_t cx, void far *buffer)
{
    DosResult result;
    Registers r;

    r.ax = ax;
    r.bx = bx;
    r.cx = cx;
    r.dx = FP_OFF(buffer);
    r.ds = FP_SEG(buffer);
    r.es = PARAGRAPH(SEG_DATA);
    r.si = r.di = r.bp = 0;
    call_interrupt(INT_DOS, &r);
    result.value = r.ax;
    result.failed = r.flags & FLAG_CARRY;
    return result;
}

/* Opens a file; the value is the handle, or the error number */
DosResult dos_open_read(char far *name)
{
    return dos_call(DOS_OPEN_RDONLY, 0, 0, name);
}

DosResult dos_read(uint16_t handle, uint16_t byte_count, uint8_t far *buffer)
{
    return dos_call(DOS_FUNCTION(DOS_READ), handle, byte_count, buffer);
}

DosResult dos_close(uint16_t handle)
{
    return dos_call(DOS_FUNCTION(DOS_CLOSE), handle, 0, FARPTR(uint8_t, SEG_DATA, 0));
}

/* The value is the segment of the new block, or the error number */
DosResult dos_allocate(uint16_t paragraphs)
{
    return dos_call(DOS_FUNCTION(DOS_ALLOC), paragraphs, 0, FARPTR(uint8_t, SEG_DATA, 0));
}

static void change_block(uint16_t ax, Segment segment, uint16_t paragraphs)
{
    Registers r;

    r.ax = ax;
    r.bx = paragraphs;
    r.es = PARAGRAPH(segment);
    r.ds = PARAGRAPH(SEG_DATA);
    r.cx = r.dx = r.si = r.di = r.bp = 0;
    call_interrupt(INT_DOS, &r);
}

void dos_free(Segment segment)
{
    change_block(DOS_FUNCTION(DOS_FREE), segment, 0);
}

void dos_resize(Segment segment, uint16_t paragraphs)
{
    change_block(DOS_FUNCTION(DOS_RESIZE), segment, paragraphs);
}

/* Ends the program */
void dos_exit(uint8_t code)
{
    dos_call(WORD(DOS_EXIT, code), 0, 0, FARPTR(uint8_t, SEG_DATA, 0));
}

void far *dos_get_vector(uint8_t number)
{
    Registers r;

    r.ax = WORD(DOS_GET_VECTOR, number);
    r.ds = r.es = PARAGRAPH(SEG_DATA);
    r.bx = r.cx = r.dx = r.si = r.di = r.bp = 0;
    call_interrupt(INT_DOS, &r);
    return MK_FP(r.es, r.bx);
}

void dos_set_vector(uint8_t number, void far *handler)
{
    dos_call(WORD(DOS_SET_VECTOR, number), 0, 0, handler);
}

static uint16_t video_call(uint16_t ax, uint16_t bx, uint16_t cx, Offset dx, Segment es)
{
    Registers r;

    r.ax = ax;
    r.bx = bx;
    r.cx = cx;
    r.dx = dx;
    r.es = PARAGRAPH(es);
    r.ds = PARAGRAPH(SEG_DATA);
    r.si = r.di = r.bp = 0;
    call_interrupt(INT_VIDEO, &r);
    return r.ax;
}

/* INT 10h, returns AX */
uint16_t bios_video_call(uint16_t ax, uint16_t bx, uint16_t cx, Offset dx)
{
    return video_call(ax, bx, cx, dx, SEG_DATA);
}

/* INT 10h functions with a table at ES:DX */
void bios_set_palette(uint16_t ax, uint16_t bx, uint16_t cx, uint8_t far *table)
{
    video_call(ax, bx, cx, FP_OFF(table), SEGMENT(FP_SEG(table)));
}
