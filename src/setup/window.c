/* Window library: windows with border and shadow, and line breaks */
#include "setup.h"

#define EXPANDED_PERCENT 150L           /* size of the buffer for a text with its variables */

#define VIDEO_READ_CELL 8               /* functions of int 10h */
#define VIDEO_WRITE_CELL 9
#define SOFT_HYPHEN '\xf9'

/* 1: the window is open, 0: no memory for the background. The shadow is 2 columns and 1 row outside of the window */
int16_t pascal open_window(struct text_window *w)
{
    int16_t columns, rows, size;

    columns = w->x2 + 2 - w->x1 + 1;
    rows = w->y2 + 1 - w->y1 + 1;
    size = columns * rows * 2;
    if (w->background == BACKGROUND_KEEP) {
        if ((w->background = malloc(size)) == 0) return 0;
        gettext(w->x1, w->y1, w->x2 + 2, w->y2 + 1, w->background);
    } else w->background = 0;
    gettextinfo(&w->old);
    textattr(w->text_attr);
    window(w->x1, w->y1, w->x2, w->y2);
    clrscr();
    window(1, 1, SCREEN_COLUMNS, SCREEN_ROWS);
    draw_window_shadow(w->x1, w->y1, w->x2, w->y2);
    textattr(w->border_attr);
    draw_box_border(w, w->border);
    window(w->x1, w->y1, w->x2, w->y2);
    return 1;
}

/* Without border and shadow. Not used */
int16_t pascal open_plain_window(struct text_window *w)
{
    int16_t columns, rows, size;

    columns = w->x2 - w->x1 + 1;
    rows = w->y2 - w->y1 + 1;
    size = columns * rows * 2;
    if (w->background == BACKGROUND_KEEP) {
        if ((w->background = malloc(size)) == 0) return 0;
        gettext(w->x1, w->y1, w->x2, w->y2, w->background);
    } else w->background = 0;
    gettextinfo(&w->old);
    textattr(w->text_attr);
    window(w->x1, w->y1, w->x2, w->y2);
    clrscr();
    window(1, 1, SCREEN_COLUMNS, SCREEN_ROWS);
    return 1;
}

void shade_cell(int16_t x, int16_t y);

void draw_window_shadow(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    int16_t top, bottom, left, right;
    int16_t y, x;

    top = y1 + 1;
    bottom = y2 + 1;
    left = x1 + 1;
    right = x2 + 1;
    for (y = top; y <= bottom; y++) {
        shade_cell(right, y);
        shade_cell(right + 1, y);
    }
    for (x = left + 1; x <= right; x++) shade_cell(x, bottom);
}

/* Shows the character of a cell in grey on black */
void shade_cell(int16_t x, int16_t y)
{
    union REGS regs;

    gotoxy(x, y);
    regs.h.ah = VIDEO_READ_CELL;
    regs.h.bh = 0;
    int86(INT_VIDEO, &regs, &regs);
    gotoxy(x, y);
    regs.h.ah = VIDEO_WRITE_CELL;
    regs.h.bl = ATTR_NORMAL;
    regs.h.bh = 0;
    regs.x.cx = 1;
    int86(INT_VIDEO, &regs, &regs);
}

/* Brings the screen and the conio state from before open_window back */
void pascal close_window(struct text_window *w)
{
    if (w->background != 0) {
        puttext(w->x1, w->y1, w->x2 + 2, w->y2 + 1, w->background);
        free(w->background);
        w->background = BACKGROUND_KEEP;
    }
    window(w->old.winleft, w->old.wintop, w->old.winright, w->old.winbottom);
    textattr(w->old.attribute);
    gotoxy(w->old.curx, w->old.cury);
}

static char *wrap_buffer = 0;
static char line_buffer[SCREEN_COLUMNS];
static char *wrap_position;

/* The next line of a text with at most width characters; 0 at the end. text: a new text (its variables are replaced), or 0 to go on */
char *pascal wrap_next_line(char *text, int16_t width)
{
    char *break_position, *break_out;                   /* the last place for a line break, in the text and in the line */
    char line_ends;
    int16_t size;
    char *out;
    int16_t column;

    if (text != 0) {
        size = EXPANDED_PERCENT * strlen(text) / PERCENT_ALL;     /* room for the variables */
        wrap_position = wrap_buffer = wrap_buffer == 0 ? malloc(size) : realloc(wrap_buffer, size);
        if (wrap_position == 0) return 0;
        expand_text_variables(text, wrap_position);
    }
    while (*wrap_position == ' ') wrap_position++;
    if (*wrap_position == 0) return 0;
    out = line_buffer;
    break_position = wrap_position;
    break_out = out;
    for (column = line_ends = 0; column <= width && !line_ends; column++)
        switch (*wrap_position) {
        case SOFT_HYPHEN:                               /* shown only at a line break */
            if (column < width) {
                break_position = wrap_position;
                break_out = out;
            }
            wrap_position++;
            column--;
            break;
        case ' ':
            break_out = out;
            *out++ = *wrap_position;
            wrap_position++;
            break_position = wrap_position;
            break;
        case '-':
        case '\\':
            *out++ = *wrap_position++;
            if (*wrap_position != '-') {
                break_out = out;
                break_position = wrap_position;
            }
            break;
        case 0:
            line_ends = 1;
            break;
        case '\n':
            line_ends = 1;
            wrap_position++;
            break;
        default:
            *out++ = *wrap_position++;
        }
    if (!line_ends) {
        if (*break_position == SOFT_HYPHEN) {
            *break_out++ = '-';
            break_position++;
        }
        *break_out = 0;
        wrap_position = break_position;
    } else *out = 0;
    return line_buffer;
}
