/* SETUP.EXE, the configuration and installation program ("Legend Install Program 1.0.0", Mindscape).
   Borland C++ 2.0, small model. The program was written as a general installer: only the configuration part
   can be reached in this version; the functions of the full installation are linked, but nobody calls them. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <dir.h>
#include <conio.h>

/* The program was delivered as a configuration program: four places were changed in the finished EXE file (run_configuration,
   configure_options_full, check_original_disk, write_config_file), so that the installation never runs. FULL_INSTALL 1 gives the
   code as it was compiled, as far as it is known (scripts/setup_code.py compares it). */
#ifndef FULL_INSTALL
#define FULL_INSTALL 0
#endif

#include <stdint.h>


/* ---- disks and drives */
#define DRIVE_COUNT 26                  /* drive letters A..Z */
#define DRIVE_NONE (-1)

#define VOLUME_LABEL_LENGTH 11
#define DOS_NAME_SIZE 13                /* NAME.EXT and 0 */
#define DIRECTORY_SIZE 256              /* buffers for a whole directory path; the others have MAXPATH */

/* source_media, dest_media, index of media_names */
#define MEDIA_360K 0                    /* 5.25" */
#define MEDIA_720K 1                    /* 3.5" */
#define MEDIA_1200K 2                   /* 5.25" HD */
#define MEDIA_1440K 3                   /* 3.5" HD */
#define MEDIA_HARD_DISK 4
#define MEDIA_CDROM 5                   /* only find_drive_by_media */
#define MEDIA_NONE (-1)

/* drive_class_table: low byte 1 = present; high byte: floppy type of int 13h/08h, or a mark of this program */
#define DRIVE_ABSENT 0
#define DRIVE_HARD_DISK 0x0001
#define DRIVE_FLOPPY_360K 0x0101
#define DRIVE_FLOPPY_1200K 0x0201
#define DRIVE_FLOPPY_720K 0x0301
#define DRIVE_FLOPPY_1440K 0x0401
#define DRIVE_FIXED_OTHER 0xfd01        /* no logical drive number */
#define DRIVE_CDROM 0xfe01              /* MSCDEX */
#define DRIVE_NETWORK 0xff01

/* first argument of prompt_insert_disk */
#define DISK_DISTRIBUTION 1
#define DISK_PLAY 2

/* ---- the machine */
#define CARD_MDA 0                      /* video_card, index of video_card_table */
#define CARD_HGA 1
#define CARD_CGA 2
#define CARD_EGA 3
#define CARD_VGA 4
#define CARD_TGA 5
#define CARD_UNKNOWN (-1)
#define CARD_COUNT 6

#define MACHINE_CLASS_OTHER 1           /* machine_class */
#define MACHINE_CLASS_TANDY 2           /* Tandy or Tandon without the graphics of the Tandy 1000 */
#define MACHINE_CLASS_TANDY_1000 3

/* hash_method: HASH= of LEGEND.CFG, how ROUTE= was computed */
#define HASH_AUTOMATIC 0                /* forced_hash_method: try 1, 2, 3 */
#define HASH_VIDEO_ROM 1
#define HASH_BIOS_AND_OPTION_ROMS 2
#define HASH_BIOS_ROM 3
#define HASH_UNSTABLE 4                 /* no method gave the same number twice */
#define HASH_FINGERPRINT 8              /* check number of hw_fingerprint, the only one in use */

/* ---- keys, interrupts */
#define BELL 7
#define LOW_BYTE 0xff
#define PERCENT_ALL 100
#define INT_VIDEO 0x10
#define INT_DISK 0x13
#define INT_KEYBOARD 0x16
#define INT_DOS 0x21
#define INT_MULTIPLEX 0x2f

#include "tables.h"

/* drives.c */
int16_t scan_dos_drives(void);
int16_t get_drive_count_45f4(void);
int16_t is_hard_drive(int16_t drive);
int16_t find_drive_by_media(int16_t media);
int16_t no_other_floppy_drive(void);
int16_t find_second_floppy_drive(void);
void install_all_archives(void);
int16_t check_dest_disk_label(int16_t disk_number);
int16_t product_changed(void);
int16_t test_drive_ready(int16_t drive);
void mute_bios_vectors(int16_t mute);
void log_to_drive(int16_t drive);
void expand_wildcard_name(char *out, char *source_pattern, char *dest_pattern, char *actual_name);
void flush_keyboard_buffer(void);
void prompt_insert_disk(int16_t kind, int16_t disk_number, char drive_letter, int16_t media);
int16_t file_exists_quiet(char *path);

