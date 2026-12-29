/* Lines, rectangles and pixel addresses in the back buffer, clearing it, and the palette of the game. */
#include "leg.h"

/* 7912 Clears the back buffer */
void clear_back_buffer(void)
{
    uint16_t far *pixels = FARPTR(uint16_t, SEG_BACK_BUFFER, 0);
    register uint16_t words_left;

    for (words_left = SCREEN_WORDS; words_left; words_left--) *pixels++ = 0;
}

/* 7921 Sets the 16 colours of the game for the video type */
void set_game_palette(void)
{
    if (video_type > VIDEO_VGA) set_dac_registers(0, PALETTE_COLOURS, palette_dac);
    else if (video_type == VIDEO_VGA) {
        set_dac_registers(0, PALETTE_BLOCK, palette_dac);
        set_dac_registers(PALETTE_HIGH_DAC, PALETTE_BLOCK, vga_palette_high);
    } else if (video_type >= VIDEO_EGA_FIRST)                           /* BX is not used by this call */
        set_ega_registers(video_type, palette_ega);
    else set_cga_palette(palette_ega);    /* CGA palette 0; no table is used */
}

/* 79c8 Byte offset of a pixel in a plane, and its number in the byte (0 = left) */
PixelAddress pixel_to_offset(uint16_t x, uint16_t y)
{
    PixelAddress address;

    address.offset = y * SCREEN_ROW_BYTES + (x >> 3);
    address.bit = x & 7;
    return address;
}

/* 79e4 Filled rectangle in the back buffer */
void fill_rect(uint16_t x, uint8_t y, uint16_t width, uint16_t height, uint8_t colour)
{
    do draw_hline(x, y++, width, colour);
    while (--height != 0);
}

/* 79ef Rectangle, only the border */
void draw_rect_outline(uint16_t x, uint8_t y, uint16_t width, uint16_t height, uint8_t colour)
{
    draw_hline(x, y, width, colour);
    draw_vline(x, y, height, colour);
    draw_hline(x, y + height - 1, width, colour);
    draw_vline(x + width - 1, y, height, colour);
}

/* 7a09 Vertical line in the back buffer */
void draw_vline(uint16_t x, uint8_t y, uint16_t height, uint8_t colour)
{
    PixelAddress start = pixel_to_offset(x, y);
    uint8_t far *target;
    uint8_t pixel = PIXEL_LEFTMOST >> start.bit, plane;
    uint16_t rows_left;

    for (plane = 0; plane < SCREEN_PLANES; plane++, colour >>= 1, start.offset += PLANE_BYTES) {
        target = FARPTR(uint8_t, SEG_BACK_BUFFER, start.offset);
        rows_left = height;
        do {
            if (colour & 1) *target |= pixel;
            else *target &= ~pixel;
            target += SCREEN_ROW_BYTES;
        } while (--rows_left != 0);
    }
}

/* 7a57 Horizontal line in the back buffer: the pixels up to the next byte limit, whole bytes, the rest */
void draw_hline(uint16_t x, uint8_t y, uint16_t width, uint8_t colour)
{
    PixelAddress start = pixel_to_offset(x, y);
    uint8_t far *target = FARPTR(uint8_t, SEG_BACK_BUFFER, start.offset);
    uint8_t far *plane_target;
    uint16_t first_pixels, bytes, left;
    uint8_t pattern, plane, planes;

    if (start.bit) {
        first_pixels = PIXELS_PER_BYTE - start.bit;
        if (width < first_pixels) {
            plot_masked_byte_shifted(~(BYTE_ALL_PIXELS >> width), start.bit, colour, target);
            return;
        }
        width -= first_pixels;
        plot_masked_byte_shifted(BYTE_ALL_PIXELS, start.bit, colour, target);
        target++;
    }
    bytes = width / PIXELS_PER_BYTE;
    if (bytes) {
        planes = colour;
        plane_target = target;
        for (plane = 0; plane < SCREEN_PLANES; plane++, planes >>= 1, plane_target += PLANE_BYTES - bytes) {
            pattern = planes & 1 ? BYTE_ALL_PIXELS : 0;
            for (left = bytes; left; left--) *plane_target++ = pattern;
        }
        target += bytes;
    }
    width %= PIXELS_PER_BYTE;
    if (width) plot_masked_byte(~(BYTE_ALL_PIXELS >> width), colour, target);
}

/* 7a89 plot_masked_byte with a mask that is moved right first */
void plot_masked_byte_shifted(uint8_t mask, uint8_t first_bit, uint8_t colour, uint8_t far *dst)
{
    plot_masked_byte(mask >> first_bit, colour, dst);
}

/* 7a8b Gives the pixels of the mask in one byte a colour */
void plot_masked_byte(uint8_t mask, uint8_t colour, uint8_t far *dst)
{
    uint8_t plane;

    for (plane = 0; plane < SCREEN_PLANES; plane++, colour >>= 1, dst += PLANE_BYTES)
        if (colour & 1) *dst |= mask;
        else *dst &= ~mask;
}
