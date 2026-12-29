/* LEGPIC.EXE: title pictures, logo animations and the menu for loading a saved game. LBOOT starts it twice for a new game: the
   second time, after SELECT, the save block holds the party and only the first picture is shown. */
#include "program.h"

static void near wait_ticks(uint16_t ticks)
{
    bios_comm.tick_countdown = ticks;
    while (bios_comm.tick_countdown != 0) ;
}

/* Waits for a key; scan codes from 80h on are no keys */
static ScanCode near wait_key(void)
{
    ScanCode key;

    do key = last_scancode;
    while (key == KEY_NONE || (key & SIGN_BIT));
    return key;
}

static void near show_picture(void)
{
    depack_picture();
    set_game_palette();
    present_frame();
}

/* Logo animations and pictures until a key is pressed, at most once through */
static void near play_attract_loop(void)
{
    show_first_picture();
    load_pac_file(fname_title_pac);
    wait_ticks(PICTURE_TICKS);
    if (last_scancode != KEY_NONE) return;
    if (video_type < VIDEO_FIRST_PLANAR) {                      /* CGA and Tandy get a picture instead of the first animation */
        load_pac_file(fname_mcga_pac);
        show_picture();
        load_pac_file(fname_title_pac);
        wait_ticks(PICTURE_TICKS);
    }
    else {
        load_tap_file(fname_m_tap);
        if (last_scancode != KEY_NONE) return;
        play_tap_animation(script_m_tap);
    }
    if (last_scancode != KEY_NONE) return;
    load_tap_file(fname_d_tap);
    if (last_scancode != KEY_NONE) return;
    play_tap_animation(script_d_tap);
    if (last_scancode != KEY_NONE) return;
    show_picture();
    bios_comm.tick_countdown = PICTURE_TICKS;
    do
        if (last_scancode != KEY_NONE) return;
    while (bios_comm.tick_countdown != 0);
    play_tap_animation(script_d_tap);
}

/* Title picture with the menu; KEY_NONE after 5.5 seconds */
static ScanCode near show_start_menu(void)
{
    ScanCode key;
    uint16_t waits;

    clear_frame_buffer();
    present_frame();
    depack_picture();
    set_game_palette();
    print_text(msg_menu);
    present_frame();
    for (waits = MENU_WAITS; waits != 0; waits--) {
        bios_comm.tick_countdown = MENU_TICKS;
        last_scancode = KEY_NONE;
        do {
            key = last_scancode;
            if (key & SIGN_BIT) last_scancode = KEY_NONE;
            else if (key != KEY_NONE) return key;
        } while ((key & SIGN_BIT) || bios_comm.tick_countdown != 0);
    }
    return KEY_NONE;
}

/* Reads LEGEND0n.SAV into the save block. The carry flags of read and close are both looked at, but not the number of bytes */
static bool8 near load_saved_game(void)
{
    DosResult file = dos_open_read(fname_save), block;

    if (file.failed) return FALSE;
    block = dos_read(file.value, DOS_READ_MAX, FARPTR(uint8_t, save_block_segment, 0));
    if (dos_close(file.value).failed) return FALSE;
    return !block.failed;
}

static void near ask_save_number(void)
{
    uint8_t digit;
    DosResult file;

    clear_frame_buffer();
    print_text(msg_which_file);
    present_frame();
    clear_frame_buffer();
    do {
        digit = wait_key();
        if (digit == KEY_ESC) return;
        if (digit == KEY_0) digit = 1;                          /* the key 0 is behind the 9 */
        digit += SCANCODE_TO_DIGIT;
    } while (digit < CHAR_0 || digit >= CHAR_AFTER_9);
    msg_save_digit = digit;
    fname_save[SAVE_NAME_DIGIT] = digit;
    print_text(msg_ready_to_load);                              /* goes on with msg_save_digit and the text behind it */
    present_frame();
    clear_frame_buffer();
    last_scancode = KEY_NONE;
    if (wait_key() == KEY_ESC) return;
    if (!load_saved_game()) print_text(msg_load_failure);
    file = dos_open_read(fname_title_pac);                      /* is the program disk back in the drive? */
    if (file.failed) print_text(msg_replace_disk);
    else dos_close(file.value);
    print_text(msg_press_any_key);
    present_frame();
    last_scancode = KEY_NONE;
    wait_key();
}

