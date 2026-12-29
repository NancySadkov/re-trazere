/* Mouse pointer: input from mouse or keys (called by the timer interrupt), drawing and erasing on the visible screen.
   The screen contents under the pointer are kept in pointer_save_under. */
#include "leg.h"

/* held = POINTER_HELD while a button is down. A click stays set until the program clears it; nothing changes before */
static void update_button_state(uint8_t held)
{
    uint8_t old_state = pointer_button_state;

    if (old_state & POINTER_CLICK)
        return;
    if (held && !(old_state & POINTER_HELD))
        held |= POINTER_CLICK;
    pointer_button_state = held;
}

static void poll_mouse(void)
{
    MouseState mouse = read_mouse();

    mouse.x >>= 1;
    if (mouse.x >= POINTER_MAX_X)
        mouse.x = POINTER_MAX_X;
    if (mouse.y >= POINTER_MAX_Y)
        mouse.y = POINTER_MAX_Y;
    pointer_x = mouse.x;
    pointer_y = mouse.y;
    update_button_state((mouse.buttons & 3) ? POINTER_HELD : 0);
}

/* 0507 Reads the mouse or moves the pointer with the keys: 2 to 5 pixels per tick, faster after every 12 ticks */
void poll_pointer_input(void)
{
    uint8_t keys, previous, moves;
    uint8_t speed = 2, count = 0;
    uint16_t x, y;

    if (locator_type != LOCATOR_KEYBOARD) {
        poll_mouse();
        return;
    }
    keys = pointer_key_state.now;
    previous = pointer_key_state.previous;
    if (keys != 0) {
        if (previous == keys) {
            speed = pointer_key_speed;
            count = pointer_key_accel_count + 1;
            if (count >= POINTER_ACCEL_TICKS) {
                count = 0;
                if (speed < POINTER_MAX_SPEED)
                    speed++;
            }
        }
        moves = (keys & PKEY_KP5) >> 1 | keys;
        y = pointer_y;
        x = pointer_x;
        if (moves & PKEY_UP)
            y = y < speed ? 0 : y - speed;
        if (moves & PKEY_DOWN) {
            y += speed;
            if (y >= POINTER_MAX_Y)
                y -= speed;
        }
        if (moves & PKEY_LEFT)
            x = x < speed ? x - speed + POINTER_MAX_X : x - speed;
        /* Original bug: after a step to the right the loop goes on with the fire keys, so with one of them held the
           pointer moves right two or three times as fast */
        for (moves >>= 3; moves & 1; moves >>= 1) {
            x += speed;
            if (x >= POINTER_MAX_X) {
                x -= POINTER_MAX_X;
                break;
            }
        }
        pointer_x = x;
        pointer_y = y;
    }
    pointer_key_speed = speed;
    pointer_key_accel_count = count;
    pointer_key_state.now = keys;
    pointer_key_state.previous = keys;
    update_button_state((keys & (PKEY_KP5 | PKEY_CTRL)) ? POINTER_HELD : 0);
}

/* 069a Draws the pointer for the video type */
void draw_mouse_pointer(void)
{
    if (video_type >= VIDEO_FIRST_PLANAR)
        draw_pointer_ega();
    else if (video_type == VIDEO_CGA)
        draw_pointer_cga();
    else
        draw_pointer_tandy();
}

