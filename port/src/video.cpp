/* The video card: EGA/VGA with four planes, 256 colours, CGA and Tandy modes; the video functions of the BIOS */
#include "machine.h"

namespace pc {

bool planar;
uint8_t vga[0x40000];
uint8_t dac[256 * 3];
uint8_t attribute[17];                                      /* palette registers and border */
bool screen_changed = true;
int video_mode = 3;
static uint8_t sequencer[8], graphics[16], crtc[32], sequencer_index, graphics_index, crtc_index, latch[4];
static uint8_t dac_index, dac_part;

/* ------------------------------------------------------------------ planes */
uint8_t vga_read(uint16_t offset)
{
    uint8_t *cell = vga + offset * 4u, differs = 0;
    int plane;

    memcpy(latch, cell, 4);
    if (!(graphics[5] & 8)) return latch[graphics[4] & 3];
    for (plane = 0; plane < 4; plane++)                     /* read mode 1: compare with a colour */
        if (graphics[7] >> plane & 1) differs |= latch[plane] ^ (graphics[2] >> plane & 1 ? 0xff : 0);
    return (uint8_t)~differs;
}

void vga_write(uint16_t offset, uint8_t value)
{
    uint8_t *cell = vga + offset * 4u, mask = graphics[8], data, set;
    int plane, mode = graphics[5] & 3, turn = graphics[3] & 7;

    if (mode != 1 && mode != 2) value = (uint8_t)(value >> turn | value << (8 - turn));
    if (mode == 3) mask &= value;
    for (plane = 0; plane < 4; plane++) {
        if (!(sequencer[2] >> plane & 1)) continue;
        set = graphics[0] >> plane & 1 ? 0xff : 0;
        if (mode == 1) { cell[plane] = latch[plane]; continue; }
        if (mode == 0) data = graphics[1] >> plane & 1 ? set : value;
        else if (mode == 2) data = value >> plane & 1 ? 0xff : 0;
        else data = set;
        switch (graphics[3] >> 3 & 3) {
        case 1: data &= latch[plane]; break;
        case 2: data |= latch[plane]; break;
        case 3: data ^= latch[plane]; break;
        }
        cell[plane] = (uint8_t)((data & mask) | (latch[plane] & ~mask));
    }
    screen_changed = true;
}

void copy_video(uint8_t *to, const uint8_t *from, uint16_t bytes)
{
    while (bytes-- != 0) video_write(to++, video_read(from++));
}

/* ------------------------------------------------------------------ registers */
void video_out(uint16_t port, uint8_t value)
{
    switch (port) {
    case 0x3c4: sequencer_index = value & 7; break;
    case 0x3c5: sequencer[sequencer_index] = value; break;
    case 0x3ce: graphics_index = value & 15; break;
    case 0x3cf: graphics[graphics_index] = value; break;
    case 0x3d4: crtc_index = value & 31; break;
    case 0x3d5: crtc[crtc_index] = value; screen_changed = true; break;
    case 0x3c8: dac_index = value; dac_part = 0; break;
    case 0x3c9:
        dac[dac_index * 3 + dac_part] = value & 0x3f;
        if (++dac_part == 3) { dac_part = 0; dac_index++; }
        screen_changed = true;
        break;
    }
}

uint8_t video_in(uint16_t port)
{
    switch (port) {
    case 0x3c5: return sequencer[sequencer_index];
    case 0x3cf: return graphics[graphics_index];
    case 0x3d5: return crtc[crtc_index];
    }
    return 0xff;
}

/* ------------------------------------------------------------------ BIOS */
/* The 64 colours of an EGA with a 200 line monitor: bits 0-2 are blue, green, red, bit 4 is the intensity; colour 6 is brown */
static void ega_colour(int number, uint8_t *rgb)
{
    int light = number & 0x10 ? 0x15 : 0;

    rgb[0] = (uint8_t)((number & 4 ? 0x2a : 0) + light);
    rgb[1] = (uint8_t)((number & 2 ? 0x2a : 0) + light);
    rgb[2] = (uint8_t)((number & 1 ? 0x2a : 0) + light);
    if ((number & 0x17) == 6) rgb[1] = 0x15;
}

/* The standard colours of the text modes: 6 bits, two for each of red, green and blue */
static void text_colour(int number, uint8_t *rgb)
{
    for (int i = 0; i < 3; i++) rgb[i] = (uint8_t)((number >> (2 - i) & 1 ? 0x2a : 0) + (number >> (5 - i) & 1 ? 0x15 : 0));
}

static const uint8_t vga_greys[16] = {0, 5, 8, 11, 14, 17, 20, 24, 28, 32, 36, 40, 45, 50, 56, 63};

/* The colour circle of mode 13h: 24 colours between two levels, for 3 saturations and 3 brightnesses */
static void vga_colours()
{
    static const uint8_t levels[9][5] = {{0, 16, 31, 47, 63}, {31, 39, 47, 55, 63}, {45, 49, 54, 58, 63},
        {0, 7, 14, 21, 28}, {14, 17, 21, 24, 28}, {20, 22, 24, 26, 28}, {0, 4, 8, 12, 16}, {8, 10, 12, 14, 16}, {11, 12, 13, 15, 16}};
    uint8_t *rgb = dac + 32 * 3;
    int set, i, step;

    for (i = 0; i < 16; i++) {
        ega_colour(i & 7 | (i & 8) << 1, dac + i * 3);
        dac[48 + i * 3] = dac[49 + i * 3] = dac[50 + i * 3] = vga_greys[i];
    }
    for (set = 0; set < 9; set++)
        for (i = 0; i < 24; i++, rgb += 3) {
            const uint8_t *v = levels[set];
            step = i & 3;
            switch (i >> 2) {
            case 0: rgb[0] = v[step]; rgb[1] = v[0]; rgb[2] = v[4]; break;
            case 1: rgb[0] = v[4]; rgb[1] = v[0]; rgb[2] = v[4 - step]; break;
            case 2: rgb[0] = v[4]; rgb[1] = v[step]; rgb[2] = v[0]; break;
            case 3: rgb[0] = v[4 - step]; rgb[1] = v[4]; rgb[2] = v[0]; break;
            case 4: rgb[0] = v[0]; rgb[1] = v[4]; rgb[2] = v[step]; break;
            case 5: rgb[0] = v[0]; rgb[1] = v[4 - step]; rgb[2] = v[4]; break;
            }
        }
}

void set_video_mode(int mode)
{
    int i;

    video_mode = mode & 0x7f;
    planar = video_mode >= 0xd && video_mode <= 0x12;
    memory[0x449] = (uint8_t)video_mode;
    memset(crtc, 0, sizeof(crtc));
    memset(graphics, 0, sizeof(graphics));
    graphics[8] = 0xff;
    graphics[7] = 0x0f;
    graphics[5] = video_mode == 0x13 ? 0x40 : video_mode == 4 ? 0x30 : video_mode < 4 ? 0x10 : 0;
    graphics[6] = planar || video_mode == 0x13 ? 5 : 0xf;
    sequencer[2] = video_mode < 4 ? 3 : 0xf;
    if (planar || video_mode == 0x13) {
        memset(vga, 0, sizeof(vga));
        memset(memory + 0xa0000, 0, 0x10000);
    } else
        memset(memory + 0xb8000, 0, 0x8000);
    for (i = 0; i < 16; i++) attribute[i] = (uint8_t)(video_mode == 0x13 || video_mode == 9 ? i : (i & 7) | (i & 8) << (video_mode < 4 ? 2 : 1));
    if (video_mode < 4) {
        for (i = 8; i < 16; i++) attribute[i] = (uint8_t)(i + 0x30);
        attribute[6] = 0x14;
    }
    if (video_mode == 4) for (i = 1; i < 4; i++) attribute[i] = (uint8_t)(0x11 + 2 * i);
    attribute[16] = 0;
    if (video_mode == 0x13) vga_colours();
    else for (i = 0; i < 64; i++) (video_mode < 4 ? text_colour : ega_colour)(i, dac + i * 3);
    screen_changed = true;
}

void video_interrupt(Registers *r)
{
    const uint8_t *table = at(r->es, r->dx);
    int i, n;

    switch (r->ax >> 8) {
    case 0: set_video_mode(r->ax & 0xff); break;
    case 0xb:                                               /* CGA colours: green, red, brown or cyan, magenta, white */
        if (r->bx >> 8 == 1) for (i = 1; i < 4; i++) attribute[i] = (uint8_t)(0x10 + 2 * i + (r->bx & 1));
        else attribute[0] = (uint8_t)((r->bx & 7) | (r->bx & 8) << 1);
        break;
    case 0xf: r->ax = (uint16_t)(80 << 8 | video_mode); r->bx = 0; break;
    case 0x10:
        switch (r->ax & 0xff) {
        case 0: if ((r->bx & 0xff) < 17) attribute[r->bx & 0xff] = (uint8_t)(r->bx >> 8); break;
        case 2: memcpy(attribute, table, 17); break;
        case 0x10: dac[(r->bx & 0xff) * 3] = (uint8_t)(r->dx >> 8 & 63); dac[(r->bx & 0xff) * 3 + 1] = (uint8_t)(r->cx >> 8 & 63); dac[(r->bx & 0xff) * 3 + 2] = (uint8_t)(r->cx & 63); break;
        case 0x12: for (n = r->cx * 3, i = 0; i < n; i++) dac[(r->bx * 3 + i) % 768] = table[i] & 0x3f; break;
        }
        break;
    }                                                       /* text output of INTRO: there is no text screen */
    screen_changed = true;
}

/* ------------------------------------------------------------------ the picture */
void render(uint32_t *pixels)
{
    uint32_t colours[256];
    const uint8_t *cell, *screen;
    int i, x, y, bit, start = crtc[12] << 8 | crtc[13];

    for (i = 0; i < 256; i++) {
        const uint8_t *c = dac + (video_mode == 0x13 ? i : attribute[i & 15] & 0x3f) * 3;
        colours[i] = 0xff000000u | (uint32_t)(c[0] << 2 | c[0] >> 4) << 16 | (uint32_t)(c[1] << 2 | c[1] >> 4) << 8 | (uint32_t)(c[2] << 2 | c[2] >> 4);
    }
    switch (video_mode) {
    case 0xd:
        for (i = 0; i < 8000; i++) {
            cell = vga + ((start + i) & 0xffff) * 4u;
            for (bit = 7; bit >= 0; bit--)
                *pixels++ = colours[(cell[0] >> bit & 1) | (cell[1] >> bit & 1) << 1 | (cell[2] >> bit & 1) << 2 | (cell[3] >> bit & 1) << 3];
        }
        break;
    case 0x13:
        for (i = 0; i < 64000; i++) *pixels++ = colours[memory[0xa0000 + i]];
        break;
    case 4:
        for (y = 0; y < 200; y++) {
            screen = memory + 0xb8000 + (y & 1) * 0x2000 + (y >> 1) * 80;
            for (x = 0; x < 320; x++) *pixels++ = colours[screen[x >> 2] >> (6 - (x & 3) * 2) & 3];
        }
        break;
    case 9:
        for (i = 0; i < 16; i++) {
            uint8_t c[3];
            ega_colour(i & 7 | (i & 8) << 1, c);
            colours[i] = 0xff000000u | (uint32_t)(c[0] << 2 | c[0] >> 4) << 16 | (uint32_t)(c[1] << 2 | c[1] >> 4) << 8 | (uint32_t)(c[2] << 2 | c[2] >> 4);
        }
        for (y = 0; y < 200; y++) {
            screen = memory + 0xb8000 + (y & 3) * 0x2000 + (y >> 2) * 160;
            for (x = 0; x < 320; x++) *pixels++ = colours[x & 1 ? screen[x >> 1] & 15 : screen[x >> 1] >> 4];
        }
        break;
    default:
        for (i = 0; i < 64000; i++) *pixels++ = 0xff000000u;
    }
}

}
