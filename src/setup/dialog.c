/* Window library: messages, menus, keyboard, input of a path */
#include "setup.h"
#include <ctype.h>

#define KEYBOARD_FLAGS 0x417            /* BIOS variables */
#define TICK_COUNT 0x46c
#define BENCHMARK_LOOPS 0x20000L
#define WAIT_TEXT ATTR(BLACK, CYAN)
#define KEY_ENTER '\r'
#define KEY_BACKSPACE '\b'
#define KEY_REJECTED 0x7f
#define XKEY_ALT_X 0x2d                 /* second code of the special keys */
#define XKEY_HOME 0x47
#define XKEY_UP 0x48
#define XKEY_LEFT 0x4b
#define XKEY_RIGHT 0x4d
#define XKEY_END 0x4f
#define XKEY_DOWN 0x50
#define NUM_LOCK 0x20
#define MENU_SPACER '>'                 /* first letter of a menu text: an empty line in front of the entry */
#define MENU_ITEMS 25
#define MENU_MIN_WIDTH 30
#define PATH_INPUT_MAX 60
#define WAIT_BOX_COLUMNS (PROGRESS_X2_OFFSET + 1)
#define WAIT_BOX_Y2 19
#define TICKS_CLASS_1 50                /* benchmark_cpu_class: more clock ticks than this for BENCHMARK_LOOPS */
#define TICKS_CLASS_2 30
#define TICKS_CLASS_3 19
#define TICKS_CLASS_4 13
#define TICKS_CLASS_5 8
#define ERROR_TEXT_SIZE 140
#define MENU_CENTER_ROW 12
#define COPYRIGHT_TEXT_SIZE 56
#define PRESS_KEY_X1 51                 /* window "Please press a key..." */
#define PRESS_KEY_Y1 20
#define COPYRIGHT_X1 26                 /* the larger one with the copyright line */
#define COPYRIGHT_Y1 19
#define PRESS_KEY_X2 75                 /* of both */
#define PRESS_KEY_Y2 22

/* Not used */
int16_t pascal count_menu_items(char **items)
{
    int16_t count;

    for (count = 0; *items != 0; count++) items++;
    return count;
}

/* Not used */
int16_t pascal max_menu_item_length(char **items)
{
    int16_t length;
    int16_t max = 0;

    for (; *items != 0; items++)
        if ((length = strlen(*items)) > max) max = length;
    return max;
}

/* Not used */
void num_lock_off(void)
{
    uint8_t far *keyboard_flags = MK_FP(0, KEYBOARD_FLAGS);

    *keyboard_flags &= ~NUM_LOCK;
}

char *pascal uppercase_string(char *text)
{
    char *p;

    for (p = text; (*p = toupper(*p)) != 0; p++);
    return text;
}

/* For ctrlbrk(): 1 = go on */
int16_t ctrl_break_handler(void)
{
    return 1;
}

/* Not used */
int16_t pascal file_exists(char *path)
{
    return access(path, 0) == 0 ? 1 : 0;
}

#define BIOS_TICKS (*(uint32_t far *)MK_FP(0, TICK_COUNT))

/* Not used: 1 (slow) .. 6 */
int16_t benchmark_cpu_class(void)
{
    uint32_t elapsed, start, end;
    int32_t counter;

    start = BIOS_TICKS;
    for (counter = 0; counter < BENCHMARK_LOOPS; counter++);
    end = BIOS_TICKS;
    elapsed = end - start;
    if (elapsed > TICKS_CLASS_1) return 1;
    if (elapsed > TICKS_CLASS_2) return 2;
    if (elapsed > TICKS_CLASS_3) return 3;
    if (elapsed > TICKS_CLASS_4) return 4;
    if (elapsed > TICKS_CLASS_5) return 5;
    return 6;
}

