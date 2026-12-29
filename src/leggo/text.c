/* Text and numbers: everything ends in draw_char (8x8 characters at a byte offset of the target buffer)
   or draw_big_char (coloured characters at any pixel). */
#include "leg.h"

/* 6983 Prints the 3 low digits of a number, leading blanks moved behind it. Not used */
Offset print_number_left_aligned(uint16_t number, Offset text_pos)
{
    DecimalDigits digits = number_to_digits_blank_zeros(number);

    if (number != 0)
        while (digits.hundreds == BLANK) {
            digits.hundreds = digits.tens;
            digits.tens = digits.units;
            digits.units = BLANK;
        }
    text_pos = draw_char(digits.hundreds, text_pos);
    text_pos = draw_char(digits.tens, text_pos);
    return draw_char(digits.units, text_pos);
}

/* 6997 Prints 3 digits, leading zeros as blanks */
Offset print_number_3_digits(uint16_t number, Offset text_pos)
{
    DecimalDigits digits = number_to_digits_blank_zeros(number);

    text_pos = draw_char(digits.hundreds, text_pos);
    text_pos = draw_char(digits.tens, text_pos);
    return draw_char(digits.units, text_pos);
}

/* 69ab As number_to_digits, but leading zeros of the hundreds and tens become blanks */
DecimalDigits number_to_digits_blank_zeros(uint16_t number)
{
    DecimalDigits digits = number_to_digits(number);

    if (digits.hundreds == ASCII_ZERO) {
        digits.hundreds = BLANK;
        if (digits.tens == ASCII_ZERO) digits.tens = BLANK;
    }
    return digits;
}

/* 69bd Splits a number up to 9999 into ASCII digits */
DecimalDigits number_to_digits(uint16_t number)
{
    DecimalDigits digits;
    DigitSplit split;

    split = extract_decimal_digit(number, DECIMAL_BASE * DECIMAL_BASE * DECIMAL_BASE);
    digits.thousands = split.digit;
    split = extract_decimal_digit(split.remainder, DECIMAL_BASE * DECIMAL_BASE);
    digits.hundreds = split.digit;
    split = extract_decimal_digit(split.remainder, DECIMAL_BASE);
    digits.tens = split.digit;
    digits.units = LOW(split.remainder) | ASCII_ZERO;
    return digits;
}

/* 69da Digit of a decimal weight in ASCII, and the rest */
DigitSplit extract_decimal_digit(uint16_t value, uint16_t weight)
{
    DigitSplit split;

    split.digit = LOW(value / weight) | ASCII_ZERO;
    split.remainder = value % weight;
    return split;
}

/* 69e8 Prints a number of up to 30 bits without leading zeros. Bits 15 and 14 of value_hi print a blank each in front of it.
   width_left goes down by one per digit; bit 15 of the result is set as soon as a digit was printed */
NumberEnd print_long_number(uint16_t value_lo, uint16_t value_hi, Offset text_pos, uint16_t width_left)
{
    NumberEnd end;
    uint32_t value;
    int16_t power;
    uint8_t digit;

    if (value_hi & WORD(NUM_BLANK_1, 0)) text_pos = draw_char(BLANK, text_pos);
    if (value_hi & WORD(NUM_BLANK_2, 0)) text_pos = draw_char(BLANK, text_pos);
    value = ((uint32_t)(value_hi & WORD(NUM_VALUE_MASK, KEEP_LOW_BYTE)) << WORD_BITS) | value_lo;
    if (value == 0) {
        end.width_left = width_left - 1;
        end.text_pos = draw_char(ASCII_ZERO, text_pos);
        return end;
    }
    width_left = (width_left | NUM_WIDTH_FLAG) & NUM_WIDTH_MASK;
    for (power = 7; power >= 0; power--) {
        for (digit = ASCII_ZERO; value >= powers_of_ten[power]; digit++) value -= powers_of_ten[power];
        if (digit != ASCII_ZERO || (width_left & NUM_DIGIT_PRINTED)) {
            width_left = (width_left | NUM_DIGIT_PRINTED) - 1;
            text_pos = draw_char(digit, text_pos);
        }
    }
    end.text_pos = text_pos;
    end.width_left = width_left;
    return end;
}

