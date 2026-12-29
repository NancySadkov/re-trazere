/* Window library: the critical error handler, the cursor, boxes with text, start and end of the screen, the text panel */
#include "setup.h"

#define INT24_NOT_A_DISK 0x8000         /* AX of int 24h */
#define INT24_WRITE 0x100
#define INT24_DRIVE 0xff
#define INT24_ERROR 0xff                /* DI */
#define DEVICE_CHARACTER 0x8000         /* attributes of a device header */
#define HARDERR_ABORT 2
#define HARDERR_RETRY 1
#define HARDERR_IGNORE 0
#define VIDEO_CURSOR_SHAPE 1            /* functions of int 10h */
#define VIDEO_GET_CURSOR 3
#define VIDEO_SET_PAGE 5
#define VIDEO_READ_CELL 8
#define VIDEO_WRITE_CELL 9
#define VIDEO_GET_MODE 15
#define CURSOR_HIDDEN 0x20
#define CURSOR_MONO_START 12            /* first and last line of the cursor */
#define CURSOR_MONO_END 13
#define CURSOR_COLOR_START 6
#define CURSOR_COLOR_END 7
#define TEXT_BOX_LINES 24
#define TEXT_BOX_CENTER_ROW 14
#define ALT_X_RIGHT 76                  /* the text about Alt-X ends in this column */
#define ERROR_TEXT_SIZE 250
#define PANEL_LEFT 3                    /* the text panel */
#define PANEL_TOP 3
#define PANEL_RIGHT 77
#define PANEL_BOTTOM 23
#define PANEL_TITLE_GAP 15              /* the text starts so many columns behind the length of the title */
#define PANEL_TEXT_WIDTH 73
#define PANEL_LINE_CHARS (PANEL_TEXT_WIDTH + 1)         /* for the estimate of the number of lines */
#define PANEL_ROWS 9                    /* last row when the whole text fits beside the title */
#define ROW_PANEL_MEMORY 13             /* of the message */
#define SCREEN_BYTES (SCREEN_COLUMNS * SCREEN_ROWS * 2)
#define DESKTOP_CHAR 0xb0
#define CENTER_COLUMN 39
#define TITLE_FIXED_CHARS 11            /* characters of the title line without the name */

struct device_header {
    void far *next;
    int16_t attributes;
    int16_t strategy, interrupt_routine;
    char name[8];
};

int16_t critical_error_popup = 1;
int16_t critical_error_seen = 0;
static char *critical_error_texts[] = {
    "Attempt to write on write-protected diskette", "Unknown unit", "Drive not ready (Door may be open)", "Unknown command",
    "Data error (CRC)", "Bad request structure length", "Seek error", "Unknown media type", "Sector not found",
    "Printer out of paper", "Write fault", "Read fault", "General drive failure", "Unknown error 13", "Unknown error 14",
    "Invalid disk change"
};
static char *disk_area_names[] = { "DOS area (system files)", "file allocation table", "directory", "data area" };

static char critical_error_text[ERROR_TEXT_SIZE];
static int16_t bad_fat;
static struct device_header error_device;
static struct text_window critical_error_window;
static int16_t saved_cursor[4];         /* row, column, first and last line */
int16_t color_scheme;
int16_t force_mono;                     /* -mono */
static void interrupt (far *saved_int1)();
static void interrupt (far *saved_int3)();
int16_t video_mode;
static char *panel_background;          /* the screen below the text panel */

/* For harderr(). Original bugs: the area of the disk is taken from the bits of the drive number (AL) and not from AH; the device
   header is read from the data segment of this program and not from the segment in BP */