/* 06b0 Tandy: 16 rows of 5 bytes, 4 interlaced banks; a second picture for odd x */
void draw_pointer_tandy(void)
{
    Offset offset;
    uint16_t x, y;
    int16_t row;
    PointerRowTandy far *image;
    PointerRowTandy far *mask;
    PointerRowTandy far *screen;
    PointerRowTandy *saved;

    y = pointer_y;
    x = pointer_x;
    drawn_pointer_y = y;
    drawn_pointer_x = x;
    offset = (y & TANDY_ROW_MASK) * SCREEN_ROW_BYTES + (y & 3) * CGA_BANK_BYTES + (x >> 1);
    image = (PointerRowTandy far *)(pointer_sprite_tandy_cga + ((x & 1) ? TANDY_POINTER_COPY_BYTES : 0));
    mask = image + POINTER_ROWS;
    pointer_save_under.screen_offset = offset;
    saved = (PointerRowTandy *)pointer_save_under.pixels;
    for (row = POINTER_ROWS; row != 0; row--) {
        screen = FARPTR(PointerRowTandy, SEG_CGA_VIDEO, offset);
        *saved = *screen;
        screen->left = saved->left & mask->left | image->left;
        screen->middle = saved->middle & mask->middle | image->middle;
        screen->right = saved->right & mask->right | image->right;
        saved++;
        image++;
        mask++;
        offset += CGA_BANK_BYTES;
        if (offset >= TANDY_BANKS_BYTES)
            offset -= TANDY_BANKS_REWIND;
    }
}

/* 073b Restores the screen under the pointer for the video type */
void erase_mouse_pointer(void)
{
    if (video_type >= VIDEO_FIRST_PLANAR)
        erase_pointer_ega();
    else if (video_type == VIDEO_CGA)
        erase_pointer_cga();
    else
        erase_pointer_tandy();
}

/* 0751 Tandy */
void erase_pointer_tandy(void)
{
    Offset offset = pointer_save_under.screen_offset;
    PointerRowTandy *saved = (PointerRowTandy *)pointer_save_under.pixels;
    int16_t row;

    for (row = POINTER_ROWS; row != 0; row--) {
        *FARPTR(PointerRowTandy, SEG_CGA_VIDEO, offset) = *saved++;
        offset += CGA_BANK_BYTES;
        if (offset >= TANDY_BANKS_BYTES)
            offset -= TANDY_BANKS_REWIND;
    }
}

/* Next screen row in the two interlaced banks of the CGA */
static Offset next_cga_row(Offset offset)
{
    offset ^= CGA_BANK_BYTES;
    if (offset < CGA_BANK_BYTES)
        offset += CGA_ROW_BYTES;
    return offset;
}

/* 077b CGA: 16 rows of 3 bytes, 4 pictures shifted by 0-3 pixels */
void draw_pointer_cga(void)
{
    Offset offset;
    uint16_t x, y;
    int16_t row;
    PixelAddress address;
    PointerRowCga far *image;
    PointerRowCga far *mask;
    PointerRowCga far *screen;
    PointerRowCga *saved;

    y = pointer_y;
    x = pointer_x;
    drawn_pointer_y = y;
    drawn_pointer_x = x;
    address = pixel_to_offset(x << 1, y & CGA_ROW_MASK);
    offset = address.offset;
    if (y & 1)
        offset |= CGA_BANK_BYTES;
    pointer_save_under.screen_offset = offset;
    image = (PointerRowCga far *)(pointer_sprite_tandy_cga + address.bit * (POINTER_ROWS * sizeof(PointerRowCga)));
    mask = image + POINTER_ROWS;
    saved = (PointerRowCga *)pointer_save_under.pixels;
    for (row = POINTER_ROWS; row != 0; row--) {
        screen = FARPTR(PointerRowCga, SEG_CGA_VIDEO, offset);
        *saved = *screen;
        screen->left = saved->left & mask->left | image->left;
        screen->right = saved->right & mask->right | image->right;
        saved++;
        image++;
        mask++;
        offset = next_cga_row(offset);
    }
}

/* 07f3 CGA */
void erase_pointer_cga(void)
{
    Offset offset = pointer_save_under.screen_offset;
    PointerRowCga *saved = (PointerRowCga *)pointer_save_under.pixels;
    int16_t row;

    for (row = POINTER_ROWS; row != 0; row--) {
        *FARPTR(PointerRowCga, SEG_CGA_VIDEO, offset) = *saved++;
        offset = next_cga_row(offset);
    }
}

