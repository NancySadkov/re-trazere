/* Pictures and text on the draw page (EGA/VGA) or in the back buffer (CGA and Tandy) */
#include "program.h"

/* Copies a picture of 4 planes from a source whose rows are source_skip bytes longer. size: rows (high byte) and bytes per row */
void blit_window(uint8_t far *source, uint16_t source_skip, Offset screen_offset, uint16_t size)
{
    uint16_t planes = SCREEN_PLANES, plane, row;
    uint16_t width = LOW(size);
    VGA_PTR(uint8_t) dest;

    if (video_type == VIDEO_CGA) planes = 2;
    for (plane = 0; plane < planes; plane++) {
        if (video_type >= VIDEO_FIRST_PLANAR) {
            sequencer_map_mask_shadow = WORD(1 << plane, SEQ_REG_MAP_MASK);
            disable();
            set_vga_register(PORT_VGA_SEQ, sequencer_map_mask_shadow);
            enable();
            dest = VGA_PTR_AT(uint8_t, draw_page_segment, screen_offset);
        }
        else
            dest = VGA_PTR_AT(uint8_t, back_buffer_segment, screen_offset + plane * PLANE_BYTES);
        for (row = HIGH(size); row != 0; row--) {
            copy_to_vga(dest, source, width);
            source += width + source_skip;
            dest += SCREEN_ROW_BYTES;
        }
    }
}

/* 0483 */
void blit_planar_rect(uint8_t far *source, Offset screen_offset, uint16_t size)
{
    blit_window(source, 0, screen_offset, size);
}

/* 128f EGA/VGA: the background to the draw page. CGA, Tandy: the back buffer to the screen */
void copy_buffer_to_page(void)
{
    uint8_t far *source = picture_buffer;
    uint16_t plane;

    if (video_type < VIDEO_FIRST_PLANAR) {
        if (video_type == VIDEO_CGA) convert_picture_cga(picture_buffer);
        else convert_picture_tandy(picture_buffer);
        return;
    }
    while (page_flip_pending) ;
    for (plane = 0; plane < SCREEN_PLANES; plane++) {
        sequencer_map_mask_shadow = WORD(1 << plane, SEQ_REG_MAP_MASK);
        disable();
        set_vga_register(PORT_VGA_SEQ, sequencer_map_mask_shadow);
        enable();
        copy_to_vga(VGA_PTR_AT(uint8_t, draw_page_segment, 0), source, PLANE_BYTES);
        source += PLANE_BYTES;
    }
    page_flip_pending = PAGE_FLIP_REQUESTED;
}

/* 13a0 */
TextPlace print_text(uint8_t *text, Offset text_pos)
{
    return print_text_ds(text, text_pos);
}

/* 13a5 Prints up to a control code that ends the text; returns the place 2 bytes behind this code */
TextPlace print_text_ds(uint8_t *text, Offset text_pos)
{
    TextPlace place;
    TextCodeResult code;
    uint8_t ch;

    for (;;) {
        ch = *text++;
        if (ch & SIGN_BIT) {
            code = text_control_code(ch, text, text_pos);
            text = code.next;
            text_pos = code.text_pos;
            if (code.end) break;
        }
        else
            text_pos = draw_text_char(ch, text_pos);
    }
    place.next = text;
    place.text_pos = text_pos;
    return place;
}

/* 13b5 */
TextCodeResult text_control_code(TextCode code, uint8_t *args, Offset text_pos)
{
    TextCodeResult result;
    uint8_t value = *args++;

    result.end = FALSE;
    switch (code) {
    case TXT_COLOUR: text_color = value; break;
    case TXT_BACKGROUND: text_background_color = value; break;
    case TXT_CURSOR: text_pos = *args++ * SCREEN_WIDTH + value; break;          /* column, pixel row */
    case TXT_NUMBER:                                            /* high word first */
        text_pos = print_number(WORD(args[0], value), WORD(args[2], args[1]), text_pos);
        args += 3;
        break;
    default: result.end = TRUE;
    }
    result.next = args;
    result.text_pos = text_pos;
    return result;
}

static void near combine_byte(VGA_PTR(uint8_t) screen, uint8_t value)
{
    uint8_t latch = *screen;

    *screen = value;
}

/* 146c Draws an 8x8 character; returns the place of the next one */
Offset draw_text_char(uint8_t ch, Offset text_pos)
{
    uint8_t *glyph = &font_8x8[ch * GLYPH_ROWS];
    VGA_PTR(uint8_t) screen = VGA_PTR_AT(uint8_t, draw_page_segment, text_pos);
    uint16_t row;

    if (video_type < VIDEO_FIRST_PLANAR)
        return draw_glyph_in_buffer(FARPTR(uint8_t, back_buffer_segment, 0), ch, text_pos, text_color, text_background_color, text_opaque);
    for (row = GLYPH_ROWS; row != 0; row--) {
        if (text_opaque) {                                      /* not used. Original bug: writes 0fh, not 0, to clear the row */
            set_vga_register(PORT_VGA_GC, GC_FUNCTION_REPLACE);
            set_vga_register(PORT_VGA_SEQ, SEQ_MAP_MASK_ALL);
            combine_byte(screen, ALL_PLANES);
            set_vga_register(PORT_VGA_SEQ, WORD(text_background_color, SEQ_REG_MAP_MASK));
            combine_byte(screen, ~*glyph);
        }
        set_vga_register(PORT_VGA_SEQ, SEQ_MAP_MASK_ALL);
        set_vga_register(PORT_VGA_GC, GC_FUNCTION_AND);
        combine_byte(screen, ~*glyph);
        set_vga_register(PORT_VGA_GC, GC_FUNCTION_OR);
        set_vga_register(PORT_VGA_SEQ, WORD(text_color, SEQ_REG_MAP_MASK));
        combine_byte(screen, *glyph++);
        screen += SCREEN_ROW_BYTES;
    }
    set_vga_register(PORT_VGA_GC, GC_FUNCTION_REPLACE);
    return text_pos + 1;
}

/* 150d Prints a number of up to 30 bits without leading zeros. Bit 15 of value_high: a blank in front of it, bit 14: a minus sign */
Offset print_number(uint16_t value_high, uint16_t value_low, Offset text_pos)
{
    uint32_t value;
    int16_t power;
    bool8 printed = FALSE;
    uint8_t digit;

    if (HIGH(value_high) & NUM_LEADING_SPACE) text_pos = draw_text_char(CHAR_SPACE, text_pos);
    if (HIGH(value_high) & NUM_MINUS) text_pos = draw_text_char(CHAR_MINUS, text_pos);
    value = ((uint32_t)(value_high & WORD(NUM_VALUE_MASK, KEEP_LOW_BYTE)) << WORD_BITS) | value_low;
    if (value == 0) return draw_text_char(CHAR_0, text_pos);
    for (power = sizeof(powers_of_ten) / sizeof(powers_of_ten[0]) - 1; power >= 0; power--) {
        for (digit = CHAR_0; value >= powers_of_ten[power]; digit++) value -= powers_of_ten[power];
        if (digit != CHAR_0 || printed) {
            printed = TRUE;
            text_pos = draw_text_char(digit, text_pos);
        }
    }
    return text_pos;
}