int16_t critical_error_handler(int16_t error, int16_t ax, int16_t bp, int16_t si)
{
    bad_fat = 0;
    critical_error_text[0] = 0;
    if (ax & INT24_NOT_A_DISK) {
        error_device = *(struct device_header *)si;
        if (error_device.attributes & DEVICE_CHARACTER)
            sprintf(critical_error_text, "<<Critical error on device \"%-.8s\":>>\n", error_device.name);
        else {
            bad_fat = 1;
            sprintf(critical_error_text, "<<Bad FAT on drive %c:>>\n", (ax & INT24_DRIVE) + 'A');
        }
    } else sprintf(critical_error_text, "System error while %s %s on drive %c:.  ", ax & INT24_WRITE ? "writing" : "reading",
                   disk_area_names[(ax & 6) >> 1], (ax & INT24_DRIVE) + 'A');
    strcat(critical_error_text, critical_error_texts[error & INT24_ERROR]);
    strcat(critical_error_text, ".  ");
    strcat(critical_error_text, bad_fat ? "\n<<BAD FAT -- Turn the computer off!>>" : "Please correct the condition.");
    if (critical_error_popup) {
        critical_error_window.border = BORDER_SINGLE;
        critical_error_window.border_attr = COLOR(critical_error);
        critical_error_window.text_attr = COLOR(critical_error);
        critical_error_window.background = BACKGROUND_KEEP;
        draw_text_box(&critical_error_window, critical_error_text, ROW_CENTER);
        empty_stub_flush();
        show_copyright_or_press_key(0);
        close_window(&critical_error_window);
        if (bad_fat) hardresume(HARDERR_ABORT);
        else hardresume(HARDERR_RETRY);
    } else {
        critical_error_seen = 2;
        hardresume(HARDERR_IGNORE);
    }
    return 0;
}

void save_cursor_state(void)
{
    union REGS regs;

    regs.h.ah = VIDEO_GET_CURSOR;
    regs.h.bh = 0;
    int86(INT_VIDEO, &regs, &regs);
    saved_cursor[0] = regs.h.dh;
    saved_cursor[1] = regs.h.dl;
    saved_cursor[2] = regs.h.ch;
    saved_cursor[3] = regs.h.cl;
}

void restore_cursor_shape(void)
{
    union REGS regs;

    regs.h.ah = VIDEO_CURSOR_SHAPE;
    regs.h.ch = saved_cursor[2];
    regs.h.cl = saved_cursor[3];
    int86(INT_VIDEO, &regs, &regs);
}

void show_cursor(void)
{
    union REGS regs;

    regs.h.ah = VIDEO_CURSOR_SHAPE;
    if (video_mode == MONO) {
        regs.h.ch = CURSOR_MONO_START;
        regs.h.cl = CURSOR_MONO_END;
    } else {
        regs.h.ch = CURSOR_COLOR_START;
        regs.h.cl = CURSOR_COLOR_END;
    }
    int86(INT_VIDEO, &regs, &regs);
}

void hide_cursor(void)
{
    union REGS regs;

    regs.h.ah = VIDEO_CURSOR_SHAPE;
    regs.h.ch = CURSOR_HIDDEN;
    regs.h.cl = 0;
    int86(INT_VIDEO, &regs, &regs);
}

static int16_t text_box_width = TEXT_BOX_WIDTH;         /* of draw_text_box */

/* 0: the usual width */
void pascal set_text_box_width(int16_t width)
{
    text_box_width = width ? width : TEXT_BOX_WIDTH;
}

/* Opens a window that fits the text and writes it. Original bug: no check for more than 24 lines */
void pascal draw_text_box(struct text_window *window, char *text, int16_t row)
{
    int16_t line_length;
    uint16_t max_line_length = 0;
    char *line;
    int16_t line_count = 0;
    int16_t wrap_width;
    char lines[TEXT_BOX_LINES][SCREEN_COLUMNS + 1];
    int16_t i;

    switch (row) {
    case ROW_OF_WINDOW:
        wrap_width = window->x2 - window->x1 - 3;
        break;
    case ROW_CENTER_ONE_LINE:
        wrap_width = strlen(text) + 2;
        row = ROW_CENTER;
        break;
    default:
        wrap_width = text_box_width;
    }
    for (line = wrap_next_line(text, wrap_width); line != 0; line = wrap_next_line(0, wrap_width)) {
        if ((line_length = strlen(line)) > max_line_length) max_line_length = line_length;
        strcpy(lines[line_count++], line);
    }
    if (row != ROW_OF_WINDOW) {
        window->x1 = CENTER_COLUMN - max_line_length / 2;
        window->x2 = window->x1 + max_line_length + 4 - 1;
        window->y1 = row == ROW_CENTER ? TEXT_BOX_CENTER_ROW - line_count / 2 : row;
        window->y2 = window->y1 + line_count + 1;
    }
    open_window(window);
    textattr(window->text_attr);
    for (i = 0; i < line_count; i++) {
        gotoxy(3, i + 2);
        cputs(lines[i]);
    }
}

