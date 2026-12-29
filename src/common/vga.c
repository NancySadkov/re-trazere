/* Registers of EGA and VGA. LEGPIC and SELECT */
#include "program.h"

/* Display start address in the CRT controller */
void set_page_start(uint8_t high, uint8_t low)
{
    uint16_t port = bios_crtc_port;

    outport(port, WORD(high, CRTC_REG_START_HIGH));
    outport(port, WORD(low, CRTC_REG_START_HIGH + 1));
}

/* Input status register 1; STATUS_VERTICAL_RETRACE is set during the vertical retrace */
uint8_t read_video_status(void)
{
    return inportb(bios_crtc_port + CRTC_TO_STATUS_PORT);
}