/* setup.c */
struct video_id {                       /* result of detect_video_system */
    char adapter;                       /* ADAPTER_, 80h.. Hercules */
    char display;
};
#define ADAPTER_MDA 1
#define ADAPTER_CGA 2
#define ADAPTER_EGA 3
#define ADAPTER_MCGA 4
#define ADAPTER_VGA 5
#define FA_FILES 0x27                   /* all files, but no directories */
#define FA_ALL 0x37
#define TEXT_BUFFER_SIZE 1000           /* also the texts of the two confirmations */
#define MESSAGE_BUFFER_SIZE 500
extern char text_buffer[TEXT_BUFFER_SIZE], message_buffer[MESSAGE_BUFFER_SIZE];
/* romcode.c: encrypted routines */
#define ENC_VGA_ROM_SIZE 39
#define ENC_BIOS_ROM_SIZE 98
#define ENC_BIOS_ONLY_SIZE 33
extern char enc_vga_rom_checksum[ENC_VGA_ROM_SIZE], enc_bios_rom_checksum[ENC_BIOS_ROM_SIZE], enc_bios_only_checksum[ENC_BIOS_ONLY_SIZE];

int16_t classify_cpu_speed(void);
int16_t get_free_memory_kb(void);
void detect_video_adapter(void);
void detect_machine_and_tga(void);
void init_setup(int16_t argc, char **argv);
void configure_options_full(void);
void run_configuration(void);
void choose_source_media(void);
void choose_install_drives(void);
int16_t choose_video_card(void);
void choose_sound_card(void);
void choose_controller(void);
int16_t run_encrypted_checksum(char *code, int16_t size, int16_t write_back);
void select_route_by_rom(void);
void select_route_fingerprint(void);
int16_t check_original_disk(void);
void announce_needed_disks(void);
void choose_install_directory(void);
int16_t confirm_options_full(void);
int16_t confirm_options_brief(void);
void save_dest_dir(void);
void build_final_message(int16_t config_only);
void pascal exit_with_message(char *message);
int16_t make_directory_path(char *path, int16_t keep);
char *trim_spaces(char *text);
void interrupt null_int1_int3_handler(void);

#define PROTECTED_TRACK_CHECKED 0xff    /* protected_track_checked */
int16_t verify_protected_track(int16_t drive);  /* protect.c */

/* machine.c: result of identify_machine */
#define MACHINE_UNKNOWN 0               /* another model byte */
#define MACHINE_PC 1                    /* model byte FFh */
#define MACHINE_XT 2                    /* FEh */
#define MACHINE_PCJR 3                  /* FDh */
#define MACHINE_AT 4                    /* FCh */
#define MACHINE_TANDY_AT 5              /* FCh, "Tandy" in the ROM */
#define MACHINE_TANDY_OTHER 6           /* another model byte, "Tandy" in the ROM */
#define MACHINE_TANDON 7                /* FEh, "Tandon" in the ROM */
#define MACHINE_TANDY_1000 8            /* from here on: FFh and 21h at FC00:0 */
#define MACHINE_TANDY_1000_INT15 9      /* int 15h/7000h works */
#define MACHINE_TANDY_1000_F800 10      /* word 2121h at F800:0 */
#define MACHINE_TANDY_1000_010200 11    /* ROM text 01.02.00 */
#define MACHINE_TANDY_1400LT 12         /* FFh, no 21h, "1400 LT" in the ROM */
int16_t identify_machine(void);
uint16_t count_loops_per_tick(void);

uint16_t compute_route_fingerprint(void);
void detect_video_system(struct video_id *result);

/* config.c */
extern char config_file_name[];
void write_config_file(char *path, char *name);

int16_t write_run_batch(char *file_name);

/* expand.c */
char *pascal expand_text_variables(char *template, char *out);

/* explorer.c */
int16_t update_explorer_database(char drive, char *product, char *field2, char *field3, char *field4, char *field5, char *field6);

int16_t is_port_25d_absent(void);       /* port.c */

/* archive.c */
void pascal unpack_archive(char *name);

/* explode.c, implode.c: the PKWARE Data Compression Library 1.0 */
typedef uint16_t (far pascal *read_callback)(char far *buffer, uint16_t far *size);
typedef void (far pascal *write_callback)(char far *buffer, uint16_t far *size);
uint16_t far pascal explode(read_callback read_data, write_callback write_data, char far *workspace);
uint16_t far pascal implode(read_callback read_data, write_callback write_data, char far *workspace, uint16_t far *mode, uint16_t far *dictionary_size);

/* rules.c */
int16_t run_rule_action(struct file_rule *rule, int16_t rule_index);
void delete_rule_files(struct file_rule *rule);

/* label.c: drive 1 = A */
int16_t get_volume_label(int16_t drive, char *label);
int16_t create_volume_label(int16_t drive, char *label);
int16_t rename_volume_label(int16_t drive, char *old_label, char *new_label);

