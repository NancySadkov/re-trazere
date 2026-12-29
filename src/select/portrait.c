/* The portrait (animated by XOR frames), the name and the weapon of a class, and the scrolling from class to class */
#include "program.h"

/* Picture number of name and weapon. While the next class scrolls in, the pictures of the class before are played, so that the
   last one leads over; backwards those of the new class */
static uint16_t near class_animation_frame(void)
{
    uint8_t step = anim_state & ANIM_POSITION_MASK;

    if (step == SCROLL_STEPS) step = SCROLL_LAST_STEP;
    return step / SCROLL_STEPS_PER_FRAME;
}

static uint16_t near class_animation_class(void)
{
    uint8_t class_index = current_class;

    if (!(anim_state & ANIM_BACKWARD)) class_index--;
    return class_index & CLASS_MASK;
}

/* 01f3 */
void draw_class_name_frame(void)
{
    blit_planar_rect(class_name_images[class_animation_class()][class_animation_frame()], NAME_BANNER_SCREEN_POS, NAME_BANNER_SIZE);
}

/* 0233 */
void draw_class_weapon_frame(void)
{
    blit_planar_rect(class_weapon_images[class_animation_class()][class_animation_frame()], WEAPON_SCREEN_POS, WEAPON_SIZE);
}

/* 0273 A window of 128 x 128 pixels of the strip with the old and the new portrait. Four copies of the strip, each moved by
   4 pixels, give a smooth movement in whole bytes */
void draw_portrait_scroll(void)
{
    uint16_t step = anim_state & ANIM_POSITION_MASK;

    blit_window(FARPTR(uint8_t, SEG_SCROLL_STRIPS, (step & 3) * SCROLL_STRIP_BYTES + step / 4 * 2), 2 * SCROLL_WINDOW_WORDS,
        SCROLL_WINDOW_POS, WORD(SCROLL_WINDOW_ROWS, 2 * SCROLL_WINDOW_WORDS));
}

/* 0376 */
void step_portrait_scroll(void)
{
    draw_portrait_scroll();
    if (anim_state & ANIM_BACKWARD) anim_state--;
    else anim_state++;
}

/* 038d Next frame of the change between man (frame 0) and woman (frame 7). At the end of the first animation of a class its normal
   animation is loaded */
void step_portrait_morph(void)
{
    uint8_t state;

    for (;;) {
        state = anim_state;
        seek_and_draw_portrait(state);
        if (state & ANIM_IDLE) return;
        if (state & ANIM_BACKWARD) {
            store_anim_state(state == ANIM_BACKWARD ? ANIM_IDLE_MALE : state - 1);
            return;
        }
        if (state != PORTRAIT_LAST_FRAME) {
            store_anim_state(state + 1);
            return;
        }
        state = class_flags[current_class];
        class_flags[current_class] &= NOT_FIRST_ANIMATION;
        if (!(state & CHOICE_FIRST_ANIMATION)) {
            store_anim_state(ANIM_IDLE_FEMALE);
            return;
        }
        flip_page();
        load_portrait_animation(current_class);
        store_anim_state(ANIM_IDLE_MALE);
    }
}

/* 03ab */
void store_anim_state(uint8_t state)
{
    anim_state = state;
}

/* 03df Decodes forwards or backwards to a frame and draws it */
void seek_and_draw_portrait(uint8_t frame)
{
    frame &= PORTRAIT_LAST_FRAME;
    while (frame != portrait_frame) step_portrait_delta(frame < portrait_frame);
    draw_portrait();
}

/* 03f8 */
void step_portrait_delta(bool8 backward)
{
    uint8_t far *delta;

    if (backward) {
        if (portrait_frame == 0) return;
        delta = previous_xor_delta(FARPTR(uint8_t, portrait_delta_segment, portrait_delta_offset));
        portrait_frame--;
        portrait_delta_offset = OFFSET_IN(portrait_delta_segment, delta);
        apply_portrait_delta();
    }
    else {
        if (portrait_frame >= PORTRAIT_LAST_FRAME) return;
        delta = apply_portrait_delta();
        portrait_frame++;
        portrait_delta_offset = OFFSET_IN(portrait_delta_segment, delta);
    }
}

/* 0442 */
uint8_t far *apply_portrait_delta(void)
{
    return apply_xor_delta(FARPTR(uint8_t, portrait_delta_segment, portrait_delta_offset), portrait_buffer);
}

/* 0473 */
void draw_portrait(void)
{
    blit_planar_rect(portrait_buffer, PORTRAIT_SCREEN_POS, PORTRAIT_SIZE);
}

