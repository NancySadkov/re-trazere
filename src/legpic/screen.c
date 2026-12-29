/* Screen output of LEGPIC: two pages in EGA/VGA memory; CGA and Tandy get converted colours */
#include "program.h"

static void near wait_vertical_retrace(void)
{
    while (read_video_status() & STATUS_VERTICAL_RETRACE) ;
    while (!(read_video_status() & STATUS_VERTICAL_RETRACE)) ;
}

/* 077b Shows the frame buffer */
void present_frame(void)
{
    uint8_t *source = frame_buffer;
    uint16_t plane;

    if (video_type >= VIDEO_FIRST_PLANAR) {
        for (plane = SEQ_MAP_MASK_PLANE0; plane <= SEQ_MAP_MASK_PLANE3; plane += plane - SEQ_REG_MAP_MASK) {
            disable();
            set_vga_register(PORT_VGA_SEQ, plane);
            enable();
            copy_to_vga(VGA_PTR_AT(uint8_t, draw_page_segment, 0), (uint8_t far *)source, PLANE_BYTES);
            source += PLANE_BYTES;
        }
        plane = HIGH(PARAGRAPH(draw_page_segment)) & EGA_PAGE_TOGGLE ? EGA_PAGE1_START : 0;
        draw_page_segment = OTHER_PAGE(draw_page_segment);
        disable();
        set_page_start(LOW(plane), 0);
        enable();
    }
    else if (video_type == VIDEO_CGA)
        convert_picture_cga(frame_buffer);
    else
        convert_picture_tandy(frame_buffer);
    wait_vertical_retrace();
}

/* 16 colours: DAC registers 0-7 and 10h-17h, which is where the EGA palette registers point to in this mode */
void set_dac_palette(uint8_t far *colours)
{
    bios_set_palette(VIDEO_PALETTE_12H, 0, DAC_GAME_COLOURS, colours);
    bios_set_palette(VIDEO_PALETTE_12H, DAC_HIGH_BLOCK, DAC_GAME_COLOURS, colours + DAC_GAME_COLOURS * 3);
}

void set_ega_palette(uint8_t far *registers)
{
    bios_set_palette(WORD(VIDEO_PALETTE_FN, VIDEO_PALETTE_ALL_REGS), 0, 0, registers);
}

/* 08c9 */
void set_game_palette(void)
{
    if (video_type >= VIDEO_VGA) set_dac_palette(default_dac_palette);
    else if (video_type >= VIDEO_FIRST_PLANAR) set_ega_palette(default_ega_palette);
    else if (video_type == VIDEO_CGA) bios_video_call(DOS_FUNCTION(VIDEO_SET_BORDER), WORD(1, 0), 0, 0);        /* green, red, brown */
}

/* 091e */
void init_video_hardware(void)
{
    set_game_palette();
    if (video_type < VIDEO_FIRST_PLANAR) return;
    disable();
    set_vga_register(PORT_VGA_GC, GC_MODE_WRITE2);
    set_vga_register(PORT_VGA_GC, GC_BIT_MASK_ALL);
    set_vga_register(PORT_VGA_GC, GC_SET_RESET_ZERO);
    set_vga_register(PORT_VGA_GC, GC_MODE_WRITE0);
    set_vga_register(PORT_VGA_GC, GC_BIT_MASK_ALL);
    set_vga_register(PORT_VGA_GC, GC_ENABLE_SET_RESET_OFF);
    set_vga_register(PORT_VGA_GC, GC_FUNCTION_REPLACE);
    enable();
}
