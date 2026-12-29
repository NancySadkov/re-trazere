/* Animations (.TAP): 16 colours, then frames as differences (XOR) to the frame before. A script tells what is shown */
#include "program.h"

/* 032e Reads an animation of any size. Original bug: a missing file is not noticed */
void load_tap_file(char far *file_name)
{
    uint16_t handle = dos_open_read(file_name).value;
    Segment segment = tap_segment;
    uint16_t bytes_read;

    do {
        bytes_read = dos_read(handle, TAP_READ_BYTES, FARPTR(uint8_t, segment, 0)).value;
        segment = SEGMENT(PARAGRAPH(segment) + TAP_READ_PARAS);
    } while (bytes_read != 0);
    dos_close(handle);
}

/* The colours of the file, 3 bits per channel (Atari ST), as VGA colours */
static void near convert_tap_palette(void)
{
    uint8_t far *source = FARPTR(uint8_t, tap_segment, 0);
    uint8_t far *dac = tap_dac_palette;
    uint16_t i;

    for (i = 0; i < TAP_PALETTE_COLOURS; i++) {
        *dac++ = (source[0] & TAP_CHANNEL_MASK) * TAP_CHANNEL_MASK;
        *dac++ = ((source[1] >> 4) & TAP_CHANNEL_MASK) * TAP_CHANNEL_MASK;
        *dac++ = (source[1] & TAP_CHANNEL_MASK) * TAP_CHANNEL_MASK;
        source += 2;
    }
}

static void near set_next_delta(uint8_t far *delta)
{
    anim_delta_offset = NORMAL_OFFSET(delta);
    anim_delta_segment = NORMAL_SEGMENT(delta);
}

/* Frame 0 on an empty picture */
static void near start_with_first_frame(void)
{
    anim_delta_offset = TAP_FIRST_DELTA;
    anim_delta_segment = tap_segment;
    set_next_delta(apply_xor_frame());
    anim_shown_frame = 0;
    anim_next_frame = 1;
}

/* Empty screen, the colours of the animation, and the current frame once more from the beginning */
static void near reset_animation(void)
{
    uint8_t frame;

    clear_frame_buffer();
    present_frame();
    if (video_type >= VIDEO_VGA)
        set_dac_palette(tap_dac_palette);
    else if (video_type >= VIDEO_FIRST_PLANAR) {
        if (anim_script_start == OFFSET_IN(SEG_FNAMES, script_m_tap)) set_ega_palette(tap_ega_palette);
        else set_game_palette();
    }
    frame = anim_shown_frame;
    start_with_first_frame();
    seek_animation_frame(frame);
}

/* Shows the frames first to last, forwards or backwards; a key ends it */
static void near play_frames(uint8_t first, uint8_t last, uint8_t delay)
{
    uint8_t frame = first;
    int16_t ticks;

    anim_last_frame = last;
    anim_frame_delay = delay;
    anim_frame_step = 1;
    if (last < first) anim_frame_step = TAP_STEP_BACKWARD;
    for (;;) {
        wait_countdown(frame);
        do
            if (last_scancode != KEY_NONE) goto wait_for_last;
        while (bios_comm.tick_countdown != 0);
        present_frame();
        ticks = anim_frame_delay - 1;
        if (ticks <= 0) ticks++;                                /* 0 stays 0, 1 stays 1, all others one less */
        bios_comm.tick_countdown = ticks;
        if (anim_shown_frame == anim_last_frame) break;
        frame = anim_shown_frame + anim_frame_step;
    }
    present_frame();
wait_for_last:
    while (bios_comm.tick_countdown != 0) ;
}

/* 0368 Plays the animation in tap_segment after a script (commands TAP_...); a key ends it */
void play_tap_animation(uint8_t far *script)
{
    uint8_t first, last;

    anim_script_start = OFFSET_IN(SEG_FNAMES, script);
restart:
    convert_tap_palette();
    clear_frame_buffer();
    start_with_first_frame();
    bios_comm.tick_countdown = 0;
    script = FARPTR(uint8_t, SEG_FNAMES, anim_script_start);
    while (last_scancode == KEY_NONE)
        switch (*script++) {
        case TAP_PLAY:
            first = *script++;
            last = *script++;
            play_frames(first, last, *script++);
            break;
        case TAP_WAIT:
            bios_comm.tick_countdown = (uint8_t)(*script++ - 1);
            while (bios_comm.tick_countdown != 0) ;
            break;
        case TAP_RESET:
            reset_animation();
            break;
        case TAP_PRESENT:
            present_frame();
            break;
        case TAP_RESTART:                                       /* not used by the two scripts */
            while (bios_comm.tick_countdown != 0) ;
            goto restart;
        default:
            return;
        }
}

/* 054c Waits for the end of the frame before and decodes the next one */
void wait_countdown(uint8_t frame)
{
    while (bios_comm.tick_countdown != 0) ;
    seek_animation_frame(frame);
}

/* 0558 Goes forwards or backwards to a frame. A difference applied twice takes a frame back, so going back means searching the
   beginning of the last difference and applying it again */
void seek_animation_frame(uint8_t frame)
{
    uint8_t far *delta;

    while (frame != anim_shown_frame)
        if (frame >= anim_next_frame) {
            set_next_delta(apply_xor_frame());
            anim_shown_frame++;
            anim_next_frame++;
        }
        else {
            if (anim_delta_offset < DELTA_WINDOW)               /* the search needs room below the address */
                delta = FARPTR(uint8_t, SEGMENT(PARAGRAPH(anim_delta_segment) - DELTA_WINDOW_PARAS), anim_delta_offset + DELTA_WINDOW);
            else
                delta = FARPTR(uint8_t, anim_delta_segment, anim_delta_offset);
            anim_shown_frame--;
            anim_next_frame--;
            set_next_delta(previous_xor_delta(delta));
            apply_xor_frame();
        }
}

/* 05cf */
uint8_t far *apply_xor_frame(void)
{
    return apply_xor_delta(FARPTR(uint8_t, anim_delta_segment, anim_delta_offset), frame_buffer);
}

/* 05ff The same address with an offset below 16 */
uint8_t far *normalize_ds_si(uint8_t far *ptr)
{
    return FARPTR(uint8_t, NORMAL_SEGMENT(ptr), NORMAL_OFFSET(ptr));
}
