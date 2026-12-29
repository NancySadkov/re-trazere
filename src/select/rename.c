/* Renaming of a character */
#include "program.h"

/* Copies a text with the byte that ends it (80h or more); returns the place behind it */
static char * near copy_text(char *to, char *from)
{
    do *to++ = *from;
    while (!(*from++ & SIGN_BIT));
    return to;
}

/* 0759 Asks for the three parts of the name. Each must have a character; together they are limited to 22 */
void rename_character(void)
{
    EditResult common, rest, from;
    uint16_t max_length;
    char *name;

    if (!(anim_state & ANIM_IDLE) || (ui_flags & UI_BUSY)) return;
    do {
        common = edit_text_field(&edit_common_name, NAME_COMMON_MAX, 0);
        if (common.cancelled) goto done;
    } while (common.length == 0);
    do {
        max_length = NAME_COMMON_REST_MAX - common.length;
        if (max_length >= NAME_REST_LIMIT) max_length = NAME_REST_MAX;
        rest = edit_text_field(&edit_rest_of_name, max_length, 1);
        if (rest.cancelled) goto done;
    } while (rest.length == 0);
    do {
        max_length = NAME_TOTAL_MAX - (common.length + rest.length);
        if (max_length >= NAME_FROM_LIMIT) max_length = NAME_FROM_MAX;
        from = edit_text_field(&edit_from_name, max_length, 2);
        if (from.cancelled) goto done;
    } while (from.length == 0);
    name = copy_text(character_names[current_class].text, edit_common_name.text);
    name = copy_text(name, edit_rest_of_name.text);
    name[-1] = TXT_CURSOR;                                      /* the place of the third part instead of the end */
    *name++ = NAME_FROM_COL;
    *name++ = NAME_FROM_ROW;
    copy_text(name, edit_from_name.text);
done:
    refresh_stats_panel();
}

/* 0803 Line editor. Starts empty and with a capital letter; Shift changes between capital and small letters. A mouse click or Esc
   cancels. Original bug: Esc stays in last_scancode, so character_select_loop ends the whole program */
EditResult edit_text_field(EditField *field, uint16_t max_length, int16_t extra_fields)
{
    EditResult result;
    ScanCode key;
    uint8_t ch;
    int16_t i;

    for (i = max_length; i >= 0; i--) field->text[i] = (char)TXT_END;
    result.length = 0;
    result.cancelled = TRUE;
    ui_flags |= UI_CAPITALS;
    button_state &= ~BUTTON_NEW_CLICK;
    for (;;) {
        last_scancode = KEY_NONE;
        do {
            update_screen();
            if (frame_delay == 0) {
                frame_delay = DELAY_IDLE;
                animate_element_icons();
                draw_rename_panel(extra_fields);
                flip_page();
            }
            if (button_state & BUTTON_NEW_CLICK) goto cancel;
            key = last_scancode;
        } while (key == KEY_NONE);
        if (key & SIGN_BIT) continue;
        ch = scancode_to_ascii[key];
        if (ch & SIGN_BIT) continue;
        if (ch == CTYPE_SHIFT)
            ui_flags ^= UI_CAPITALS;
        else if (ch == CTYPE_ENTER) {
            result.cancelled = FALSE;
            return result;
        }
        else if (ch == CTYPE_BACKSPACE) {
            if (result.length != 0) field->text[--result.length] = (char)TXT_END;
        }
        else if (ch < CTYPE_ENTER)                              /* Esc */
            goto cancel;
        else if (result.length != max_length) {
            if (!(ui_flags & UI_CAPITALS) && ch >= CHAR_UPPER_A && ch < CHAR_AFTER_Z) ch += ASCII_CASE_BIT;
            field->text[result.length++] = ch;
            if (result.length == 1) ui_flags &= ~UI_CAPITALS;
        }
    }
cancel:
    button_state &= ~BUTTON_NEW_CLICK;
    return result;
}

/* 08b8 The fields asked so far */
void draw_rename_panel(int16_t extra_fields)
{
    draw_stats_background();
    text_opaque = 0;
    print_text(msg_rename_character, 0);
    print_text_ds((uint8_t *)&edit_common_name, 0);
    if (extra_fields >= 1) {
        print_text_ds(msg_rest_of_name, 0);
        print_text_ds((uint8_t *)&edit_rest_of_name, 0);
    }
    if (extra_fields >= 2) {
        print_text_ds(msg_from, 0);
        print_text_ds((uint8_t *)&edit_from_name, 0);
    }
    text_opaque = TEXT_OPAQUE;
}
