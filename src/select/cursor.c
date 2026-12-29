/* Drawing of the pointer over the picture, page flipping and the wait for the screen */
#include "program.h"

/* Writes a byte that the graphics controller combines with the screen */
static void near combine_byte(VGA_PTR(uint8_t) screen, uint8_t value)
{
    uint8_t latch = *screen;

    *screen = value;
}

/* 0d28 */
void save_and_draw_cursor(void)
{
    if (video_type >= VIDEO_FIRST_PLANAR) draw_cursor_ega();
    else if (video_type == VIDEO_CGA) draw_cursor_cga();
    else draw_cursor_tandy();
}

/* Next row of a Tandy screen */
static Offset near next_tandy_row(Offset offset)
{
    offset += CGA_BANK_BYTES;
    if (offset >= TANDY_BANKS_BYTES) offset -= TANDY_BANKS_REWIND;
    return offset;
}

/* 0d3e */
void draw_cursor_tandy(void)
{
    uint8_t far *screen;
    uint8_t far *image = cursor_tandy_images;
    uint8_t *saved = (uint8_t *)cursor_save_buffer_a.pixels;
    Offset offset;
    uint16_t row, i;

    drawn_pointer_y = pointer_y;
    drawn_pointer_x = pointer_x;
    offset = (pointer_y & TANDY_ROW_GROUP_MASK) * SCREEN_ROW_BYTES + (pointer_y & 3) * CGA_BANK_BYTES + pointer_x / 2;
    cursor_save_buffer_a.screen_offset = offset;
    if (pointer_x & 1) image += CURSOR_TANDY_PHASE_BYTES;
    for (row = CURSOR_ROWS; row != 0; row--) {
        screen = FARPTR(uint8_t, SEG_CGA_VIDEO, offset);
        for (i = 0; i < TANDY_CURSOR_BYTES; i++) {
            *saved++ = screen[i];
            screen[i] = (screen[i] & image[TANDY_CURSOR_BYTES * CURSOR_ROWS]) | image[0];
            image++;
        }
        offset = next_tandy_row(offset);
    }
}

/* 0dc9 */
void restore_cursor_background(void)
{
    if (video_type >= VIDEO_FIRST_PLANAR) restore_cursor_ega();
    else if (video_type == VIDEO_CGA) restore_cursor_cga();
    else restore_cursor_tandy();
}

/* 0ddf */
void restore_cursor_tandy(void)
{
    uint8_t far *screen;
    uint8_t *saved = (uint8_t *)cursor_save_buffer_a.pixels;
    Offset offset = cursor_save_buffer_a.screen_offset;
    uint16_t row, i;

    for (row = CURSOR_ROWS; row != 0; row--) {
        screen = FARPTR(uint8_t, SEG_CGA_VIDEO, offset);
        for (i = 0; i < TANDY_CURSOR_BYTES; i++) screen[i] = *saved++;
        offset = next_tandy_row(offset);
    }
}

/* Next row of a CGA screen */
static Offset near next_cga_row(Offset offset)
{
    offset ^= CGA_BANK_BYTES;
    if (offset < CGA_BANK_BYTES) offset += CGA_ROW_BYTES;
    return offset;
}

/* 0e09 */
void draw_cursor_cga(void)
{
    PixelAddress address;
    uint8_t far *screen;
    uint8_t far *image;
    uint8_t *saved = (uint8_t *)cursor_save_buffer_a.pixels;
    Offset offset;
    uint16_t row, i;

    drawn_pointer_y = pointer_y;
    drawn_pointer_x = pointer_x;
    address = screen_offset(pointer_x * 2, pointer_y & CGA_ROW_PAIR_MASK);      /* two bits per pixel */
    if (pointer_y & 1) address.offset |= CGA_BANK_BYTES;
    cursor_save_buffer_a.screen_offset = address.offset;
    offset = address.offset;
    image = cursor_cga_images + address.bit / 2 * CURSOR_CGA_IMAGE_BYTES;
    for (row = CURSOR_ROWS; row != 0; row--) {
        screen = FARPTR(uint8_t, SEG_CGA_VIDEO, offset);
        for (i = 0; i < CGA_CURSOR_BYTES; i++) {
            *saved++ = screen[i];
            screen[i] = (screen[i] & image[CGA_CURSOR_BYTES * CURSOR_ROWS]) | image[0];
            image++;
        }
        offset = next_cga_row(offset);
    }
}