/* index: first word single or double, second word * 2 */
static char corner_top_left[4] = { '\xda', '\xd6', '\xd5', '\xc9' };            /* left, top */
static char corner_top_right[4] = { '\xbf', '\xb8', '\xb7', '\xbb' };           /* top, right */
static char corner_bottom_left[4] = { '\xc0', '\xd3', '\xd4', '\xc8' };         /* left, bottom */
static char corner_bottom_right[4] = { '\xd9', '\xbd', '\xbe', '\xbc' };        /* right, bottom */
static char horizontal_line[2] = { '\xc4', '\xcd' };
static char vertical_line[2] = { '\xb3', '\xba' };

/* style: BORDER_ */
void pascal draw_box_border(struct text_window *window, uint8_t style)
{
    char top_left, top_right, bottom_left, bottom_right, top_line, bottom_line, left_line, right_line;
    int16_t i;
    union REGS regs;

    top_left = corner_top_left[style & 3];
    top_right = corner_top_right[(style >> 1) & 3];
    bottom_left = corner_bottom_left[((style >> 2) & 2) | (style & 1)];
    bottom_right = corner_bottom_right[(style >> 2) & 3];
    top_line = horizontal_line[(style >> 1) & 1];
    bottom_line = horizontal_line[(style >> 3) & 1];
    left_line = vertical_line[style & 1];
    right_line = vertical_line[(style >> 2) & 1];
    gotoxy(window->x1, window->y1);
    putch(top_left);
    for (i = window->x1 + 1; i < window->x2; i++) putch(top_line);
    putch(top_right);
    for (i = window->y1 + 1; i < window->y2; i++) {
        gotoxy(window->x1, i);
        putch(left_line);
        gotoxy(window->x2, i);
        putch(right_line);
    }
    gotoxy(window->x1, window->y2);
    putch(bottom_left);
    for (i = window->x1 + 1; i < window->x2; i++) putch(bottom_line);
    if (window->x2 == SCREEN_COLUMNS && window->y2 == SCREEN_ROWS) {    /* putch in the last cell would scroll the screen */
        gotoxy(window->x2 - 1, window->y2);
        regs.h.ah = VIDEO_READ_CELL;
        regs.h.bh = 0;
        int86(INT_VIDEO, &regs, &regs);
        gotoxy(window->x2, window->y2);
        regs.h.bl = regs.h.ah;
        regs.h.ah = VIDEO_WRITE_CELL;
        regs.h.al = bottom_right;
        regs.h.bh = 0;
        regs.x.cx = 1;
        int86(INT_VIDEO, &regs, &regs);
    } else putch(bottom_right);
}

static int16_t saved_cbrk = 0;

/* Text mode, handlers, background, title line and foot line. Original bug: the loop for the background writes 8000 bytes into a
   block of 4000; nothing is behind it in the heap yet */
void init_screen(void)
{
    char *screen_cells;
    char *p;
    int16_t i;
    union REGS regs;

    saved_int1 = getvect(1);
    saved_int3 = getvect(3);
    saved_cbrk = getcbrk();
    setcbrk(0);
    ctrlbrk(ctrl_break_handler);
    harderr(critical_error_handler);
    regs.h.ah = VIDEO_GET_MODE;
    int86(INT_VIDEO, &regs, &regs);
    switch (video_mode = regs.h.al) {
    case BW80:
    case MONO:
        color_scheme = 1;
        break;
    case C80:
        color_scheme = 0;
        break;
    default:
        puts("This program works only in 80 column text\n");
        puts("modes (modes 2, 3, and 7). Use MODE to set.\n");
        exit(1);
    }
    if (force_mono) color_scheme = 1;
    save_cursor_state();
    hide_cursor();
    regs.h.ah = VIDEO_SET_PAGE;
    regs.h.al = 0;
    int86(INT_VIDEO, &regs, &regs);
    if ((screen_cells = malloc(SCREEN_BYTES)) == 0) message_box("Not enough memory", ROW_CENTER, 0);
    p = screen_cells;
    for (i = 1; i <= SCREEN_BYTES; i++) {
        *p++ = DESKTOP_CHAR;
        *p++ = ATTR_PANEL;
    }
    puttext(1, 1, SCREEN_COLUMNS, SCREEN_ROWS, screen_cells);
    free(screen_cells);
    textattr(COLOR(screen_title));
    gotoxy(CENTER_COLUMN - (strlen(program_title) + strlen(version_text) + TITLE_FIXED_CHARS) / 2, 1);
    cprintf(" %s - Version %s ", program_title, version_text);
    gotoxy(ALT_X_RIGHT - strlen(text_alt_x), SCREEN_ROWS);
    cprintf(" %s ", text_alt_x);
}

