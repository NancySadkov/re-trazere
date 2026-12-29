/* Window library: the colours, and the window that shows the progress of the installation */
#include "setup.h"

struct color_scheme color_schemes[2] = {
    {
        ATTR(WHITE, BLUE), ATTR(BLUE, BLACK), ATTR(BLACK, LIGHTGRAY),   /* 0, 1, 2 not used */
        ATTR(WHITE, RED), ATTR(BLACK, LIGHTGRAY),                       /* screen title, 4 not used */
        ATTR(WHITE, RED), ATTR(BLACK, RED),                             /* exit text, border */
        ATTR(BLACK, LIGHTGRAY),                                         /* message */
        ATTR(BLACK, LIGHTGRAY), ATTR(BLUE, LIGHTGRAY),                  /* press key: text, border */
        /* menu: text, selected, border, title */
        ATTR(WHITE, CYAN), ATTR(WHITE, BLACK), ATTR(WHITE, CYAN), ATTR(WHITE, CYAN),
        /* input: border, text, field */
        ATTR(BLACK, LIGHTGRAY), ATTR(BLACK, LIGHTGRAY), ATTR(BLACK, LIGHTGRAY),
        /* progress: border, text, phase, file, bar */
        ATTR(WHITE, BLUE), ATTR(WHITE, BLUE), ATTR(WHITE, LIGHTGRAY), ATTR(BLACK, LIGHTGRAY), ATTR(WHITE, BLUE),
        ATTR(WHITE, RED)                                                /* critical error */
    },
    {
        ATTR(WHITE, BLACK), ATTR(WHITE, BLACK), ATTR(WHITE, BLACK),     /* 0, 1, 2 not used */
        ATTR(BLACK, LIGHTGRAY), ATTR(WHITE, BLACK),                     /* screen title, 4 not used */
        ATTR(WHITE, BLACK), ATTR(WHITE, BLACK),                         /* exit text, border */
        ATTR(WHITE, BLACK),                                             /* message */
        ATTR(WHITE, BLACK), ATTR(WHITE, BLACK),                         /* press key: text, border */
        /* menu: text, selected, border, title */
        ATTR(WHITE, BLACK), ATTR(BLACK, LIGHTGRAY), ATTR(BLACK, LIGHTGRAY), ATTR(BLACK, LIGHTGRAY),
        /* input: border, text, field */
        ATTR(WHITE, BLACK), ATTR(WHITE, BLACK), ATTR(WHITE, BLACK),
        /* progress: border, text, phase, file, bar */
        ATTR(WHITE, BLACK), ATTR(WHITE, BLACK), ATTR(BLACK, LIGHTGRAY), ATTR(WHITE, LIGHTGRAY), ATTR(WHITE, BLACK),
        ATTR(BLACK, LIGHTGRAY)                                          /* critical error */
    }
};

#define DISPLAY_PATH_LAST 39            /* longest path in the window */
#define BAR_LENGTH 34
#define BAR_EMPTY '\xb0'
#define BAR_FULL '\xdb'
#define BAR_COLUMN 10
#define FILE_TEXT_ROW 6
#define FILE_BAR_ROW 7
#define TOTAL_TEXT_ROW 9
#define TOTAL_BAR_ROW 10
#define TOTAL_PERCENT_MAX 99            /* the installation is not finished yet */
#define PHASE_ROW 2
#define NAME_COLUMN 7
#define NAME_ROW 4
#define READING_COLUMN 4
#define SEARCHING_COLUMN 21
#define WRITING_COLUMN 40

static uint8_t progress_window_open = 0;
static uint8_t progress_blink = 0;      /* changes with every call, not used */
static char *progress_labels[3] = { " READING ", " WRITING ", " SEARCHING " };
static char bar_text[BAR_LENGTH + 2];
static struct text_window progress_window;

/* C:\DIRECTORY\FILE becomes C:...\FILE */
void pascal shorten_path_for_display(char *out, char *path)
{
    int16_t length;
    char *rest;

    length = strlen(path);
    if (length > DISPLAY_PATH_LAST) {
        length += 3;
        sprintf(out, "%c:...", *path);
        for (rest = path + 2; length > DISPLAY_PATH_LAST || *rest != '\\'; rest++) length--;
        strcat(out, rest);
    } else strcpy(out, path);
    return;
}