/* 6a4f Two hex digits; `text` holds them in the order of a string */
HexDigits byte_to_hex(uint8_t value)
{
    HexDigits digits;
    HexDigit high, low;

    high = nibble_to_hex(value >> 4);
    low = nibble_to_hex(value);
    digits.text = WORD(low.digit, high.digit);
    digits.low_digit = low.digit;
    return digits;
}

/* 6a60 Hex digit of the low nibble */
HexDigit nibble_to_hex(uint8_t value)
{
    HexDigit result;

    value &= HEX_DIGIT_MASK;
    if (value >= HEX_FIRST_LETTER) value += ASCII_LETTER_GAP;
    result.digit = result.digit_copy = value + ASCII_ZERO;
    return result;
}

/* 6cd7 Finds an entry of the word list */
CountedString find_word(Word word_number)
{
    return find_counted_string(word_number, word_list);
}

/* 6cda Finds an entry in a list of strings with a length byte in front */
CountedString find_counted_string(uint8_t index, uint8_t *list)
{
    CountedString found;
    int16_t left;

    found.length = 0;
    for (left = index; left >= 0; left--) {
        list += found.length;
        found.length = *list++;
    }
    found.text = list;
    found.all_ones = WORD(BYTE_MAX, BYTE_MAX);
    return found;
}

/* 6ce7 Prints an entry of the item word list */
TextCursor print_item_word(uint8_t item_word, uint16_t width_left, Offset text_pos)
{
    return print_counted_string(item_word, item_word_list, width_left, text_pos);
}

/* 6cf7 Prints an entry of a string list */
TextCursor print_counted_string(uint8_t index, uint8_t *list, uint16_t width_left, Offset text_pos)
{
    CountedString found = find_counted_string(index, list);

    return print_chars_counted(found.text, found.length, width_left, text_pos);
}

/* 6cfc Prints an entry of the word list */
TextCursor print_word(Word word_number, uint16_t width_left, Offset text_pos)
{
    return print_word_ds(word_number, width_left, text_pos);
}

/* 6d09 The same; the caller had to set DS */
TextCursor print_word_ds(Word word_number, uint16_t width_left, Offset text_pos)
{
    CountedString found = find_word(word_number);

    return print_chars_counted(found.text, found.length, width_left, text_pos);
}

/* 6d0c Prints `length` characters, those from 80h on are skipped */
TextCursor print_chars_counted(uint8_t *text, uint16_t length, uint16_t width_left, Offset text_pos)
{
    TextCursor cursor;
    uint8_t ch;

    do {
        ch = *text++;
        if (!(ch & SIGN_BIT)) {
            text_pos = draw_char(ch, text_pos);
            width_left--;
        }
    } while (--length != 0);
    cursor.text_pos = text_pos;
    cursor.width_left = width_left;
    return cursor;
}

/* 6d1a Prints a message: numbers of the word list, each followed by a blank, and codes (see handle_message_code). Fills the line up
   with blanks to width_left + 1 characters */
TextCursor print_message(int16_t width_left, uint8_t *message, Offset text_pos)
{
    TextCursor cursor;
    MessageStep step;
    uint8_t code;

    while ((code = *message++) != MSG_END) {
        if (code >= MSG_CODES_FIRST) {
            step = handle_message_code(code, width_left, message, text_pos);
            text_pos = step.text_pos;
            width_left = step.width_left;
            message = step.next;
            if (!step.word_printed) continue;
        } else {
            cursor = print_word(code, width_left, text_pos);
            text_pos = cursor.text_pos;
            width_left = cursor.width_left;
        }
        if (width_left < 0) break;
        text_pos = draw_char(BLANK, text_pos);
        width_left--;
    }
    return pad_with_spaces(width_left, text_pos);
}

