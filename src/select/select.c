/* SELECT.EXE: creation of the four characters. One hero of each class; the player chooses names, sex and elements. The result goes
   into the save block of LBOOT (struct SelectBlock), where LEGGO finds it. The video mode is the one LEGPIC has set. */
#include "program.h"

#define LOADED(segment, psp_segment) SEGMENT(PARAGRAPH(segment) + PARAGRAPH(psp_segment) + PSP_PARAGRAPHS)

/* The result for LEGGO: choices, final values and names of all classes */
static void near store_characters(void)
{
    uint8_t far *block = FARPTR(uint8_t, bios_comm.save_segment, 0);
    int16_t class_index;

    copy_far(block, class_flags, CLASS_COUNT);
    for (class_index = SLOT_RUNEMASTER; class_index >= 0; class_index--) {
        current_class = class_index;
        compute_final_stats();
        class_base_stats[class_index] = work_stats;
    }
    copy_far(block + CLASS_COUNT, class_base_stats, sizeof(class_base_stats));
    copy_far(block + CLASS_COUNT + sizeof(class_base_stats), character_names, sizeof(character_names));
    msg_rename_character[0] = TXT_CURSOR;                       /* original bug: this end mark belongs behind the names in the block */
}

/* 0000 The whole program */
void select_main(Segment psp_segment)
{
    uint16_t i;

    for (i = 0; i < 2 * CLASS_COUNT; i++)                       /* the original leaves this to the relocation table of DOS */
        portrait_anim_segments[i] = LOADED(portrait_anim_segments[i], psp_segment);
    back_buffer_segment = LOADED(back_buffer_segment, psp_segment);
    disable();
    old_int9_segment = int9_vector.segment;
    old_int9_offset = int9_vector.offset;
    SET_VECTOR(int9_vector, keyboard_isr);
    locator_type = bios_comm.locator;
    video_type = bios_comm.video_type;
    prepare_cursor_images();
    depack_pac(packed_background, picture_buffer);
    copy_buffer_to_page();
    draw_page_segment = OTHER_PAGE(draw_page_segment);
    page_flip_pending = FALSE;
    copy_buffer_to_page();
    draw_page_segment = OTHER_PAGE(draw_page_segment);
    page_flip_pending = FALSE;
    save_and_draw_cursor();
    restore_cursor_background();
    enable();

    character_select_loop();
    store_characters();

    disable();
    int9_vector.offset = old_int9_offset;
    int9_vector.segment = old_int9_segment;
    enable();
    dos_exit(LOW(PARAGRAPH(old_int9_segment)));                 /* original bug: the exit code is what happens to be in AL */
}

/* Calls the routine of a hot spot; TRUE: the program ends */
static bool8 near call_hotspot_handler(handler routine)
{
    switch (routine) {
    case H_SELECT_MALE: select_male(); break;
    case H_SELECT_FEMALE: select_female(); break;
    case H_SELECT_PREVIOUS_CLASS: select_previous_class(); break;
    case H_SELECT_NEXT_CLASS: select_next_class(); break;
    case H_RENAME_CHARACTER: rename_character(); break;
    case H_EXIT_SELECT: return exit_select();
    case H_TOGGLE_ELEMENT_EARTH: toggle_element_earth(); break;
    case H_TOGGLE_ELEMENT_FIRE: toggle_element_fire(); break;
    case H_TOGGLE_ELEMENT_AIR: toggle_element_air(); break;
    case H_TOGGLE_ELEMENT_WATER: toggle_element_water(); break;
    }
    return FALSE;
}

/* One step of the scrolling to the next class. After the last step both pages get the final picture */
static void near animate_class_change(void)
{
    uint8_t state = anim_state;
    HeroChoice choice;

    frame_delay = DELAY_SCROLL;
    draw_class_name_frame();
    draw_class_weapon_frame();
    step_portrait_scroll();
    if (state != ANIM_SCROLL_BACK_END && state != SCROLL_STEPS) return;
    anim_state = state;
    flip_page();
    draw_class_name_frame();
    draw_class_weapon_frame();
    draw_portrait_scroll();
    reset_element_icons();
    ui_flags &= ~UI_SCROLLING;
    choice = class_flags[current_class];
    if (choice & CHOICE_FIRST_ANIMATION) anim_state = 0;        /* the first visit starts the animation of the class */
    else anim_state = choice & CHOICE_FEMALE ? ANIM_IDLE_FEMALE : ANIM_IDLE_MALE;
}