/* phase: COPY_. Opens the window when it is needed */
void pascal show_copy_progress(uint8_t phase, char *file_name, int16_t file_percent, int16_t total_percent)
{
    int16_t bar_length;
    char display_name[DISPLAY_PATH_LAST + 1];

    if (!progress_window_open && phase != COPY_CLOSE) {
        progress_window.x1 = PROGRESS_X1;
        progress_window.y1 = PROGRESS_Y1;
        progress_window.x2 = progress_window.x1 + PROGRESS_X2_OFFSET;
        progress_window.y2 = PROGRESS_Y2;
        progress_window.border = BORDER_SINGLE;
        progress_window.border_attr = COLOR(progress_border);
        progress_window.text_attr = COLOR(progress_text);
        progress_window.background = BACKGROUND_KEEP;
        progress_window_open = 1;
        open_window(&progress_window);
        memset(bar_text, ' ', BAR_LENGTH - 1);
        bar_text[BAR_LENGTH] = 0;
    } else if (progress_window_open) window(progress_window.x1, progress_window.y1, progress_window.x2, progress_window.y2);
    shorten_path_for_display(display_name, file_name);
    progress_blink = !progress_blink;
    switch (phase) {
    case COPY_READING:
        textattr(COLOR(progress_file));
        gotoxy(NAME_COLUMN, NAME_ROW);
        cprintf("%-*s", DISPLAY_PATH_LAST, display_name);
        textattr(COLOR(progress_text));
        gotoxy(WRITING_COLUMN, PHASE_ROW);
        cputs(progress_labels[COPY_WRITING]);
        gotoxy(SEARCHING_COLUMN, PHASE_ROW);
        cputs(progress_labels[COPY_SEARCHING]);
        textattr(COLOR(progress_phase) | BLINK);
        gotoxy(READING_COLUMN, PHASE_ROW);
        cputs(progress_labels[COPY_READING]);
        break;
    case COPY_WRITING:
        textattr(COLOR(progress_file));
        gotoxy(NAME_COLUMN, NAME_ROW);
        cprintf("%-*s", DISPLAY_PATH_LAST, display_name);
        textattr(COLOR(progress_text));
        gotoxy(READING_COLUMN, PHASE_ROW);
        cputs(progress_labels[COPY_READING]);
        gotoxy(SEARCHING_COLUMN, PHASE_ROW);
        cputs(progress_labels[COPY_SEARCHING]);
        textattr(COLOR(progress_phase) | BLINK);
        gotoxy(WRITING_COLUMN, PHASE_ROW);
        cputs(progress_labels[COPY_WRITING]);
        break;
    case COPY_SEARCHING:
        textattr(COLOR(progress_file));
        gotoxy(NAME_COLUMN, NAME_ROW);
        cprintf("%-*s", DISPLAY_PATH_LAST, display_name);
        textattr(COLOR(progress_text));
        gotoxy(WRITING_COLUMN, PHASE_ROW);
        cputs(progress_labels[COPY_WRITING]);
        gotoxy(READING_COLUMN, PHASE_ROW);
        cputs(progress_labels[COPY_READING]);
        textattr(COLOR(progress_phase) | BLINK);
        gotoxy(SEARCHING_COLUMN, PHASE_ROW);
        cputs(progress_labels[COPY_SEARCHING]);
        break;
    case COPY_CLOSE:
        if (progress_window_open) {
            close_window(&progress_window);
            progress_window_open = 0;
        }
        return;
    }
    textattr(COLOR(progress_bar));
    if (file_percent > PERCENT_ALL - 1) file_percent = PERCENT_ALL;
    if (phase != COPY_SEARCHING) {
        textattr(COLOR(progress_bar));
        bar_length = file_percent * BAR_LENGTH / PERCENT_ALL;
        strnset(bar_text, BAR_EMPTY, BAR_LENGTH);
        strnset(bar_text, BAR_FULL, bar_length);
        gotoxy(BAR_COLUMN, FILE_TEXT_ROW);
        cprintf("%d%% of file complete           ", file_percent);
        gotoxy(BAR_COLUMN, FILE_BAR_ROW);
        cputs(bar_text);
    } else {
        textattr(COLOR(progress_text));
        strnset(bar_text, ' ', BAR_LENGTH);
        gotoxy(BAR_COLUMN, FILE_TEXT_ROW);
        cprintf("                                 ");
        gotoxy(BAR_COLUMN, FILE_BAR_ROW);
        cputs(bar_text);
        textattr(COLOR(progress_bar));
    }
    if (total_percent > TOTAL_PERCENT_MAX) total_percent = TOTAL_PERCENT_MAX;
    bar_length = total_percent * BAR_LENGTH / PERCENT_ALL;
    strnset(bar_text, BAR_EMPTY, BAR_LENGTH);
    strnset(bar_text, BAR_FULL, bar_length);
    gotoxy(BAR_COLUMN, TOTAL_TEXT_ROW);
    cprintf("%d%% of installation complete   ", total_percent);
    gotoxy(BAR_COLUMN, TOTAL_BAR_ROW);
    cputs(bar_text);
}