/* Asks for a directory on a hard disk until it is acceptable; path gets the full path without \ at the end */
void pascal input_install_path(char *prompt, char *path, int16_t row)
{
    int16_t input_ok;
    char input[PATH_INPUT_MAX + 2];
    int16_t i;

    do {
        input_ok = 1;
        input_text_box(prompt, row, input, PATH_INPUT_MAX);
        for (i = strlen(input); i != 0; i--)            /* original bug: starts with the 0 at the end, so it stops at once */
            if (input[i] != ' ' && input[i] != '\t') break;
        if (input[i] != '\\') i++;
        input[i] = 0;
        for (i = 0; input[i] == ' ' || input[i] == '\t'; i++);
        uppercase_string(&input[i]);
        if (!is_hard_drive(input[0] - 'A')) {
            message_box(text_invalid_drive, ROW_CENTER, 0);
            input_ok = 0;
        } else if (strpbrk(&input[2], " !@#$%`~^&*()-+=[{}]:;<,>?/|'\"") != 0) {
            message_box(text_invalid_characters, ROW_CENTER, 0);
            input_ok = 0;
        } else {
            path[0] = input[i++];
            path[1] = input[i++];
            path[2] = 0;
            if (input[i] != '\\') {                     /* relative to the current directory of the drive */
                path[2] = '\\';
                if (getcurdir(path[0] - '@', path + 3) != 0) {
                    message_box(text_directory_not_found, ROW_CENTER, 0);
                    input_ok = 0;
                    continue;
                }
                if (strchr(path, 0)[-1] != '\\') strcat(path, "\\");
            }
            strcat(path, &input[i]);
            if (path[strlen(path) - 1] == '\\') path[strlen(path) - 1] = 0;
        }
    } while (!input_ok);
}

/* fatal: the program ends */
void pascal show_file_error(char *file_name, char *message, int16_t fatal)
{
    char text[ERROR_TEXT_SIZE];

    sprintf(text, "File error: %s %s", file_name, message);
    if (fatal) strcat(text, "\nExiting...");
    message_box(text, ROW_CENTER, 0);
    if (fatal) exit_with_message(text);
}

/* Not used */
void pascal show_error(char *message, int16_t fatal)
{
    char text[ERROR_TEXT_SIZE];

    sprintf(text, "%s", message);
    if (fatal) strcat(text, "\nExiting...");
    message_box(text, ROW_CENTER, 0);
    if (fatal) exit_with_message(text);
}

/* Bytes that files take on a disk, with their directory entries; -1: no such drive. Not used */
int32_t pascal get_files_disk_usage(char *pattern, char drive)
{
    int32_t clusters;
    int32_t cluster_bytes;
    struct dfree disk_free;
    char find_status;
    struct ffblk found;
    uint16_t files;

    getdfree(drive + 1, &disk_free);
    if (disk_free.df_sclus == -1) return -1;
    cluster_bytes = disk_free.df_sclus * disk_free.df_bsec;
    find_status = findfirst(pattern, &found, FA_FILES);
    files = 0;
    clusters = 0;
    while (find_status != -1) {
        clusters += found.ff_fsize / cluster_bytes + 1;
        files++;
        find_status = findnext(&found);
    }
    clusters += ((int32_t)files << 5) / cluster_bytes + 5;
    clusters *= cluster_bytes;
    return clusters;
}

static char **open_menu;
static int16_t menu_item_index[MENU_ITEMS]; /* number of the text for each visible line */
static int16_t menu_item_row[MENU_ITEMS];
static int16_t menu_width;
static int16_t menu_item_count;         /* visible lines with the title */

int16_t pascal menu_select_loop(int16_t item);

/* Shows a menu: items[0] is the title, a null pointer ends the list, "" is a hidden choice, > at the start of a text puts an empty
   line in front of it. Returns the number of the chosen text. default_item: preselected; 0 or a number behind the end: the first */