/* 00e5 Until Esc or the hot spot "done" */
void character_select_loop(void)
{
    ScanCode key;
    HotAreaHit hit;
    UiFlags flags;

    ui_flags &= UI_NOT_SCROLLING;
    anim_state = 0;
    button_state &= ~BUTTON_NEW_CLICK;
    last_scancode = KEY_NONE;
    load_portrait_animation(SLOT_BERSERKER);
    draw_stats_panel();
    flip_page();
    draw_stats_panel();
    for (;;) {
        if (ui_flags & UI_SCROLLING)
            animate_class_change();
        else {
            frame_delay = DELAY_IDLE;
            step_portrait_morph();
            animate_element_icons();
        }
        draw_gender_icons();
        flip_page();
        flags = ui_flags;
        ui_flags &= ~UI_STATS_CHANGED;
        if (flags & UI_STATS_CHANGED) {                         /* the same on the other page */
            draw_stats_panel();
            draw_element_icons();
        }
        for (;;) {
            if (last_scancode == KEY_ESC) return;
            do key = last_scancode;
            while (key == KEY_KP_MINUS);                        /* pause until another key is pressed */
            if (button_state & BUTTON_NEW_CLICK) {
                hit = find_hotspot(hotspot_rects, HOTSPOT_TABLE_WORDS / 2 - 1);
                if (hit.none) button_state &= ~BUTTON_NEW_CLICK;
                else if (call_hotspot_handler(hotspot_handlers[hit.index])) return;
            }
            if (frame_delay == 0) break;
            update_screen();
        }
    }
}

/* 01f1 */
bool8 exit_select(void)
{
    return TRUE;
}

/* 058f */
void select_male(void)
{
    if (!(anim_state & ANIM_IDLE)) return;
    if (anim_state != ANIM_IDLE_MALE) anim_state = ANIM_MORPH_TO_MALE;
    button_state &= ~BUTTON_NEW_CLICK;
    class_flags[current_class] &= NOT_FEMALE;
}

/* 05bb */
void select_female(void)
{
    if (!(anim_state & ANIM_IDLE)) return;
    if (anim_state != ANIM_IDLE_FEMALE) anim_state = 0;
    button_state &= ~BUTTON_NEW_CLICK;
    class_flags[current_class] |= CHOICE_FEMALE;
}

/* 05e7 */
void select_previous_class(void)
{
    select_class(-1);
}

/* 05ec */
void select_next_class(void)
{
    select_class(1);
}

void toggle_element(uint16_t element)
{
    if (ui_flags & UI_BUSY) return;
    button_state &= ~BUTTON_NEW_CLICK;
    class_flags[current_class] ^= element_bit_masks[element];
    element_icon_frame[element] = element_icon_frame[element] == 0;             /* opens or closes the picture */
    refresh_stats_panel();
}

/* 0900 */
void toggle_element_earth(void)
{
    toggle_element(0);
}

/* 0904 */
void toggle_element_fire(void)
{
    toggle_element(1);
}

/* 0908 */
void toggle_element_air(void)
{
    toggle_element(2);
}

/* 090c */
void toggle_element_water(void)
{
    toggle_element(3);
}

/* 0ae8 First picture of the chosen elements of a class */
void reset_element_icons(void)
{
    HeroChoice choice = class_flags[current_class];
    int16_t element;

    for (element = ELEMENT_LAST; element >= 0; element--)
        element_icon_frame[element] = (element_bit_masks[element] & choice) != 0;
}

/* 0b0e The chosen elements move: pictures 1 to 15, then 4 to 15 again and again */
void animate_element_icons(void)
{
    int16_t element;

    for (element = ELEMENT_LAST; element >= 0; element--)
        if (element_icon_frame[element] != 0 && ++element_icon_frame[element] == ELEMENT_ICON_FRAMES)
            element_icon_frame[element] = ELEMENT_ICON_LOOP_FRAME;
    draw_element_icons();
}

/* 0b2d */
void draw_element_icons(void)
{
    uint16_t element;

    for (element = 0; element < ELEMENT_COUNT; element++)
        blit_planar_rect(element_icon_images[element][element_icon_frame[element]], ELEMENT_ICON_POS + element * LOW(ELEMENT_ICON_SIZE),
            ELEMENT_ICON_SIZE);
}

/* 0b68 */
void draw_gender_icons(void)
{
    blit_planar_rect(gender_icon_images[class_flags[current_class] & CHOICE_FEMALE ? 1 : 0], GENDER_ICON_POS, GENDER_ICON_SIZE);
}

/* 1141 Last area of the table that contains the pointer */
HotAreaHit find_hotspot(HotArea *areas, int16_t last_index)
{
    HotAreaHit hit;
    HotArea *area = &areas[last_index];

    for (; last_index >= 0; last_index--, area--)
        if (pointer_x >= area->x0 && pointer_x < area->x1 && pointer_y >= area->y0 && pointer_y < area->y1) break;
    hit.index = last_index;
    hit.none = last_index < 0;
    return hit;
}