/* At the end of the program */
void pascal restore_screen(char *message)
{
    struct text_window message_window;

    restore_cursor_shape();
    window(1, 1, SCREEN_COLUMNS, SCREEN_ROWS);
    textattr(ATTR_NORMAL);
    clrscr();
    if (message != 0) {
        message_window.border = BORDER_SINGLE;
        message_window.border_attr = COLOR(message);
        message_window.text_attr = COLOR(message);
        message_window.background = BACKGROUND_KEEP;
        set_text_box_width(TEXT_WIDTH);
        draw_text_box(&message_window, message, ROW_CENTER);
    }
    window(1, 1, SCREEN_COLUMNS, SCREEN_ROWS);
    textattr(ATTR_NORMAL);
    gotoxy(1, SCREEN_ROWS - 1);
    setvect(1, saved_int1);
    setvect(3, saved_int3);
    setcbrk(saved_cbrk);
}

/* The panel at the top: the title at the left, the first four lines of the text to the right of it, the rest below. Original bug:
   when the text has less than four lines, cputs gets a null pointer and prints the start of the data segment (texts here are longer) */
void pascal show_screen_text(char *title, char *text)
{
    int16_t text_x, title_length;
    uint16_t text_length;
    int16_t bottom_row, wrap_width;
    int16_t left, top, right, bottom;
    char *next, *line_start;
    int16_t columns, rows, size;
    char *line;
    int16_t i;

    left = PANEL_LEFT;
    top = PANEL_TOP;
    right = PANEL_RIGHT;
    bottom = PANEL_BOTTOM;
    columns = right + 2;
    rows = bottom + 1;
    size = columns * rows * 2;
    text_x = (title_length = strlen(title)) + PANEL_TITLE_GAP;
    wrap_width = PANEL_TEXT_WIDTH - text_x;
    text_length = strlen(text);
    if (wrap_width * 4 > text_length) bottom_row = PANEL_ROWS;
    else bottom_row = (text_length - wrap_width * 4) / PANEL_LINE_CHARS + PANEL_ROWS + 1;
    next = text;
    for (line_start = text; (next = strchr(line_start, '\n')) != 0; line_start = next) {
        bottom_row++;
        next++;
    }
    if (panel_background == 0) {
        if ((panel_background = malloc(size)) == 0) message_box("Limited memory, install graphics will be sacrificed.", ROW_PANEL_MEMORY, 0);
        gettext(left, top, right + 2, bottom + 1, panel_background);
    } else puttext(left, top, right + 2, bottom + 1, panel_background);
    window(left, top, right, bottom_row);
    window(1, 1, SCREEN_COLUMNS, SCREEN_ROWS);
    draw_window_shadow(left, top, right, bottom_row);
    window(left, top, right, bottom_row);
    textattr(ATTR_PANEL);
    clrscr();
    line = wrap_next_line(text, wrap_width);
    gotoxy(text_x, 2);
    cputs(line);
    gotoxy(8, 3);
    cputs(title);
    line = wrap_next_line(0, wrap_width);
    gotoxy(text_x, 3);
    cputs(line);
    gotoxy(8, 4);
    for (i = 0; i < title_length; i++) putch('\xc4');
    line = wrap_next_line(0, wrap_width);
    gotoxy(text_x, 4);
    cputs(line);
    line = wrap_next_line(0, wrap_width);
    gotoxy(text_x, 5);
    cputs(line);
    wrap_width = PANEL_TEXT_WIDTH;
    line = wrap_next_line(0, wrap_width);
    for (i = 6; line != 0; i++) {
        if (i == 6 && strlen(line) < text_x) gotoxy(text_x, i);
        else gotoxy(2, i);
        cputs(line);
        line = wrap_next_line(0, wrap_width);
    }
}