/* ---- the window library: progress.c, screen.c, dialog.c, window.c */
struct text_window {
    int16_t x1, y1, x2, y2;
    uint8_t border;                     /* bits of BORDER_: double lines */
    int16_t border_attr, text_attr;
    char *background;                   /* BACKGROUND_KEEP: open_window saves the screen, 0: not saved, else the saved screen */
    struct text_info old;               /* conio state before open_window */
};
#define BORDER_DOUBLE_LEFT 1
#define BORDER_DOUBLE_TOP 2
#define BORDER_DOUBLE_RIGHT 4
#define BORDER_DOUBLE_BOTTOM 8
#define BORDER_SINGLE 0
#define BORDER_DOUBLE 15
#define BACKGROUND_KEEP ((char *)-1)

struct color_scheme {                   /* text attributes */
    int16_t unused_0, unused_1, unused_2;
    int16_t screen_title;
    int16_t unused_4;
    int16_t exit_text, exit_border;     /* question of Alt-X */
    int16_t message;                    /* message_box and the final message */
    int16_t press_key_text, press_key_border;
    int16_t menu_text, menu_selected, menu_border, menu_title;
    int16_t input_border, input_text, input_field;
    int16_t progress_border, progress_text, progress_phase, progress_file, progress_bar;
    int16_t critical_error;
};
extern struct color_scheme color_schemes[2];
extern int16_t color_scheme;            /* 0 colour, 1 monochrome */
#define COLOR(field) (color_schemes[color_scheme].field)
#define ATTR(text, background) ((text) | (background) << 4)
#define ATTR_NORMAL ATTR(LIGHTGRAY, BLACK)
#define ATTR_PANEL ATTR(WHITE, BLUE)    /* text panel at the top and the background; also on monochrome screens */
#define SCREEN_COLUMNS 80
#define SCREEN_ROWS 25

/* progress.c */
#define PROGRESS_X1 15                  /* the window; the box of show_wait_box starts at the same place */
#define PROGRESS_Y1 11
#define PROGRESS_X2_OFFSET 50
#define PROGRESS_Y2 22
#define COPY_READING 0                  /* phase of show_copy_progress */
#define COPY_WRITING 1
#define COPY_SEARCHING 2
#define COPY_CLOSE 3
void pascal show_copy_progress(uint8_t phase, char *file_name, int16_t file_percent, int16_t total_percent);

/* screen.c */
#define TEXT_WIDTH 71                   /* set_text_box_width for the full width of the screen */
#define TEXT_BOX_WIDTH 38               /* the usual width */
#define SCREEN_CENTER_COLUMN 40
/* DOS functions (AX) */
#define DOS_SELECT_DRIVE 0x0e00
#define DOS_CURRENT_DRIVE 0x1900
#define DOS_READ 0x3f00
#define DOS_WRITE 0x4000
#define DOS_GET_ATTRIBUTES 0x4300
#define DOS_IS_REMOTE 0x4409
#define DOS_LOGICAL_DRIVE 0x440e        /* which letter does a drive with two letters have? */
#define DOS_SET_LOGICAL_DRIVE 0x440f
#define DOS_GET_PSP_SEGMENT 0x6200
#define ROW_CENTER (-1)                 /* row of draw_text_box, message_box, run_menu */
#define ROW_OF_WINDOW (-2)              /* only draw_text_box: the window has its place already */
#define ROW_CENTER_ONE_LINE (-3)        /* one line, however long */
extern int16_t critical_error_popup;    /* 1: critical_error_handler shows a message box, 0: it only sets critical_error_seen */
extern int16_t critical_error_seen;
extern int16_t force_mono;
extern int16_t video_mode;
int16_t critical_error_handler(int16_t error, int16_t ax, int16_t bp, int16_t si);
void show_cursor(void);
void hide_cursor(void);
void pascal set_text_box_width(int16_t width);
void pascal draw_text_box(struct text_window *window, char *text, int16_t row);
void pascal draw_box_border(struct text_window *window, uint8_t style);
void init_screen(void);
void pascal restore_screen(char *message);
void pascal show_screen_text(char *title, char *text);

/* dialog.c */
extern uint8_t exit_prompt_active;
int16_t ctrl_break_handler(void);
void pascal input_install_path(char *prompt, char *path, int16_t row);
void pascal show_file_error(char *name, char *message, int16_t fatal);
void pascal show_error(char *message, int16_t fatal);
int16_t pascal run_menu(char **strings, int16_t row, int16_t first);
char pascal get_key(char *allowed_keys);
void pascal show_copyright_or_press_key(int16_t year);
int16_t pascal message_box(char *text, int16_t row, char yes_no);
void pascal input_text_box(char *prompt, int16_t row, char *buffer, int16_t max_length);
void confirm_exit(void);
int16_t poll_exit_key(void);
void empty_stub_flush(void);

/* window.c */
int16_t pascal open_window(struct text_window *window);
void pascal close_window(struct text_window *window);
void draw_window_shadow(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
char *pascal wrap_next_line(char *text, int16_t width);