/* 0e81 */
void restore_cursor_cga(void)
{
    uint8_t far *screen;
    uint8_t *saved = (uint8_t *)cursor_save_buffer_a.pixels;
    Offset offset = cursor_save_buffer_a.screen_offset;
    uint16_t row, i;

    for (row = CURSOR_ROWS; row != 0; row--) {
        screen = FARPTR(uint8_t, SEG_CGA_VIDEO, offset);
        for (i = 0; i < CGA_CURSOR_BYTES; i++) screen[i] = *saved++;
        offset = next_cga_row(offset);
    }
}

/* 0eac Takes the pointer off the visible page */
void restore_cursor_ega(void)
{
    write_cursor_background_ega(OTHER_PAGE(draw_page_segment), cursor_save_ptr);
}

/* 0eba */
void write_cursor_background_ega(Segment page_segment, CursorBackground *saved)
{
    uint16_t *pixels = saved->pixels;
    VGA_PTR(uint16_t) screen;
    uint16_t mask, row;

    for (mask = SEQ_MAP_MASK_PLANE3; mask >= SEQ_MAP_MASK_PLANE0; mask = WORD(HIGH(mask) >> 1, SEQ_REG_MAP_MASK)) {
        set_vga_register(PORT_VGA_SEQ, mask);
        screen = VGA_PTR_AT(uint16_t, page_segment, saved->screen_offset);
        for (row = CURSOR_ROWS; row != 0; row--) {
            *screen = *pixels++;
            screen += SCREEN_ROW_BYTES / 2;
        }
    }
}

/* 16 rows of the pointer, moved to the right by some pixels */
static void near combine_cursor_plane(VGA_PTR(uint8_t) screen, uint16_t far *rows, uint16_t shift, uint16_t invert)
{
    uint16_t row, pixels;

    for (row = CURSOR_ROWS; row != 0; row--) {
        pixels = *rows++;
        pixels = ((pixels >> shift) | (pixels << (WORD_BITS - shift))) ^ invert;
        combine_byte(screen, LOW(pixels));
        combine_byte(screen + 1, HIGH(pixels));
        screen += SCREEN_ROW_BYTES;
    }
}

/* 0ee2 Keeps the background of the visible page and draws the pointer: AND with the shape, then OR with each plane */
void draw_cursor_ega(void)
{
    PixelAddress address;
    CursorBackground *saved = cursor_save_ptr;
    uint16_t *pixels = saved->pixels;
    VGA_PTR(uint8_t) screen;
    uint16_t far *plane_rows = cursor_ega_planes;
    Segment page = OTHER_PAGE(draw_page_segment);
    uint16_t mask, row;
    int16_t plane;

    drawn_pointer_x = pointer_x;
    drawn_pointer_y = pointer_y;
    address = screen_offset(pointer_x, pointer_y);
    saved->screen_offset = address.offset;
    for (plane = SCREEN_PLANES - 1; plane >= 0; plane--) {
        set_vga_register(PORT_VGA_GC, GC_READ_PLANE0 + WORD(plane, 0));
        screen = VGA_PTR_AT(uint8_t, page, address.offset);
        for (row = CURSOR_ROWS; row != 0; row--) {
            *pixels++ = *(VGA_PTR(uint16_t))screen;
            screen += SCREEN_ROW_BYTES;
        }
    }
    screen = VGA_PTR_AT(uint8_t, page, address.offset);
    set_vga_register(PORT_VGA_GC, GC_FUNCTION_AND);
    set_vga_register(PORT_VGA_SEQ, SEQ_MAP_MASK_ALL);
    combine_cursor_plane(screen, cursor_ega_mask, address.bit, WORD_ALL_PIXELS);
    set_vga_register(PORT_VGA_GC, GC_FUNCTION_OR);
    for (mask = SEQ_MAP_MASK_PLANE3; mask >= SEQ_MAP_MASK_PLANE0; mask = WORD(HIGH(mask) >> 1, SEQ_REG_MAP_MASK)) {
        set_vga_register(PORT_VGA_SEQ, mask);
        combine_cursor_plane(screen, plane_rows, address.bit, 0);
        plane_rows += CURSOR_ROWS;
    }
    set_vga_register(PORT_VGA_GC, GC_FUNCTION_REPLACE);
    set_vga_register(PORT_VGA_SEQ, sequencer_map_mask_shadow);
}

