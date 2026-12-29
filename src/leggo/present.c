/* The way of a frame to the screen: work buffer -> back buffer with the message panel -> video memory of each video type. */
/* A buffer holds four planes of PLANE_BYTES; the CGA and Tandy conversion tables follow the back buffer in its segment. */
#include "leg.h"

/* The converters load ES once with the segment of the back buffer and read planes and tables through ES pointers.
   Far pointers would load it again for every byte. The finished row is on the stack until it is copied. */
#define PIXELS(plane)       (ES_PTR_AT(uint8_t, plane)[at])
#define TABLE(table, value) (ES_PTR_AT(uint16_t, table)[value])
#define REMAP(pixels)       (ES_PTR_AT(uint8_t, TANDY_REMAP)[(uint8_t)(pixels)])

/* Screen rows to show, by the parts that changed. The flags are cleared */
static uint16_t take_rows_to_present(void)
{
    uint16_t rows = PLAY_AREA_ROWS;

    if (present_flags & PRESENT_ACTION_BAR)
        rows = PLAY_AREA_BAR_ROWS;
    if (present_flags & PRESENT_MESSAGE_AREA)
        rows = SCREEN_ROWS;
    present_flags &= PRESENT_ROWS_CLEAR;
    return rows;
}

/* Clears the rest of the message panel, in all planes */
static void clear_message_rows(uint16_t rows, Offset start)
{
    uint16_t far *pos;
    uint16_t row, i;

    for (; start < PLANES_END; start += PLANE_BYTES) {
        pos = FARPTR(uint16_t, SEG_BACK_BUFFER, start);
        for (row = rows; row != 0; row--) {
            for (i = MSG_PANEL_WORDS; i != 0; i--)
                *pos++ = 0;
            pos++;                                      /* the status icons are to the right */
        }
    }
}

/* 5f2f Copies the play area to the back buffer. If the messages changed or scroll, draws the panel below it as well:
   a ring of 24 rows at the bottom of the work buffer that starts at message_ring_top */
void compose_frame(void)
{
    Offset plane, planes_end, ring_offset, to;
    uint16_t area_bytes;
    uint8_t rows_left, rows, rows_above, old_timer;

    area_bytes = (present_flags & PRESENT_ACTION_BAR ? PLAY_AREA_BAR_WORDS : PLAY_AREA_WORDS) * 2;
    planes_end = video_type == VIDEO_CGA ? PLANE2 : PLANES_END;
    for (plane = 0; plane < planes_end; plane += PLANE_BYTES)
        copy_bytes(FARPTR(uint8_t, SEG_BACK_BUFFER, plane), FARPTR(uint8_t, work_buffer_segment, plane), area_bytes);

    to = MSG_PANEL_OFFSET;
    rows_left = MSG_PANEL_ROWS;
    old_timer = message_timer;
    message_timer &= TIMER_MASK;
    if (message_timer != 0) {
        message_timer--;
        if (!(old_timer & SIGN_BIT))
            return;                                     /* bit7: the text changed */
    } else if (message_rows_pending == 0) {
        if (present_flags & PRESENT_MESSAGES_CLEARED)
            return;
        present_flags |= PRESENT_MESSAGES_CLEARED;
    } else {
        /* scrolls by two rows; more rows than the panel has: the old picture moves up first */
        if (message_rows_pending >= MSG_RING_WRAP) {
            rows_above = message_rows_pending - MSG_ROWS_BEFORE_SCROLL;
            rows_left -= rows_above;
            to = copy_message_rows(rows_above, MSG_PANEL_OFFSET_ROW2, SEG_BACK_BUFFER, to, SEG_BACK_BUFFER);
        } else
            message_ring_top += 2;
        message_rows_pending -= 2;
        if (message_ring_top >= MSG_RING_WRAP)
            message_ring_top -= MSG_PANEL_ROWS;
        if (!(message_rows_pending & 7))
            message_timer = MSG_LINE_DELAY;             /* a whole line is up */
    }

    present_flags |= PRESENT_MESSAGE_AREA;
    if (message_rows_pending != 0) {
        rows = message_rows_pending;
        if (rows > rows_left)
            rows = rows_left;
        rows_left -= rows;
        ring_offset = (message_ring_top + MSG_PANEL_ROW) * SCREEN_ROW_BYTES;
        if (message_ring_top + rows >= MSG_PANEL_ROWS) {
            rows_above = MSG_PANEL_ROWS - message_ring_top;         /* the ring ends within these rows */
            to = copy_message_rows(rows_above, ring_offset, work_buffer_segment, to, SEG_BACK_BUFFER);
            rows -= rows_above;
            ring_offset = MSG_PANEL_OFFSET;
        }
        to = copy_message_rows(rows, ring_offset, work_buffer_segment, to, SEG_BACK_BUFFER);
    }
    if (rows_left != 0)
        clear_message_rows(rows_left, to);
}

