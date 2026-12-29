/* Framed text windows, waiting for a key or click, and item names in messages. */
#include "leg.h"

/* 3937 Writes at message + offset: a, an or some (nothing before the corpse of a hero), one or two name words, end of text */
void append_item_name(Item item, Offset offset, uint8_t *message)
{
    ItemType *type = &item_types[item];
    uint8_t *out = message + offset;
    uint8_t initial;

    if (item < ITEM_BERT_CORPSE || item > ITEM_ZOTHEN_CORPSE) {
        if (type->icon & SIGN_BIT) *out++ = WORD_SOME;
        else {
            *out++ = WORD_A;
            initial = *find_counted_string(type->name_word1, item_word_list).text | ASCII_LOWER_CASE;
            if (initial == 'a' || initial == 'e' || initial == 'i' || initial == 'o' || initial == 'u') {
                *out++ = MSG_GLUE_CHAR;
                *out++ = ASCII_N;
            }
        }
    }
    *out++ = TXT_ITEM_WORD;
    *out++ = type->name_word1;
    if (type->name_word2 != ITEM_WORD_NONE) {
        *out++ = TXT_ITEM_WORD;
        *out++ = type->name_word2;
    }
    *out = TXT_END;
}

static void clear_input(void)
{
    last_scancode = KEY_NONE;
    pointer_button_state &= ~POINTER_CLICK;
}

/* 39dd Window on an empty screen; a click does not close it */
ScanCode show_window_wait_key(TextWindow *window)
{
    ScanCode key;

    clear_back_buffer();
    draw_text_window(window);
    key = wait_key_press();
    clear_input();
    return key;
}

/* 39f5 Window on an empty screen */
WindowInput show_window_on_blank(TextWindow *window)
{
    clear_back_buffer();
    return show_window_wait_input(window);
}

/* 39fa Text of a plaque; the hero has to stand still */
CommandResult show_inscription(TextWindow *window, HeroRecord *hero)
{
    if (!(hero->action & SIGN_BIT)) return COMMAND_RETRY;
    return show_window_wait_input(window).zero;
}

/* 3a02 Window over the picture until a key or a click; key 0 = click */
WindowInput show_window_wait_input(TextWindow *window)
{
    WindowInput input;

    draw_text_window(window);
    input.key = wait_key_or_click();
    clear_input();
    input.zero = COMMAND_DONE;
    return input;
}

/* 3a17 Draws and shows the window. The first bytes of a window are its width, height, x + 1 and y + 1, all times 8 pixels */
void draw_text_window(TextWindow *window)
{
    uint16_t width = window->columns * 8, height = window->rows * 8 + WINDOW_TEXT_DY;
    uint16_t x = (window->column - 1) * 8, y = (window->row - 1) * 8;

    draw_ornate_window(x, y, width, height);
    text_colour = WINDOW_TEXT_COLOUR;
    text_background_colour = TEXT_PAPER;
    print_control_string((uint8_t *)(window + 1), 0);       /* the text sets its position itself */
    present_full_screen();
}

/* 3a6b Waits for a key press or a click (0) */
ScanCode wait_key_or_click(void)
{
    ScanCode key;
    PointerButtons click;

    pointer_button_state &= ~POINTER_CLICK;
    last_scancode = KEY_NONE;
    do {
        click = pointer_button_state & POINTER_CLICK;
        key = last_scancode;
        if (key & SIGN_BIT) last_scancode = KEY_NONE;           /* key released */
    } while (key & SIGN_BIT || !(click | key));
    return key;
}

/* 3a8c */
ScanCode wait_key_press(void)
{
    ScanCode key;

    last_scancode = KEY_NONE;
    do {
        key = last_scancode;
        if (key & SIGN_BIT) last_scancode = KEY_NONE;
    } while (key & SIGN_BIT || key == KEY_NONE);
    return key;
}
