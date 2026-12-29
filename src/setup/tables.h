/* variables and tables of SETUP.EXE that several modules use */

struct subdir {                         /* directories of the installed program */
    char *name;
    int16_t last_disk;                  /* highest play disk that holds files of it */
};

struct video_card {
    char *letter;
    char *config_name;                  /* VIDEO= */
    char *description;
};

struct file_rule {                      /* what happens with the files of an archive */
    char *source_pattern;               /* 0: end of the table */
    char *dest_pattern;                 /* "": same name */
    int16_t play_disk[5];               /* number of the play disk by dest_media, 0: not installed */
    int16_t reserved;
    int16_t product;
    int16_t archive;                    /* index of archive_names, -1: any */
    int16_t subdir;                     /* index of subdir_table */
    int16_t action;                     /* RULE_ */
};
#define RULE_COPY 0
#define RULE_WRITE_CONFIG 1             /* write LEGEND.CFG afterwards */
#define RULE_REJECT (-2)
#define RULE_APPEND (-1)                /* append to an existing file */

/* drives.c */
#define ENTRY_RULE_COUNT 80
extern int16_t disk_check_result, disk_check_copy, protected_track_checked;
extern int16_t source_drive, dest_drive, source_media, dest_media, second_floppy_drive;
extern int16_t video_card, video_display, machine_class, free_memory_kb;
extern char is_fast_cpu;
extern int16_t route_code, hash_method;
extern char sound_card;
extern int16_t controller;
extern char base_dir[MAXPATH], install_path[MAXPATH];
extern int32_t bytes_written;
extern int16_t forced_hash_method, old_video_card, startup_drive;
extern uint16_t drive_class_table[DRIVE_COUNT];
extern int16_t current_dest_disk_number, source_disk_number, entry_rule[ENTRY_RULE_COUNT];
extern uint16_t route_fingerprint;

/* texts.c */
#define LAST_DISK_NONE 99               /* subdir.last_disk: higher than any play disk, so that it never changes */
#define PRODUCT_ROWS 2                  /* in the tables of the play disk labels; this version uses one */
#define PLAY_LABELS_360K 10             /* labels in a row */
#define PLAY_LABELS 5
extern char program_title[];
extern char version_text[];
extern char text_alt_x[];
extern char text_exit_question[];
extern char long_name[];
extern char short_name[];
extern char disk1_marker_name[];
extern char disk_marker_name[];
extern char *product_dirs[2];
extern char dest_dir[MAXPATH];
extern struct subdir subdir_table[4];
extern int16_t unused_disk_counts[3];
extern int16_t play_disk_count_720k[6];
extern int16_t play_disk_count_360k[6];
extern int16_t play_disk_count_1440k[6];
extern int16_t play_disk_count_1200k[6];
extern char *source_labels_720k[3];
extern char *source_labels_360k[5];
extern int16_t play_labels_per_product_360k;
extern char *play_labels_360k[PRODUCT_ROWS * PLAY_LABELS_360K];
extern int16_t play_labels_per_product_720k;
extern char *play_labels_720k[PRODUCT_ROWS * PLAY_LABELS];
extern int16_t play_labels_per_product_1200k;
extern char *play_labels_1200k[PRODUCT_ROWS * PLAY_LABELS];
extern int16_t play_labels_per_product_1440k;
extern char *play_labels_1440k[PRODUCT_ROWS * PLAY_LABELS];
extern char *disk_label_prefixes[2];
extern char *product_names[2];
extern char *product_commands[2];
extern int16_t first_source_disk_720k[6];
extern int16_t first_source_disk_360k[6];
extern int16_t first_source_disk_1200k[6];
extern int16_t last_source_disk_720k[6];
extern int16_t last_source_disk_360k[6];
extern int16_t last_source_disk_1200k[6];
extern int16_t install_size_kb[2][6];
extern int16_t product_count;
extern int16_t product_index;
extern int16_t progress_for_all_products;
extern int16_t current_archive_index;
extern int16_t video_memory_needs[2][8];
extern struct video_card video_card_table[6];
extern char *media_names[5];
extern char *final_message;
extern char text_config_updated[];
extern int16_t automagic_mode;
extern char *archive_names[6];
extern struct file_rule file_rules[6];
extern char title_welcome[];
extern char text_welcome[];
extern char text_install_type[];
extern char text_config_missing[];
extern char text_config_missing_exit[];
extern char text_config_tailored[];
extern char title_source_disks[];
extern char text_source_disks[];
extern char title_hard_disk_dir[];
extern char text_hard_disk_dir[];
extern char title_destination_disks[];
extern char text_destination_disks[];
extern char *menu_source_media[];
extern char *menu_dest_media[];
extern char *howto_run_messages[2];
extern char text_about_copies[];
extern char text_automagic_done[];
extern char title_source_drive[];
extern char text_source_drive[];
extern char title_destination_drive[];
extern char text_destination_drive[];
extern char title_confirm[];
extern char text_confirm[];
extern char title_copying[];
extern char text_copying[];
extern char text_invalid_drive[];
extern char text_not_hard_disk[];
extern char title_rearranging[];
extern char text_rearranging[];
extern char text_default_dir_question[];
extern char text_enter_directory[];
extern char text_directory_not_found[];
extern char text_close_error[];
extern char text_no_memory[];
extern char *menu_drives[];
extern char text_single_360k[];
extern char text_two_360k[];
extern char text_use_larger_drive[];
extern char text_disk_full[];
extern char text_directory_exists[];
extern char text_delete_question[];
extern char text_directory_failed[];
extern char text_invalid_characters[];
extern char text_create_disks[];
extern char text_no_graphics_question[];
extern char title_uh_oh[];
extern char text_no_graphics[];
extern char title_video_card[];
extern char text_video_card[];
extern char text_video_detected[];
extern char text_video_unknown[];
extern char text_video_too_high[];
extern char *menu_video[];
extern char text_video_speed[];
extern char *menu_graphics_type[];
extern char *menu_modify_full[];
extern char *menu_modify_brief[];
extern char text_not_completed[];
extern char text_insert_original[];
extern char text_disk_check_failed[];
extern char text_no_video_memory[];
extern char text_no_memory_to_run[];
extern char title_sound[];
extern char text_sound[];
extern char *menu_sound[];
extern char *sound_cfg_names[];
extern char *menu_sound_short[];
extern char title_controller[];
extern char text_controller[];
extern char *menu_controller[];
extern char *menu_install_type[];
