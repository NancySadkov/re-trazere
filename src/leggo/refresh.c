/* Screen work of the timer interrupt: moves the mouse pointer, shows the finished EGA page.
   Also the test which screen area the pointer is on. */
#include "leg.h"

#define MCGA_POINTER_XOR 8                                  /* the MCGA pointer is a single pixel of colour 7 or 15 */

static bool8 pointer_moved(void)
{
    return drawn_pointer_x != pointer_x || drawn_pointer_y != pointer_y;
}

/* Starts the display at the page that was just drawn */
static void flip_ega_page(void)
{
    uint16_t start = 0, crtc_port;

    page_flip_pending = 0;
    if (visible_page_toggle & EGA_PAGE_TOGGLE) start = EGA_PAGE1_START << 8;
    visible_page_toggle ^= EGA_PAGE_TOGGLE;
    crtc_port = bios_crtc_port;
    outportb(crtc_port, CRTC_REG_START_HIGH);
    outportb(crtc_port + 1, HIGH(start));
    outportb(crtc_port, CRTC_REG_START_HIGH + 1);
    outportb(crtc_port + 1, LOW(start));
}

static void refresh_ega(void)
{
    if (page_flip_pending & SIGN_BIT) flip_ega_page();
    else {
        if (!pointer_moved()) return;
        erase_pointer_ega();
    }
    draw_pointer_ega();
    outportb(PORT_VGA_SEQ, LOW(sequencer_mask_shadow));     /* the interrupted code may be writing planes */
    outportb(PORT_VGA_SEQ + 1, HIGH(sequencer_mask_shadow));
}

static void refresh_mcga(void)
{
    uint8_t far *pixel = FARPTR(uint8_t, SEG_VGA, pointer_y * SCREEN_WIDTH + pointer_x);
    uint8_t colour = *pixel ^ MCGA_POINTER_XOR;

    if (colour != (ALL_PLANES & ~PLANE3_BIT)) colour = ALL_PLANES;
    *pixel = colour;
}

/* 255e Called 54.6 times a second by the timer interrupt; does nothing while another stack is in use (DOS, BIOS) or a call is still running */
void timer_tick_update(void)
{
    uint8_t ticks;

    if (!ON_PROGRAM_STACK || timer_tick_busy) return;
    timer_tick_busy = BYTE_MAX;
    ticks = tick_countdown;
    tick_countdown = ticks ? ticks - 1 : 0;
    poll_pointer_input();
    if (video_type == VIDEO_MCGA) refresh_mcga();
    else if (video_type >= VIDEO_PLANAR_FIRST) refresh_ega();
    else if (!(page_flip_pending & SIGN_BIT) && pointer_moved()) {
        if (video_type == VIDEO_CGA) {
            erase_pointer_cga();
            draw_pointer_cga();
        } else {
            erase_pointer_tandy();
            draw_pointer_tandy();
        }
    }
    timer_tick_busy = 0;
}

/* 2634 Index of the area that holds the pointer, tested from the last to the first */
HotAreaHit hit_test_rects(int16_t last_index, HotArea *areas)
{
    HotAreaHit hit;
    uint16_t x = pointer_x, y = pointer_y;
    HotArea *area = areas + last_index;

    for (hit.index = last_index; hit.index >= 0; hit.index--, area--)
        if (x >= area->x0 && x < area->x1 && y >= area->y0 && y < area->y1) break;
    hit.none = hit.index < 0;
    return hit;
}
