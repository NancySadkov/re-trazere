/* INTRO.EXE: reads LEGEND.CFG, checks that the machine is the one the game was installed on, and leaves the
   configuration at 0000:04F0 for LBOOT and the other programs. */
#include "program.h"

static uint8_t far * near config_text(Offset position)
{
    return FARPTR(uint8_t, config_buffer_segment, position);
}

/* First letter of the value of a tag as a small letter. Original bug: when the tag is missing, this is the byte at 64h of the file */
static uint8_t near config_letter(char *tag)
{
    ConfigValue value = find_config_tag(tag);

    return *value.text | TO_LOWER_BIT;
}

/* The number behind ROUTE=, at most 5 digits; 16 bits */
static uint16_t near parse_route(char far *text)
{
    uint16_t i, position, route = 0;
    uint8_t digit;

    for (i = 0; i < ROUTE_DIGITS; i++) {
        digit = *text++;
        if (digit < CHAR_0 || digit >= CHAR_AFTER_9) break;
        for (position = 0; position < ROUTE_DIGITS - 1; position++) route_digits[position] = route_digits[position + 1];
        route_digits[ROUTE_DIGITS - 1] = digit & DIGIT_VALUE_MASK;
    }
    for (i = 0; i < ROUTE_DIGITS; i++) route = route * DECIMAL_BASE + route_digits[i];
    return route;
}

/* INTRO's own check has failed: message, and no game */
static void near hardware_changed_fail(void)
{
    print_message(msg_hardware_changed);
    bios_comm.video_type = VIDEO_CHECK_FAILED;
    dos_exit(LOW(DOS_EXIT_AX));
}

static void near parse_video_option(void)
{
    VideoType video;

    switch (config_letter(tag_video)) {
    case CHAR_T: video = VIDEO_TANDY; break;
    case CHAR_V: video = VIDEO_VGA; break;
    case CHAR_E: video = VIDEO_EGA; break;
    default: video = VIDEO_CGA;
    }
    bios_comm.video_type = video;
}

static void near parse_locator_option(void)
{
    LocatorType locator = LOCATOR_KEYBOARD;
    Registers r;

    r.ax = r.bx = r.cx = r.dx = r.si = r.di = r.bp = 0;                         /* mouse reset; AX = 0: no mouse */
    r.ds = r.es = PARAGRAPH(SEG_DATA);
    call_interrupt(INT_MOUSE, &r);
    if (LOW(r.ax) != 0 && config_letter(tag_locator) != CHAR_K) locator = LOCATOR_MOUSE;
    bios_comm.locator = locator;
}

static void near parse_sound_option(void)
{
    SoundType sound;

    switch (config_letter(tag_sound)) {
    case CHAR_N: sound = SOUND_NONE; break;
    case CHAR_A: sound = SOUND_ADLIB; break;
    case CHAR_R: sound = SOUND_ROLAND; break;
    default: sound = SOUND_SPEAKER;
    }
    bios_comm.sound_type = sound;
}

/* Sends the instruments of R00.BIN to the MT-32. Without a Roland card the speaker is used */
static void near init_roland_card(void)
{
    Registers r;

    print_message(msg_init_roland);
    sound_driver_segment = SEGMENT(dos_allocate(DRIVER_BUFFER_PARAS).value);
    timbre_bank_segment = SEGMENT(dos_allocate(DRIVER_BUFFER_PARAS).value);
    load_file(fname_sound_driver, sound_driver_segment);
    load_file(fname_timbre_bank, timbre_bank_segment);
    r.ax = S00_FN_INIT_ROLAND;
    r.dx = PARAGRAPH(timbre_bank_segment);
    r.bx = r.cx = r.si = r.di = r.bp = 0;
    r.ds = r.es = PARAGRAPH(SEG_DATA);
    call_with_registers(FAR_ADDRESS(sound_driver_entry), &r);
    if (r.flags & FLAG_CARRY)
        bios_comm.sound_type = SOUND_SPEAKER;
    else {
        r.ax = S00_FN_SHUTDOWN_AX;
        call_with_registers(FAR_ADDRESS(sound_driver_entry), &r);
    }
}

/* 0000 The whole program */
void intro_main(Segment psp_segment)
{
    ConfigValue route;

    dos_resize(psp_segment, PROGRAM_PARAS);
    bios_comm.saved_video_mode = LOW(bios_video_call(DOS_FUNCTION(VIDEO_GET_MODE), 0, 0, 0));
    bios_video_call(VIDEO_SET_PAGE_00H, 0, 0, 0);
    bios_video_call(VIDEO_SCROLL_UP_00H, WORD(TEXT_ATTR_GREY, 0), 0, WORD(SCREEN_LAST_ROW, SCREEN_LAST_COL));  /* clears the screen */
    config_buffer_segment = SEGMENT(dos_allocate(CONFIG_BUFFER_PARAS).value);
    if (load_file(fname_config, config_buffer_segment)) hardware_changed_fail();
    route = find_config_tag(tag_route);
    if (route.not_found) hardware_changed_fail();
    if (parse_route(route.text) != machine_fingerprint_crc()) hardware_changed_fail();
    parse_video_option();
    parse_locator_option();
    parse_sound_option();
    if (bios_comm.sound_type == SOUND_ROLAND) init_roland_card();
    print_message(msg_loading);
    dos_exit(LOW(DOS_EXIT_AX));
}

/* 0196 Searches a tag (its length, then the text) in the first 64h bytes of the configuration; result: the text behind it */
ConfigValue find_config_tag(char *tag)
{
    ConfigValue result;
    Offset position = 0;
    uint16_t matched;
    uint16_t length = (uint8_t)tag[0];

    for (;;) {
        while (*config_text(position) != tag[1])
            if (++position >= CONFIG_SCAN_LIMIT) {
                result.text = (char far *)config_text(position);
                result.not_found = TRUE;
                return result;
            }
        matched = 1;
        do {
            matched++;
            position++;
        } while (matched <= length && *config_text(position) == tag[matched]);
        if (matched > length) break;
    }
    result.text = (char far *)config_text(position);
    result.not_found = FALSE;
    return result;
}

/* 01cd Reads a file to the start of a segment; TRUE after an error of DOS */
bool8 load_file(char *file_name, Segment dest_segment)
{
    DosResult file = dos_open_read(file_name);

    if (file.failed) return TRUE;
    if (dos_read(file.value, LOAD_FILE_MAX, FARPTR(uint8_t, dest_segment, 0)).failed) return TRUE;
    return dos_close(file.value).failed;
}

/* 01ef Text for the BIOS: fc column row = position, ff = end */
void print_message(uint8_t *text)
{
    uint8_t ch;

    while ((ch = *text++) != TXT_END) text = print_message_char(ch, text);
}

/* 01f9 One character, or a new position and the character behind it; returns the rest of the text */
uint8_t *print_message_char(uint8_t ch, uint8_t *text)
{
    if (ch & SIGN_BIT) {
        text_cursor_col = *text++;
        text_cursor_row = *text++;
        ch = *text++;
    }
    bios_video_call(DOS_FUNCTION(VIDEO_SET_CURSOR), 0, 0, WORD(text_cursor_row, text_cursor_col));
    text_cursor_col++;
    bios_video_call(WORD(VIDEO_WRITE_CHAR_ATTR, ch), TEXT_ATTR_GREY, 1, 0);
    return text;
}