/* Index and value of a sequencer or graphics controller register */
static void write_register(uint16_t port, uint16_t index_and_value)
{
    outportb(port, LOW(index_and_value));
    outportb(port + 1, HIGH(index_and_value));
}

/* The page on the screen is the one that is not drawn to */
static Segment visible_page_segment(void)
{
    return SEGMENT(PARAGRAPH(ega_draw_page_segment) ^ (EGA_PAGE_TOGGLE << 8));
}

/* 081e EGA and VGA: 4 planes of 16 words */
void erase_pointer_ega(void)
{
    Segment segment = visible_page_segment();
    uint16_t *saved = (uint16_t *)pointer_save_under.pixels;
    VGA_PTR(uint16_t) screen;
    uint16_t mask;
    int16_t row;

    for (mask = SEQ_MAP_MASK_PLANE3; HIGH(mask) != 0; mask = WORD(HIGH(mask) >> 1, SEQ_REG_MAP_MASK)) {
        write_register(PORT_VGA_SEQ, mask);
        screen = VGA_PTR_AT(uint16_t, segment, pointer_save_under.screen_offset);
        for (row = POINTER_ROWS; row != 0; row--) {
            *screen = *saved++;
            screen += SCREEN_ROW_BYTES / 2;
        }
    }
}

/* Writes 16 words shifted to the pixel position; every byte is read first, so the controller combines it with the screen */
static void combine_pointer_plane(VGA_PTR(uint8_t) screen, uint16_t far *image, uint16_t shift, uint16_t invert)
{
    int16_t row;
    uint16_t pixels;
    uint8_t latch;

    for (row = POINTER_ROWS; row != 0; row--) {
        pixels = *image++;
        pixels = (pixels >> shift | pixels << (WORD_BITS - shift)) ^ invert;
        latch = screen[0];
        screen[0] = LOW(pixels);
        latch = screen[1];
        screen[1] = HIGH(pixels);
        screen += SCREEN_ROW_BYTES;
    }
}

/* 0852 EGA and VGA */
void draw_pointer_ega(void)
{
    uint16_t x, y;
    Segment segment;
    uint16_t mask;
    int16_t plane, row;
    PixelAddress address;
    uint16_t *saved;
    VGA_PTR(uint16_t) screen;
    VGA_PTR(uint8_t) target;
    uint16_t far *image;

    y = pointer_y;
    x = pointer_x;
    drawn_pointer_x = x;
    drawn_pointer_y = y;
    segment = visible_page_segment();
    address = pixel_to_offset(x, y);
    pointer_save_under.screen_offset = address.offset;
    saved = (uint16_t *)pointer_save_under.pixels;
    for (plane = SCREEN_PLANES - 1; plane >= 0; plane--) {
        write_register(PORT_VGA_GC, WORD(plane, GC_READ_PLANE0));
        screen = VGA_PTR_AT(uint16_t, segment, address.offset);
        for (row = POINTER_ROWS; row != 0; row--) {
            *saved++ = *screen;
            screen += SCREEN_ROW_BYTES / 2;
        }
    }
    target = VGA_PTR_AT(uint8_t, segment, address.offset);
    write_register(PORT_VGA_GC, GC_FUNCTION_AND);
    write_register(PORT_VGA_SEQ, SEQ_MAP_MASK_ALL);
    combine_pointer_plane(target, pointer_mask_ega, address.bit, WORD_ALL_PIXELS);
    write_register(PORT_VGA_GC, GC_FUNCTION_OR);
    image = pointer_planes_ega;
    for (mask = SEQ_MAP_MASK_PLANE3; HIGH(mask) != 0; mask = WORD(HIGH(mask) >> 1, SEQ_REG_MAP_MASK)) {
        write_register(PORT_VGA_SEQ, mask);
        combine_pointer_plane(target, image, address.bit, 0);
        image += POINTER_ROWS;
    }
    write_register(PORT_VGA_GC, GC_FUNCTION_REPLACE);
    write_register(PORT_VGA_SEQ, sequencer_mask_shadow);
}