/* 0554 Frame 0 of a class: of its first animation until that has been shown once */
void load_portrait_animation(uint16_t class_index)
{
    uint16_t *words = (uint16_t *)portrait_buffer;
    uint8_t far *delta;
    uint16_t i;

    class_index &= CLASS_MASK;
    if (!(class_flags[class_index] & CHOICE_FIRST_ANIMATION)) class_index += CLASS_COUNT;
    portrait_delta_segment = portrait_anim_segments[class_index];
    portrait_delta_offset = 0;
    for (i = PORTRAIT_WORDS; i != 0; i--) *words++ = 0;
    delta = apply_portrait_delta();
    portrait_delta_offset = OFFSET_IN(portrait_delta_segment, delta);
    portrait_frame = 0;
}

/* Puts the two windows side by side and makes three more copies, each moved 4 pixels to the left */
static void near build_scroll_strips(void)
{
    uint8_t far *source = packed_background;
    uint8_t far *dest = portrait_scroll_strips;
    uint8_t far *next;
    uint16_t i, copy;

    for (i = SCROLL_STRIP_ROWS; i != 0; i--) {
        copy_far(dest, source, 2 * SCROLL_WINDOW_WORDS);
        dest += 2 * SCROLL_WINDOW_WORDS;
        copy_far(dest, source + SCROLL_WINDOW_BYTES, 2 * SCROLL_WINDOW_WORDS);
        dest += 2 * SCROLL_WINDOW_WORDS;
        source += 2 * SCROLL_WINDOW_WORDS;
    }
    source = portrait_scroll_strips;
    for (copy = 1; copy < SCROLL_STEPS_PER_FRAME; copy++) {
        dest = source + SCROLL_STRIP_BYTES;
        next = source;
        for (i = SCROLL_SHIFT_BYTES; i != 0; i--) {
            *dest++ = (*next << 4) | (next[1] >> 4);            /* the last pixels of a row get the first ones of the next row */
            next++;
        }
        *dest = *next;
        source += SCROLL_STRIP_BYTES;
    }
}

/* 05ef Changes to the next (1) or previous (-1) class: keeps the old portrait window and the new one and starts the scrolling */
void select_class(int16_t step)
{
    Offset old_window = 0, new_window = SCROLL_WINDOW_BYTES;
    uint16_t element;

    if ((ui_flags & UI_SCROLLING) || !(anim_state & ANIM_IDLE)) return;
    button_state &= ~BUTTON_NEW_CLICK;
    frame_delay = 0;
    for (element = 0; element < ELEMENT_COUNT; element++) element_icon_frame[element] = 0;
    if (step < 0) {
        old_window = SCROLL_WINDOW_BYTES;
        new_window = 0;
    }
    current_class = (current_class + step) & CLASS_MASK;
    draw_element_icons();
    flip_page();
    refresh_stats_panel();
    draw_element_icons();
    grab_portrait_window(old_window);
    anim_state = class_flags[current_class] & CHOICE_FEMALE ? ANIM_IDLE_FEMALE : ANIM_IDLE_MALE;
    load_portrait_animation(current_class);
    step_portrait_morph();
    grab_portrait_window(new_window);
    ui_flags |= UI_SCROLLING;
    anim_state = step < 0 ? ANIM_SCROLL_BACK_START : 0;
    build_scroll_strips();
}

/* 06d5 Reads the window with the portrait from the draw page */
void grab_portrait_window(Offset dest_offset)
{
    uint8_t far *dest = packed_background + dest_offset;
    VGA_PTR(uint8_t) source;
    uint16_t plane, row;

    for (plane = 0; plane < SCREEN_PLANES; plane++) {
        if (video_type >= VIDEO_FIRST_PLANAR) {
            read_map_select_shadow = GC_READ_PLANE0 + WORD(plane, 0);
            disable();
            set_vga_register(PORT_VGA_GC, read_map_select_shadow);
            enable();
            source = VGA_PTR_AT(uint8_t, draw_page_segment, SCROLL_WINDOW_POS);
        }
        else                                                    /* all four planes also on CGA */
            source = VGA_PTR_AT(uint8_t, back_buffer_segment, SCROLL_WINDOW_POS + plane * PLANE_BYTES);
        for (row = SCROLL_WINDOW_ROWS; row != 0; row--) {
            copy_from_vga(dest, source, 2 * SCROLL_WINDOW_WORDS);
            dest += 2 * SCROLL_WINDOW_WORDS;
            source += SCREEN_ROW_BYTES;
        }
    }
}