int16_t pascal run_menu(char **items, int16_t row, int16_t default_item)
{
    int16_t item_width, item_length;
    int16_t unused;
    int16_t spacer_count;
    struct text_window menu_window;
    int16_t i;

    spacer_count = 0;
    i = unused = item_width = menu_item_count = 0;
    for (; items[i] != 0; i++) {
        item_length = strlen(items[i]);
        if (*items[i] == MENU_SPACER && i != 0) spacer_count++;
        if (item_length != 0) {
            menu_item_index[menu_item_count] = i;
            menu_item_row[menu_item_count] = menu_item_count + spacer_count;
            menu_item_count++;
        }
        item_width = item_width > item_length ? item_width : item_length;
    }
    menu_width = item_width = item_width > MENU_MIN_WIDTH ? item_width : MENU_MIN_WIDTH;
    item_width += 6;
    if (default_item >= i) default_item = 0;
    open_menu = items;
    menu_window.x1 = SCREEN_CENTER_COLUMN - item_width / 2;
    menu_window.x2 = menu_window.x1 + item_width - 1;
    menu_window.y1 = row == ROW_CENTER ? MENU_CENTER_ROW - menu_item_count / 2 : row;
    menu_window.y2 = menu_window.y1 + menu_item_count + spacer_count + 2;
    menu_window.border = BORDER_SINGLE;
    menu_window.border_attr = COLOR(menu_border);
    menu_window.text_attr = COLOR(menu_text);
    menu_window.background = BACKGROUND_KEEP;
    textattr(COLOR(menu_text));
    open_window(&menu_window);
    textattr(COLOR(menu_title));
    gotoxy((item_width - strlen(items[0])) / 2 + 1, 1);
    cputs(items[0]);
    {
        static char help[] = " \030,\031 move bar, Enter selects ";

        gotoxy((item_width - strlen(help)) / 2 + 1, menu_item_count + spacer_count + 3);
        cputs(help);
    }
    textattr(COLOR(menu_text));
    for (i = 1; i < menu_item_count; i++) {
        gotoxy(4, menu_item_row[i] + 2);
        if (*items[menu_item_index[i]] == MENU_SPACER) cputs(items[menu_item_index[i]] + 1);
        else cputs(items[menu_item_index[i]]);
    }
    if (default_item != 0 && *items[default_item] != 0) {
        for (i = 1; menu_item_index[i] != default_item; i++);
        default_item = i;
    } else default_item = 1;
    i = menu_select_loop(default_item);
    close_window(&menu_window);
    return i;
}

static uint8_t menu_highlight_on = 1;

/* Draws a line of the menu, by turns highlighted and normal */
void pascal toggle_menu_item(int16_t item)
{
    gotoxy(3, menu_item_row[item] + 2);
    textattr(menu_highlight_on ? COLOR(menu_selected) : COLOR(menu_text));
    if (*open_menu[menu_item_index[item]] == MENU_SPACER) cprintf(" %-*s ", menu_width, open_menu[menu_item_index[item]] + 1);
    else cprintf(" %-*s ", menu_width, open_menu[menu_item_index[item]]);
    menu_highlight_on = !menu_highlight_on;
}

int16_t pascal menu_select_loop(int16_t start_item)
{
    uint8_t done = 0;
    int16_t item = start_item;
    int16_t drawn = 0;

    empty_stub_flush();
    while (!done) {
        if (drawn != item) toggle_menu_item(drawn = item);
        switch (get_key(0)) {
        case 0:
            switch (get_key(0)) {
            case XKEY_UP:
            case XKEY_LEFT:
                if (--item == 0) item = menu_item_count - 1;
                break;
            case XKEY_DOWN:
            case XKEY_RIGHT:
                if (++item >= menu_item_count) item = 1;
                break;
            case XKEY_HOME:
                item = 1;
                break;
            case XKEY_END:
                item = menu_item_count - 1;
                break;
            }
            break;
        case KEY_ENTER:
            done = 1;
            break;
        case ' ':
            if (++item >= menu_item_count) item = 1;
            break;
        }
        if (drawn != item || done) toggle_menu_item(drawn);
    }
    return menu_item_index[item];
}

uint8_t exit_prompt_active = 0;         /* the question of Alt-X is open */

/* Waits for a key; capital letter, 0 for special keys (the next call gives the second code). allowed_keys: waits for one of them,
   0: any key. Alt-X asks whether the program shall end */
char pascal get_key(char *allowed_keys)
{
    char key;

    do {
        if ((key = toupper(getch())) == 0 && !exit_prompt_active) {
            if ((key = getch()) == XKEY_ALT_X) {
                exit_prompt_active = 1;
                confirm_exit();
                exit_prompt_active = 0;
            }
            ungetch(key);
            key = 0;
        }
        if (key == 0 && allowed_keys != 0) {
            key = KEY_REJECTED;
            getch();
        }
    } while (key == KEY_REJECTED || (allowed_keys != 0 && strchr(allowed_keys, key) == 0));
    return key;
}

/* year 0: "Please press a key...", else the copyright line of the start */
void pascal show_copyright_or_press_key(int16_t year)
{
    struct text_window key_window;
    char copyright_text[COPYRIGHT_TEXT_SIZE];

    key_window.x1 = year ? COPYRIGHT_X1 : PRESS_KEY_X1;
    key_window.y1 = year ? COPYRIGHT_Y1 : PRESS_KEY_Y1;
    key_window.x2 = PRESS_KEY_X2;
    key_window.y2 = PRESS_KEY_Y2;
    key_window.border = BORDER_SINGLE;
    key_window.border_attr = COLOR(press_key_border);
    key_window.text_attr = COLOR(press_key_text);
    key_window.background = BACKGROUND_KEEP;
    if (year) {
        open_window(&key_window);
        textattr(key_window.text_attr);
        sprintf(copyright_text, "Copyright (C) %d The Software Toolworks Inc.", year);
        gotoxy(3, 2);
        cputs(copyright_text);
        gotoxy(3, 3);
        cputs("            Press a key to begin...");
        get_key(0);
        close_window(&key_window);
    } else {
        draw_text_box(&key_window, "Please press a key...", ROW_OF_WINDOW);
        get_key(0);
        close_window(&key_window);
    }
    return;
}

