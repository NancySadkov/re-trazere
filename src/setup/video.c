/* Which video adapters and displays does the machine have? After Richard Wilton's "Video ID" (Programmer's Guide to PC and PS/2
   Video Systems), assembly in the original */
#include "setup.h"

#define PORT_MDA 0x3b4                  /* index register of the 6845 */
#define PORT_CGA 0x3d4
#define PORT_MDA_STATUS 0x3ba
#define MDA_VSYNC 0x80
#define HERCULES_ID 0x70                /* bits of the status port */
#define HERCULES_PLUS 0x10
#define ADAPTER_HGC ((char)0x80)
#define ADAPTER_HGC_PLUS ((char)0x81)
#define ADAPTER_INCOLOR ((char)0x82)
#define DISPLAY_MDA 1
#define DISPLAY_CGA 2
#define DISPLAY_EGA 3
#define DISPLAY_PS2_MONO 4
#define DISPLAY_PS2_COLOUR 5
#define CRTC_CURSOR_LOW 15              /* a register of the 6845 that can be read back */
#define CRTC_TEST_VALUE 0x66
#define CRTC_SETTLE_LOOPS 0x100
#define STATUS_POLLS 0x8000             /* long enough for a change of the vertical retrace */
#define VIDEO_GET_MODE 15               /* functions of int 10h */
#define VIDEO_ALTERNATE_SELECT 0x12
#define VIDEO_EGA_INFO 0x10
#define VIDEO_DISPLAY_CODE 0x1a00

static char ega_switch_displays[8] = { DISPLAY_CGA, DISPLAY_EGA, DISPLAY_MDA, DISPLAY_CGA, DISPLAY_EGA, DISPLAY_MDA };
static struct video_id display_codes[] = {            /* by the display combination code */
    { 0, 0 }, { ADAPTER_MDA, DISPLAY_MDA }, { ADAPTER_CGA, DISPLAY_CGA }, { 0, 0 }, { ADAPTER_EGA, DISPLAY_EGA },
    { ADAPTER_EGA, DISPLAY_MDA }, { 0, 0 }, { ADAPTER_VGA, DISPLAY_PS2_MONO }, { ADAPTER_VGA, DISPLAY_PS2_COLOUR }, { 0, 0 },
    { ADAPTER_MCGA, DISPLAY_EGA }, { ADAPTER_MCGA, DISPLAY_PS2_MONO }, { ADAPTER_MCGA, DISPLAY_PS2_COLOUR }
};

static struct video_id *found;          /* result[0]: the active adapter, result[1]: the other one */
static char probe_ega, probe_cga, probe_mda;            /* 0: a test before found out enough */

static void add_found_video(char adapter, char display)
{
    struct video_id *id = found[0].adapter == 0 ? &found[0] : &found[1];

    id->adapter = adapter;
    id->display = display;
}

/* PS/2 BIOS: it knows all adapters but a Hercules card, which it takes for an MDA; so an MDA is looked for again.
   Original bug (one jump the wrong way round, Wilton's routine is right): with the MDA in second place that is not done, and any other
   second adapter is forgotten */
static void probe_ps2_video(void)
{
    union REGS regs;
    struct video_id *id;

    regs.x.ax = VIDEO_DISPLAY_CODE;
    int86(INT_VIDEO, &regs, &regs);
    if (regs.h.al != VIDEO_DISPLAY_CODE >> 8) return;
    if (regs.h.bh != 0) found[1] = display_codes[regs.h.bh];
    found[0] = display_codes[regs.h.bl];
    probe_ega = probe_cga = probe_mda = 0;
    id = &found[0];
    if (id->adapter != ADAPTER_MDA) {
        id = &found[1];
        if (id->adapter == ADAPTER_MDA) return;
    }
    id->adapter = id->display = 0;
    probe_mda = 1;
}

static void probe_ega_video(void)
{
    union REGS regs;
    char display;

    regs.h.ah = VIDEO_ALTERNATE_SELECT;
    regs.h.bl = VIDEO_EGA_INFO;
    int86(INT_VIDEO, &regs, &regs);
    if (regs.h.bl == VIDEO_EGA_INFO) return;            /* no EGA BIOS */
    display = ega_switch_displays[regs.h.cl >> 1];
    add_found_video(ADAPTER_EGA, display);
    if (display == DISPLAY_MDA) probe_mda = 0;
    else probe_cga = 0;
}

/* Is there a 6845? */
static int16_t probe_6845(int16_t port)
{
    uint8_t old, value;
    uint16_t i;

    outportb(port, CRTC_CURSOR_LOW);
    old = inportb(port + 1);
    outportb(port + 1, CRTC_TEST_VALUE);
    for (i = 0; i < CRTC_SETTLE_LOOPS; i++);
    value = inportb(port + 1);
    outportb(port + 1, old);
    return value == CRTC_TEST_VALUE;
}

static void probe_cga_video(void)
{
    if (probe_6845(PORT_CGA)) add_found_video(ADAPTER_CGA, DISPLAY_CGA);
}

/* MDA or Hercules: only on a Hercules card the status bit 7 changes, with the picture */
static void probe_mono_video(void)
{
    uint8_t status;
    uint16_t i;

    if (!probe_6845(PORT_MDA)) return;
    status = inportb(PORT_MDA_STATUS) & MDA_VSYNC;
    for (i = 0; i < STATUS_POLLS; i++)
        if ((inportb(PORT_MDA_STATUS) & MDA_VSYNC) != status) {
            status = inportb(PORT_MDA_STATUS) & HERCULES_ID;
            if (status == 0) add_found_video(ADAPTER_HGC, DISPLAY_MDA);
            else if (status == HERCULES_PLUS) add_found_video(ADAPTER_HGC_PLUS, DISPLAY_MDA);
            else add_found_video(ADAPTER_INCOLOR, DISPLAY_EGA);
            return;
        }
    add_found_video(ADAPTER_MDA, DISPLAY_MDA);
}

/* With two old adapters: the one that shows the current video mode comes first */
static void order_active_video(void)
{
    union REGS regs;
    struct video_id id;

    if ((found[1].adapter == 0 && found[1].display == 0) || found[0].adapter >= ADAPTER_MCGA || found[1].adapter >= ADAPTER_MCGA) return;
    regs.h.ah = VIDEO_GET_MODE;
    int86(INT_VIDEO, &regs, &regs);
    if (((regs.h.al & 7) == MONO) == (found[0].display == DISPLAY_MDA)) return;
    id = found[1];
    found[1] = found[0];
    found[0] = id;
}

void detect_video_system(struct video_id *result)
{
    found = result;
    found[0].adapter = found[0].display = found[1].adapter = found[1].display = 0;
    probe_ega = probe_cga = probe_mda = 1;
    probe_ps2_video();
    if (probe_ega) probe_ega_video();
    if (probe_cga) probe_cga_video();
    if (probe_mda) probe_mono_video();
    order_active_video();
}
