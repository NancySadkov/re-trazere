/* Pictures of 4 planes in memory: XOR animation frames, conversion to CGA and Tandy screens, text. LEGPIC and SELECT */
#include "program.h"

void copy_far(void far *to, void far *from, uint16_t bytes)
{
    copy_bytes(to, from, bytes);
}

/* LEGPIC 05cf, SELECT 0442. Applies one frame of an animation; returns the place behind it. Bytes other than 0 are XORed to the
   picture, 0 n skips n bytes, 0 0 is the end. Applying a frame twice takes it back. */
uint8_t far *apply_xor_delta(uint8_t far *delta, uint8_t far *picture)
{
    uint8_t value;

    for (;;) {
        value = *delta++;
        if (value != 0)
            *picture++ ^= value;
        else {
            value = *delta++;
            if (value == 0) return delta;
            picture += value;
        }
    }
}

/* Start of the frame in front of a place in the data, found by the end 0 0 of the frame before it. LEGPIC 057f, SELECT 0403 */
uint8_t far *previous_xor_delta(uint8_t far *delta)
{
    delta -= 2;                                                 /* over the end of the frame itself */
    do {
        while (*--delta != 0) ;
        delta--;
    } while (*delta != 0);
    if (delta[-1] == 0) delta--;
    return delta + 2;
}

/* LEGPIC 07fb, SELECT 12d5. Shows planes 0 and 1 in CGA mode 4 */
void convert_picture_cga(uint8_t far *picture)
{
    uint16_t far *screen;
    Offset offset = 0;
    int16_t row, column;

    for (row = 0; row < SCREEN_ROWS; row++) {
        screen = FARPTR(uint16_t, SEG_CGA_VIDEO, offset);
        for (column = 0; column < SCREEN_ROW_BYTES; column++) {
            *screen++ = cga_plane1_table[picture[PLANE1_OFFSET]] | cga_plane0_table[picture[0]];
            picture++;
        }
        offset ^= CGA_BANK_BYTES;                               /* odd rows are in the second bank */
        if (!(offset & CGA_BANK_BYTES)) offset += CGA_ROW_BYTES;
    }
}

/* LEGPIC 0844, SELECT 131d. Shows all planes in Tandy mode 9: two pixels per byte, four banks */
void convert_picture_tandy(uint8_t far *picture)
{
    uint8_t far *screen;
    Offset offset = 0;
    uint16_t left, right;
    int16_t row, column;

    for (row = 0; row < SCREEN_ROWS; row++) {
        screen = FARPTR(uint8_t, SEG_CGA_VIDEO, offset);
        for (column = 0; column < SCREEN_ROW_BYTES; column++) {
            left = tandy_plane3_left[picture[PLANE3_OFFSET]] | tandy_plane2_left[picture[PLANE2_OFFSET]]
                | tandy_plane1_left[picture[PLANE1_OFFSET]] | tandy_plane0_left[picture[0]];
            right = tandy_plane3_right[picture[PLANE3_OFFSET]] | tandy_plane2_right[picture[PLANE2_OFFSET]]
                | tandy_plane1_right[picture[PLANE1_OFFSET]] | tandy_plane0_right[picture[0]];
            *screen++ = tandy_color_remap[LOW(left)];
            *screen++ = tandy_color_remap[HIGH(left)];
            *screen++ = tandy_color_remap[LOW(right)];
            *screen++ = tandy_color_remap[HIGH(right)];
            picture++;
        }
        offset += CGA_BANK_BYTES;
        if (offset >= TANDY_BANKS_BYTES) offset -= TANDY_BANKS_REWIND;
    }
}

/* LEGPIC 0665, SELECT 1405. Draws an 8x8 character into the 4 planes of a picture; returns the place of the next character */
Offset draw_glyph_in_buffer(uint8_t far *buffer, uint8_t ch, Offset text_pos, uint8_t colour, uint8_t background, bool8 opaque)
{
    uint8_t *glyph = &font_8x8[ch * GLYPH_ROWS];
    uint8_t far *place = buffer + text_pos + PLANE3_OFFSET;
    uint8_t bits, value, plane;
    int16_t row;

    if (!opaque) background = 0;
    for (row = 0; row < GLYPH_ROWS; row++) {
        bits = *glyph++;
        for (plane = 8; plane != 0; plane >>= 1) {
            value = opaque ? 0 : *place & ~bits;
            if (plane & colour) value |= bits;
            if (plane & background) value |= ~bits;
            *place = value;
            place -= PLANE_BYTES;
        }
        place += SCREEN_PLANES * PLANE_BYTES + SCREEN_ROW_BYTES;
    }
    return text_pos + 1;
}