static void near wait_retrace_start(void)
{
    while (!(read_video_status() & STATUS_VERTICAL_RETRACE)) ;
}

static void near wait_retrace_end(void)
{
    while (read_video_status() & STATUS_VERTICAL_RETRACE) ;
}

static bool8 near pointer_has_moved(void)
{
    return drawn_pointer_x != pointer_x || drawn_pointer_y != pointer_y;
}

/* 0fbf A new picture has removed the pointer already */
void update_cursor_tandy(void)
{
    update_pointer();
    if (!page_flip_pending) {
        if (!pointer_has_moved()) return;
        restore_cursor_tandy();
    }
    draw_cursor_tandy();
}

static void near update_cursor_cga(void)
{
    update_pointer();
    if (!page_flip_pending) {
        if (!pointer_has_moved()) return;
        restore_cursor_cga();
    }
    draw_cursor_cga();
}

/* 0fea */
void update_screen_cga_tandy(void)
{
    wait_retrace_start();
    if (page_flip_pending) copy_buffer_to_page();
    if (video_type != VIDEO_CGA) update_cursor_tandy();
    else update_cursor_cga();
    page_flip_pending = FALSE;
    if (!(ui_flags & UI_SCROLLING)) {                           /* no more waiting while the portrait scrolls */
        wait_retrace_end();
        wait_retrace_start();
    }
}

/* 1062 The picture in the draw page is ready */
void flip_page(void)
{
    page_flip_pending = PAGE_FLIP_REQUESTED;
    update_screen();
}

/* Shows the finished page with the pointer on it and takes the pointer off the other one */
static void near flip_ega_page(void)
{
    CursorBackground *old_background;

    page_flip_pending = FALSE;
    update_pointer();
    old_background = cursor_save_ptr;
    cursor_save_ptr = old_background == &cursor_save_buffer_a ? &cursor_save_buffer_b : &cursor_save_buffer_a;
    draw_page_segment = OTHER_PAGE(draw_page_segment);          /* draw_cursor_ega draws on the other page */
    draw_cursor_ega();
    set_page_start(HIGH(PARAGRAPH(draw_page_segment)) & EGA_PAGE_TOGGLE ? 0 : HIGH(EGA_PAGE1_START_WORD), 0);
    wait_retrace_start();
    write_cursor_background_ega(draw_page_segment, old_background);
}

/* 1068 One frame of the screen: pointer, and the new page if there is one */
void update_screen(void)
{
    SHOWING_FRAME();
    if (frame_delay != 0) frame_delay--;
    if (video_type < VIDEO_FIRST_PLANAR) {
        update_screen_cga_tandy();
        return;
    }
    if (page_flip_pending)
        flip_ega_page();
    else {
        wait_retrace_start();
        update_pointer();
        if (pointer_has_moved()) {
            restore_cursor_ega();
            draw_cursor_ega();
        }
    }
    wait_retrace_end();
}

/* 1171 */
PixelAddress screen_offset(uint16_t x, uint16_t y)
{
    PixelAddress address;

    address.offset = y * SCREEN_ROW_BYTES + x / 8;
    address.bit = x % 8;
    return address;
}

/* 118d The program contains the CGA pointer for one position only: three more, each moved by a pixel. For Tandy the pictures are copied
   to a place where nobody reads them */
void prepare_cursor_images(void)
{
    uint8_t far *from = cursor_cga_images;
    uint8_t far *to = cursor_cga_images + CURSOR_CGA_IMAGE_BYTES;
    uint16_t row;

    if (video_type == VIDEO_CGA)
        for (row = CURSOR_CGA_ROWS; row != 0; row--) {
            to[0] = (from[2] << 6) | (from[0] >> 2);
            to[1] = (from[0] << 6) | (from[1] >> 2);
            to[2] = (from[1] << 6) | (from[2] >> 2);
            from += CGA_CURSOR_BYTES;
            to += CGA_CURSOR_BYTES;
        }
    else if (video_type < VIDEO_FIRST_PLANAR)
        copy_far(cursor_cga_images, cursor_tandy_images, 2 * CURSOR_TANDY_WORDS);
}