/* 6d3a Codes of messages: number, item word, character joined to the word before, one position back; the others as in plain text */
MessageStep handle_message_code(uint8_t code, uint16_t width_left, uint8_t *args, Offset text_pos)
{
    MessageStep step;
    NumberEnd number;
    TextCursor cursor;
    TextCodeResult result;

    step.word_printed = true;
    switch (code) {
    case MSG_NUMBER:
        number = print_long_number(*(uint16_t *)args, 0, text_pos, width_left);
        step.text_pos = number.text_pos;
        step.width_left = number.width_left & MSG_WIDTH_MASK;
        step.next = args + 2;
        break;
    case MSG_ITEM_WORD:
        cursor = print_item_word(*args, width_left, text_pos);
        step.text_pos = cursor.text_pos;
        step.width_left = cursor.width_left;
        step.next = args + 1;
        break;
    case MSG_GLUE_CHAR:
        step.text_pos = draw_char(*args, text_pos - 1);
        step.width_left = width_left;
        step.next = args + 1;
        break;
    case MSG_BACK:
        step.text_pos = text_pos - 1;
        step.width_left = width_left + 1;
        step.next = args;
        step.word_printed = false;
        break;
    default:
        result = handle_text_code(code, args, text_pos);
        step.text_pos = result.text_pos;
        step.width_left = width_left;
        step.next = result.next;
        step.word_printed = result.not_handled;
    }
    return step;
}

/* 6d5b Prints two ASCII digits without leading zeros. Not used */
DigitCursor print_two_digits_no_zero(uint8_t units, uint8_t tens, int8_t printed, uint16_t width_left, Offset text_pos)
{
    DigitCursor cursor = print_digit_suppress_zero(tens, printed, width_left, text_pos);

    return print_digit_suppress_zero(units, cursor.printed, cursor.width_left, cursor.text_pos);
}

/* 6d62 Prints an ASCII digit; a zero only if a digit was printed before (`printed` negative) */
DigitCursor print_digit_suppress_zero(uint8_t digit, int8_t printed, uint16_t width_left, Offset text_pos)
{
    DigitCursor cursor;

    if (printed < 0 || digit != ASCII_ZERO) {
        text_pos = draw_char(digit, text_pos);
        printed = (int8_t)DIGIT_PRINTED;
        width_left--;
    }
    cursor.text_pos = text_pos;
    cursor.width_left = width_left;
    cursor.printed = printed;
    return cursor;
}

/* 6d82 Prints chars_left + 1 characters, codes in the text are obeyed; the end code fills up with blanks */
TextCursor print_raw_n(int16_t chars_left, uint8_t *text, Offset text_pos)
{
    TextCursor cursor;
    TextCodeResult result;
    uint8_t ch;

    do {
        while ((ch = *text++) & SIGN_BIT) {
            result = handle_text_code(ch, text, text_pos);
            text_pos = result.text_pos;
            text = result.next;
            if (result.not_handled) return pad_with_spaces(chars_left, text_pos);
        }
        text_pos = draw_char(ch, text_pos);
    } while (--chars_left >= 0);
    cursor.text_pos = text_pos;
    cursor.width_left = chars_left;
    return cursor;
}

/* 6d8c Prints blanks_left + 1 blanks */
TextCursor pad_with_spaces(int16_t blanks_left, Offset text_pos)
{
    TextCursor cursor;

    for (; blanks_left >= 0; blanks_left--) text_pos = draw_char(BLANK, text_pos);
    cursor.text_pos = text_pos;
    cursor.width_left = blanks_left;
    return cursor;
}