/* 603c Copies rows of the message panel, 38 bytes in all planes. Returns the offset behind the last row in plane 0 */
Offset copy_message_rows(uint8_t rows, Offset src, Segment src_segment, Offset dst, Segment dst_segment)
{
    Offset from, to;
    uint8_t left;

    if (rows == 0)
        return dst;
    for (from = src, to = dst; from < PLANES_END; from += PLANE_BYTES, to += PLANE_BYTES)
        for (left = 0; left < rows; left++)
            copy_bytes(FARPTR(uint8_t, dst_segment, to + left * SCREEN_ROW_BYTES), FARPTR(uint8_t, src_segment, from + left * SCREEN_ROW_BYTES), MSG_PANEL_WORDS * 2);
    return dst + rows * SCREEN_ROW_BYTES;
}

/* 606f All planes in use, the last one first */
void copy_work_to_compose(void)
{
    int16_t plane;

    for (plane = video_type == VIDEO_CGA ? PLANE1 : PLANE3; plane >= 0; plane -= PLANE_BYTES)
        copy_bytes(FARPTR(uint8_t, SEG_BACK_BUFFER, plane), FARPTR(uint8_t, work_buffer_segment, plane), PLANE_BYTES);
}

/* 6097 */
void copy_compose_to_work(void)
{
    copy_bytes(FARPTR(uint8_t, work_buffer_segment, 0), FARPTR(uint8_t, SEG_BACK_BUFFER, 0), SCREEN_WORDS * 2);
}

/* 60ab Shows all 200 rows */
void present_full_screen(void)
{
    present_flags = PRESENT_ACTION_BAR | PRESENT_MESSAGE_AREA;
    present_screen();
}

/* EGA and VGA: all planes into the hidden page. The timer interrupt flips the pages */
static void present_planar(void)
{
    Segment page;
    Offset plane;
    uint16_t mask;

    while (page_flip_pending)
        ;
    page = ega_draw_page_segment;
    mask = SEQ_MASK_PLANE0;
    for (plane = 0; plane < PLANES_END; plane += PLANE_BYTES) {
        sequencer_mask_shadow = mask;
        disable();
        outportb(PORT_VGA_SEQ, LOW(mask));
        outportb(PORT_VGA_SEQ + 1, HIGH(mask));
        enable();
        copy_to_vga(VGA_PTR_AT(uint8_t, page, 0), FARPTR(uint8_t, SEG_BACK_BUFFER, plane), PLANE_BYTES);
        mask += mask & KEEP_HIGH_BYTE;                          /* next plane bit in the high byte */
    }
    page_flip_pending = PAGE_FLIP_REQUESTED;
}

/* MCGA mode 13h, one byte per pixel. INTRO never selects this video type */
static void present_mcga(void)
{
    uint8_t far *src = FARPTR(uint8_t, SEG_BACK_BUFFER, 0);
    uint8_t far *screen = FARPTR(uint8_t, SEG_VGA, 0);
    uint16_t at;
    uint8_t plane0, plane1, plane2, plane3, bit, colour;

    for (at = 0; at < PLANE_BYTES; at++) {
        plane0 = src[at];
        plane1 = src[PLANE1 + at];
        plane2 = src[PLANE2 + at];
        plane3 = src[PLANE3 + at];
        for (bit = PIXEL_LEFTMOST; bit != 0; bit >>= 1) {
            colour = 0;
            if (plane0 & bit) colour = PLANE0_BIT;
            if (plane1 & bit) colour |= PLANE1_BIT;
            if (plane2 & bit) colour |= PLANE2_BIT;
            if (plane3 & bit) colour |= PLANE3_BIT;
            *screen++ = colour;
        }
    }
}

/* Would the pointer stay in the message area, which is not painted this time? Then it must be erased first */
static bool8 is_pointer_left_behind(void)
{
    return !(present_flags & PRESENT_MESSAGE_AREA) && pointer_y >= MSG_POINTER_ROW;
}