/* 0000 The whole program */
void legpic_main(Segment psp_segment)
{
    DosResult block;
    ScanCode key;

    dos_resize(psp_segment, PROGRAM_PARAGRAPHS(psp_segment));
    block = dos_allocate(TAP_BUFFER_PARAS);
    if (block.failed) dos_exit(LOW(DOS_EXIT_AX));
    tap_segment = SEGMENT(block.value);
    save_block_segment = bios_comm.save_segment;
    video_type = bios_comm.video_type;
    if (video_type >= VIDEO_FIRST_PLANAR) bios_video_call(VIDEO_MODE_EGA_320, 0, 0, 0);
    else bios_video_call(video_type == VIDEO_CGA ? VIDEO_MODE_CGA_320 : VIDEO_SET_MODE_09H, 0, 0, 0);
    init_video_hardware();

    disable();
    old_int9_segment = int9_vector.segment;
    old_int9_offset = int9_vector.offset;
    SET_VECTOR(int9_vector, keyboard_isr);
    enable();

    if (*FARPTR(uint16_t, save_block_segment, 0) == SAVE_BLOCK_NEW) {
        do {
            play_attract_loop();
            key = show_start_menu();
        } while (key == KEY_NONE);
        if (key == KEY_F1) ask_save_number();
    }
    else {
        show_first_picture();
        wait_ticks(PICTURE_TICKS);
    }
    depack_picture();
    present_frame();

    disable();
    int9_vector.offset = old_int9_offset;
    int9_vector.segment = old_int9_segment;
    enable();
    dos_exit(LOW(DOS_EXIT_AX));
}

/* 008d PACS\4XUSA.PAC with its own colours */
void show_first_picture(void)
{
    load_pac_file(fname_4xusa_pac);
    if (video_type >= VIDEO_FIRST_PLANAR) {
        clear_frame_buffer();
        present_frame();
        if (video_type == VIDEO_EGA) set_ega_palette(picture_ega_palette);
        else set_dac_palette(picture_dac_palette);
    }
    depack_picture();
    present_frame();
}

/* 02bb Reads a packed picture. Original bug: a missing file is not noticed */
void load_pac_file(char far *file_name)
{
    uint16_t handle = dos_open_read(file_name).value;

    dos_read(handle, PAC_FILE_MAX, packed_picture);
    dos_close(handle);
}

/* 02e2 INT 9: keeps the last key pressed, without the prefix e0h and the left shift key */
void interrupt far keyboard_isr(void)
{
    uint8_t code = inportb(PORT_KBD_DATA);
    uint8_t control;

    if (code < KBD_EXTENDED_PREFIX && !(code & SIGN_BIT) && code != KEY_LSHIFT) last_scancode = code;
    control = inportb(PORT_KBD_CONTROL);
    outportb(PORT_KBD_CONTROL, control | KBD_ACK_BIT);
    outportb(PORT_KBD_CONTROL, control);
    outportb(PORT_PIC_COMMAND, PIC_EOI);
}

/* 030d */
void depack_picture(void)
{
    depack_pac(packed_picture, frame_buffer);
}

/* 031e */
void clear_frame_buffer(void)
{
    uint16_t i;
    uint16_t *words = (uint16_t *)frame_buffer;

    for (i = FRAME_WORDS; i != 0; i--) *words++ = 0;
}

/* 0613 Prints a text into the frame buffer, up to a control code that ends it */
void print_text(uint8_t *text)
{
    TextCodeResult code;
    uint16_t text_pos = 0;
    uint8_t ch;

    for (;;) {
        ch = *text++;
        if (ch & SIGN_BIT) {
            code = text_control_code(ch, text, text_pos);
            if (code.end) return;
            text = code.next;
            text_pos = code.text_pos;
        }
        else
            text_pos = draw_text_char(ch, text_pos);
    }
}

/* 0628 */
TextCodeResult text_control_code(TextCode code, uint8_t *args, uint16_t text_pos)
{
    TextCodeResult result;
    uint8_t value = *args++;

    result.end = FALSE;
    switch (code) {
    case TXT_COLOUR: text_color = value; break;
    case TXT_BACKGROUND: text_background_color = value; break;
    case TXT_CURSOR: text_pos = *args++ * SCREEN_WIDTH + value; break;          /* column, pixel row */
    case TXT_NUMBER: args += 3; break;                                          /* only SELECT prints numbers */
    default: result.end = TRUE;
    }
    result.next = args;
    result.text_pos = text_pos;
    return result;
}

/* 0665 Original bug: with text_opaque the value of text_opaque itself is the background colour, not text_background_color. It is
   never set here */
uint16_t draw_text_char(uint8_t ch, uint16_t text_pos)
{
    return draw_glyph_in_buffer(frame_buffer, ch, text_pos, text_color, text_opaque, text_opaque);
}