/* 6da1 print_control_string; the original set DS before */
Offset print_control_string_set_ds(uint8_t *text, Offset text_pos)
{
    return print_control_string(text, text_pos);
}

/* 6da6 Prints ASCII text with control codes up to the end code */
Offset print_control_string(uint8_t *text, Offset text_pos)
{
    TextCodeResult result;
    uint8_t ch;

    for (;;) {
        ch = *text++;
        if (ch & SIGN_BIT) {
            result = handle_text_code(ch, text, text_pos);
            text_pos = result.text_pos;
            text = result.next;
            if (result.not_handled) return text_pos;
        } else text_pos = draw_char(ch, text_pos);
    }
}

/* 6db6 Control codes of text: ink, paper, cursor position, number. Any other code ends the text (one byte behind it is skipped) */
TextCodeResult handle_text_code(TextCode code, uint8_t *args, Offset text_pos)
{
    TextCodeResult result;
    NumberField *number;
    NumberEnd end;

    result.not_handled = false;
    result.next = args + 1;
    switch (code) {
    case TXT_COLOUR:
        text_colour = *args;
        break;
    case TXT_BACKGROUND:
        text_background_colour = *args;
        break;
    case TXT_CURSOR:
        text_pos = args[1] * SCREEN_WIDTH + args[0];
        result.next = args + 2;
        break;
    case TXT_NUMBER:
        number = (NumberField *)args;
        end = print_long_number(number->number_lo, WORD(number->blanks, number->number_hi), text_pos, 0);
        text_pos = end.text_pos;
        result.next = args + sizeof(NumberField);
        break;
    default:
        result.not_handled = true;
    }
    result.text_pos = text_pos;
    return result;
}

/* 6e06 Draws an 8x8 character at a byte offset into the target buffer. The background stays while text_background_opaque is 0.
   Returns the offset of the next character */
Offset draw_char(uint8_t ch, Offset text_pos)
{
    register uint8_t *glyph;
    register ES_PTR(uint8_t) target;
    uint8_t *first_row = font8x8 + ch * GLYPH_ROWS;
    uint8_t keep = ~text_background_opaque, ink, paper, plane_bit, rows_left;
    uint8_t background = keep ? 0 : text_background_colour;
    Offset plane_offset = text_pos;

    for (plane_bit = 1; plane_bit <= PLANE3_BIT; plane_bit <<= 1, plane_offset += PLANE_BYTES) {
        ink = text_colour & plane_bit ? BYTE_ALL_PIXELS : 0;
        paper = background & plane_bit ? BYTE_ALL_PIXELS : 0;
        glyph = first_row;
        target = ES_PTR_AT(uint8_t, plane_offset);
        LOAD_ES(draw_target_segment);
        for (rows_left = GLYPH_ROWS; rows_left; rows_left--, glyph++, target += SCREEN_ROW_BYTES)
            *target = (((*target & keep) | paper) & ~*glyph) | (*glyph & ink);
    }
    return text_pos + 1;
}

/* 6e6f Prints text with draw_big_char up to a byte from 80h on */
void print_big_text(int16_t y, int16_t x, uint8_t *text)
{
    for (; !(*text & SIGN_BIT); text++, x += BIG_CHAR_WIDTH) draw_big_char(*text, y, x);
}

/* 6e81 Draws an 8x8 character with 2 planes in the current colours. It is unpacked to a 3-plane picture first */
void draw_big_char(uint8_t ch, int16_t y, int16_t x)
{
    uint8_t *glyph = font8x8_two_plane + ch * (2 * GLYPH_ROWS);
    uint8_t *row = big_char_image;
    int16_t rows_left;

    for (rows_left = GLYPH_ROWS; rows_left; rows_left--, row += PIXELS3_BYTES) {
        row[0] = *glyph++;
        row[2] = *glyph++;
    }
    blit3(y, x, LOW(GLYPH_DIMS), HIGH(GLYPH_DIMS), big_char_image);
}