/* yes_no: waits for Y or N; 1 = Y. Else any key (the result has no meaning then) */
int16_t pascal message_box(char *text, int16_t row, char yes_no)
{
    int16_t answer;
    struct text_window box_window;

    box_window.border = BORDER_SINGLE;
    box_window.border_attr = exit_prompt_active ? COLOR(exit_border) : COLOR(message);
    box_window.text_attr = exit_prompt_active ? COLOR(exit_text) : COLOR(message);
    box_window.background = BACKGROUND_KEEP;
    draw_text_box(&box_window, text, row);
    empty_stub_flush();
    if (yes_no) answer = get_key("YN") == 'Y' ? 1 : 0;
    else show_copyright_or_press_key(0);
    close_window(&box_window);
    return answer;
}

void pascal input_text_box(char *prompt, int16_t row, char *buffer, int16_t max_length)
{
    char key;
    int16_t cursor_x, cursor_y;
    struct text_window input_window;
    int16_t length;

    input_window.border = BORDER_SINGLE;
    input_window.border_attr = COLOR(input_border);
    input_window.text_attr = COLOR(input_text);
    input_window.background = BACKGROUND_KEEP;
    if (max_length > TEXT_BOX_WIDTH) set_text_box_width(max_length);
    draw_text_box(&input_window, prompt, row);
    set_text_box_width(0);
    textattr(COLOR(input_field));
    show_cursor();
    length = 0;
    cursor_x = wherex();
    cursor_y = wherey();
    empty_stub_flush();
    while ((key = get_key(0)) != KEY_ENTER)
        switch (key) {
        case KEY_BACKSPACE:
            if (length > 0) {
                gotoxy(--cursor_x, cursor_y);
                putch(' ');
                gotoxy(cursor_x, cursor_y);
                buffer--;
                length--;
            }
            break;
        case 0:                                         /* special key */
            getch();
            break;
        default:
            if (length < max_length) {
                putch(key);
                *buffer++ = key;
                length++;
                cursor_x++;
            }
        }
    hide_cursor();
    *buffer = 0;
    close_window(&input_window);
}

static struct text_window wait_window;

/* open 0: closes the box. Not used */
void show_wait_box(char *message, int16_t open)
{
    char wait_text[] = "Please Wait!";

    if (open) {
        wait_window.x1 = PROGRESS_X1;
        wait_window.y1 = PROGRESS_Y1;
        wait_window.x2 = wait_window.x1 + PROGRESS_X2_OFFSET;
        wait_window.y2 = WAIT_BOX_Y2;
        wait_window.border = BORDER_DOUBLE;
        wait_window.border_attr = COLOR(progress_border);
        wait_window.text_attr = COLOR(progress_text);
        wait_window.background = BACKGROUND_KEEP;
        open_window(&wait_window);
        textattr(WAIT_TEXT);
        gotoxy((WAIT_BOX_COLUMNS - strlen(message)) / 2, 4);
        cputs(message);
        textattr(WAIT_TEXT | BLINK);
        gotoxy((WAIT_BOX_COLUMNS - strlen(wait_text)) / 2, 6);
        cputs(wait_text);
    } else close_window(&wait_window);
}

/* Alt-X */
void confirm_exit(void)
{
    if (message_box(text_exit_question, ROW_CENTER_ONE_LINE, 1)) {
        restore_screen(0);
        exit(1);
    }
}

/* Alt-X while files are copied; other keys are thrown away */
int16_t poll_exit_key(void)
{
    char key;

    if (kbhit()) {
        if ((key = getch()) == 0 && !exit_prompt_active) {
            if ((key = getch()) == XKEY_ALT_X) {
                exit_prompt_active = 1;
                confirm_exit();
                exit_prompt_active = 0;
                return 0;
            }
        }
        return 0;
    }
    return 0;
}

void empty_stub_flush(void)
{
}