/* 60b1 Shows the back buffer: all of it on EGA and VGA, else the rows given by present_flags */
void present_screen(void)
{
    SHOWING_FRAME();
    if (video_type == VIDEO_MCGA)
        present_mcga();
    else if (video_type >= VIDEO_FIRST_PLANAR)
        present_planar();
    else if (video_type == VIDEO_CGA) {
        page_flip_pending = PAGE_FLIP_REQUESTED;                       /* here: the interrupt must not draw the pointer now */
        if (is_pointer_left_behind())
            erase_pointer_cga();
        present_cga(0, FARPTR(PlanarBytes, SEG_BACK_BUFFER, 0), FARPTR(uint8_t, SEG_CGA_VIDEO, 0));
        draw_pointer_cga();
        page_flip_pending = 0;
    } else {
        page_flip_pending = PAGE_FLIP_REQUESTED;
        if (is_pointer_left_behind())
            erase_pointer_tandy();
        present_tandy(FARPTR(PlanarBytes, SEG_BACK_BUFFER, 0), FARPTR(uint8_t, SEG_CGA_VIDEO, 0));
        draw_pointer_tandy();
        page_flip_pending = 0;
    }
}

/* 61f9 Two planes to 2 bits per pixel, in two interlaced banks. zero: high byte of the table index, always 0 */
void present_cga(uint8_t zero, PlanarBytes far *src, uint8_t far *dst)
{
    uint16_t line[SCREEN_ROW_BYTES];
    register Offset at = OFFSET_IN(SEG_BACK_BUFFER, src);
    register uint16_t i;
    uint16_t rows = take_rows_to_present();
    Offset to = OFFSET_IN(SEG_CGA_VIDEO, dst);

    for (; rows != 0; rows--) {
        LOAD_ES(SEG_BACK_BUFFER);
        for (i = 0; i < SCREEN_ROW_BYTES; i++, at++)
            line[i] = TABLE(CGA_TABLE_PLANE1, PIXELS(PLANE1)) | TABLE(CGA_TABLE_PLANE0, PIXELS(0));
        copy_bytes(FARPTR(uint8_t, SEG_CGA_VIDEO, to), (uint8_t far *)line, CGA_ROW_BYTES);
        to ^= CGA_BANK_SIZE;
        if (!(to & CGA_BANK_SIZE))
            to += CGA_ROW_BYTES;
    }
}

/* 6276 Four planes to 4 bits per pixel, in four interlaced banks. The tables spread the 8 pixels of a plane byte over
   two words; the finished pixel pairs are translated to Tandy colours */
void present_tandy(PlanarBytes far *src, uint8_t far *dst)
{
    uint8_t line[4 * SCREEN_ROW_BYTES];
    register Offset at = OFFSET_IN(SEG_BACK_BUFFER, src);
    uint16_t rows = take_rows_to_present();
    Offset to = OFFSET_IN(SEG_CGA_VIDEO, dst);
    uint16_t left, right;
    uint16_t i;
    uint8_t plane0, plane1, plane2, plane3;

    for (; rows != 0; rows--) {
        LOAD_ES(SEG_BACK_BUFFER);
        for (i = 0; i < 4 * SCREEN_ROW_BYTES; i += 4, at++) {
            plane0 = PIXELS(0);
            plane1 = PIXELS(PLANE1);
            plane2 = PIXELS(PLANE2);
            plane3 = PIXELS(PLANE3);
            left = TABLE(TANDY_P3_LEFT, plane3) | TABLE(TANDY_P2_LEFT, plane2)
                 | TABLE(TANDY_P1_LEFT, plane1) | TABLE(TANDY_P0_LEFT, plane0);
            right = TABLE(TANDY_P3_RIGHT, plane3) | TABLE(TANDY_P2_RIGHT, plane2)
                  | TABLE(TANDY_P1_RIGHT, plane1) | TABLE(TANDY_P0_RIGHT, plane0);
            line[i] = REMAP(left);
            line[i + 1] = REMAP(left >> 8);
            line[i + 2] = REMAP(right);
            line[i + 3] = REMAP(right >> 8);
        }
        copy_bytes(FARPTR(uint8_t, SEG_CGA_VIDEO, to), (uint8_t far *)line, 4 * SCREEN_ROW_BYTES);
        to += CGA_BANK_SIZE;
        if (to >= TANDY_BANKS_END)
            to -= TANDY_BANK_WRAP;
    }
}
