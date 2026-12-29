/* Main program: start, menus and dialogs of the configuration and of the full installation, check numbers of the ROMs, directories,
   copying of single files. */
#include "setup.h"
#include <ctype.h>
#include <errno.h>
#include <io.h>
#include <fcntl.h>
#include <sys\stat.h>
#include <alloc.h>

#define ROM_ROUTINE_AREA 1000           /* bytes of the interrupt vectors that make room for an encrypted routine */
#define INT_MEMORY_SIZE 0x12
#define COPYRIGHT_YEAR 1992
#define TGA_MEMORY_KB 512               /* more: the Tandy graphics can be used */
#define ADAPTER_HERCULES 0x80
#define ADAPTER_NUMBER 0x7f
#define LEFTOVER_CHECK_RESULT 0x1501    /* what the changed program leaves in disk_check_result */
#define FINAL_MESSAGE_SIZE 950
#define DIRECTORY_DEPTH 35
#define COPY_BLOCK_MAX 0x8000L
#define APPEND_BLOCK 10000
#define UNUSED_OPTION_START 0x100       /* its meaning is not known */
#define CPU_LOOPS_CLASS_1 6000          /* classify_cpu_speed: below these numbers of loops in a clock tick */
#define CPU_LOOPS_CLASS_2 7000
#define CPU_LOOPS_CLASS_3 8000
#define CPU_LOOPS_CLASS_4 10000
#define CPU_LOOPS_CLASS_5 14000
#define DISK_WARNING_SIZE 200
#define DIRECTORY_QUESTION_WIDTH 60
#define LIST_NAME_LENGTH 14             /* longer names in the list of find_dir_with_files are cut */
#define NO_DEFAULT_ENTRY 15             /* run_menu: behind the end of the menu */
/* rows of the windows, below the text panel */
#define ROW_MENU 12
#define ROW_SOURCE_MENU 13
#define ROW_DRIVE_MENU 14
#define ROW_FLOPPY_MESSAGE 11
#define ROW_LARGER_DRIVE 10
#define ROW_VIDEO_QUESTION 13
#define ROW_VIDEO_UNKNOWN 9
#define ROW_VIDEO_TOO_HIGH 11
#define ROW_VIDEO_MEMORY 12
#define ROW_NEEDED_DISKS 8
#define ROW_ENTER_DIRECTORY 16
#define ROW_NOT_HARD_DISK 13
#define ROW_CONFIRM 12
#define ROW_CONFIRM_BRIEF 9
#define ROW_UPDATED 14

int16_t unused_option = UNUSED_OPTION_START;
int16_t detected_video_card = CARD_UNKNOWN; /* the first detected card, the best one that can be chosen */

extern struct video_id video_id_result[2];              /* shared.asm */
extern uint16_t vga_rom_checksum[3], bios_rom_checksum[3];  /* the samples of the two routines */

/* 0f2c */
void main(int16_t argc, char **argv)
{
    init_setup(argc, argv);
    setvect(3, null_int1_int3_handler);
    setvect(1, null_int1_int3_handler);
    run_configuration();
    exit_with_message(final_message);
}

/* 0f6b: 1 slowest (PC) .. 6 */
int16_t classify_cpu_speed(void)
{
    uint16_t loops;

    loops = count_loops_per_tick();
    if (loops < CPU_LOOPS_CLASS_1) return 1;
    if (loops < CPU_LOOPS_CLASS_2) return 2;
    if (loops < CPU_LOOPS_CLASS_3) return 3;
    if (loops < CPU_LOOPS_CLASS_4) return 4;
    if (loops < CPU_LOOPS_CLASS_5) return 5;
    return 6;
}

/* 0fb1: memory from the PSP to the end of the DOS memory. (INT 12h is called, but its result is not used) */
int16_t get_free_memory_kb(void)
{
    uint16_t memory_end;
    union REGS regs;
    uint16_t psp, kb;

    kb = 0;
    if (_osmajor >= 3) {
        regs.x.ax = DOS_GET_PSP_SEGMENT;             /* get PSP */
        int86(INT_DOS, &regs, &regs);
        psp = regs.x.bx;
    } else psp = _psp;
    memory_end = *(uint16_t far *)MK_FP(psp, 2);
    int86(INT_MEMORY_SIZE, &regs, &regs);
    kb = (memory_end - psp) >> 6;
    return kb;
}

/* 1008 */
void detect_video_adapter(void)
{
    detect_video_system(video_id_result);
    setvect(3, null_int1_int3_handler);
    setvect(1, null_int1_int3_handler);
    if (video_id_result[0].adapter & ADAPTER_HERCULES) {
        if ((video_id_result[0].adapter & ADAPTER_NUMBER) == 2) video_card = CARD_CGA;    /* Hercules InColor, a bug */
        else video_card = CARD_HGA;
    } else switch (video_id_result[0].adapter) {
    case ADAPTER_MDA: video_card = CARD_MDA; break;
    case ADAPTER_CGA:
    case ADAPTER_MCGA: video_card = CARD_CGA; break;
    case ADAPTER_EGA: video_card = CARD_EGA; break;
    case ADAPTER_VGA: video_card = CARD_VGA; break;
    }
    video_display = video_id_result[0].display - 1;
}

/* 10a0: a CGA in a machine with the model byte FFh and more than 512 KB is taken for a Tandy */
void detect_machine_and_tga(void)
{
    int16_t machine;

    machine = identify_machine();
    if (machine >= MACHINE_TANDY_1000) machine = MACHINE_CLASS_TANDY_1000;
    else if (machine >= MACHINE_TANDY_AT) machine = MACHINE_CLASS_TANDY;
    else machine = MACHINE_CLASS_OTHER;
    machine_class = machine;
    if (machine_class == MACHINE_CLASS_TANDY_1000 && video_card == CARD_CGA && free_memory_kb > TGA_MEMORY_KB) video_card = CARD_TGA;
}

/* 10e3 */
void init_setup(int16_t argc, char **argv)
{
    automagic_mode = 0;
    bytes_written = 0;
    free_memory_kb = get_free_memory_kb();
    source_drive = argv[0][0] - 'A';
    if (getdisk() != source_drive) setdisk(source_drive);
    if (argc > 1) force_mono = stricmp(argv[1], "-mono") == 0 ? 1 : 0;
    startup_drive = argv[0][1] == ':' ? toupper(argv[0][0]) - 'A' : getdisk();
    init_screen();
    detect_video_adapter();
    detect_machine_and_tga();
}

/* 116a: the questions, until everything is chosen and confirmed */
void configure_options_full(void)
{
    char route_ok, video_ok, product_ok, item_6_ok, drives_ok, controller_ok, sound_ok, item_7_ok;

    route_ok = 0;
    video_ok = 0;
    product_ok = 1;
    item_6_ok = 1;
    drives_ok = 0;
    controller_ok = 0;
    sound_ok = 0;
    item_7_ok = 1;
    while (!video_ok || !product_ok || !drives_ok || !controller_ok || !sound_ok || !route_ok || !item_6_ok || !item_7_ok) {
        if (!video_ok) while (choose_video_card() == -1);
#if FULL_INSTALL
        if (!drives_ok) choose_install_drives();
#else
        drives_ok = 1;
#endif
        if (!sound_ok) choose_sound_card();
        if (!controller_ok) choose_controller();
        if (!route_ok) {
            vga_rom_checksum[1] = run_encrypted_checksum(enc_vga_rom_checksum, ENC_VGA_ROM_SIZE, 0);
            bios_rom_checksum[1] = run_encrypted_checksum(enc_bios_rom_checksum, ENC_BIOS_ROM_SIZE, 0);
        }
        if (!route_ok) select_route_by_rom();
        if (!route_ok) select_route_fingerprint();
        route_ok = product_ok = video_ok = drives_ok = controller_ok = sound_ok = item_6_ok = item_7_ok = 1;
        show_screen_text(title_confirm, text_confirm);
        if (!confirm_options_full()) {
            switch (run_menu(menu_modify_full, ROW_CENTER, 0)) {
            case 1: product_ok = 0; break;
            case 2: drives_ok = 0; break;
            case 3: video_ok = 0; break;
            case 4: sound_ok = 0; break;
            case 5: controller_ok = 0; break;
            case 6: item_6_ok = 0; break;       /* hidden entries */
            case 7: item_7_ok = 0; break;
            default:
                product_ok = 1;
                video_ok = 0;
                drives_ok = 0;
                controller_ok = 0;
                sound_ok = 0;
                item_6_ok = 1;
                item_7_ok = 1;
            }
        }
    }
}

/* 12ff: the same without disks. Not called */
void configure_options_brief(void)
{
    char route_ok, video_ok, item_4_ok, controller_ok, sound_ok, item_5_ok;

    route_ok = 0;
    video_ok = 0;
    item_4_ok = 1;
    controller_ok = 0;
    sound_ok = 0;
    item_5_ok = 1;
    while (!video_ok || !controller_ok || !sound_ok || !route_ok || !item_4_ok || !item_5_ok) {
        if (!video_ok) while (choose_video_card() == -1);
        if (!sound_ok) choose_sound_card();
        if (!controller_ok) choose_controller();
        if (!route_ok) {
            vga_rom_checksum[1] = run_encrypted_checksum(enc_vga_rom_checksum, ENC_VGA_ROM_SIZE, 0);
            bios_rom_checksum[1] = run_encrypted_checksum(enc_bios_rom_checksum, ENC_BIOS_ROM_SIZE, 0);
        }
        if (!route_ok) select_route_by_rom();
        if (!route_ok) select_route_fingerprint();
        route_ok = video_ok = controller_ok = sound_ok = item_4_ok = item_5_ok = 1;
        show_screen_text(title_confirm, text_confirm);
        if (!confirm_options_brief()) {
            switch (run_menu(menu_modify_brief, ROW_CENTER, 0)) {
            case 1: video_ok = 0; break;
            case 2: sound_ok = 0; break;
            case 3: controller_ok = 0; break;
            case 4: item_4_ok = 0; break;
            case 5: item_5_ok = 0; break;
            default:
                video_ok = 0;
                controller_ok = 0;
                sound_ok = 0;
                item_4_ok = 1;
                item_5_ok = 1;
            }
        }
    }
}

/* 144d: not called */
int16_t has_free_disk_space(uint32_t bytes_needed)
{
    struct dfree space;

    getdfree(dest_drive + 1, &space);
    if ((uint32_t)space.df_avail*space.df_bsec*space.df_sclus < bytes_needed) return 0;
    return 1;
}

/* 1493 */
void run_configuration(void)
{
    int16_t config_only;

    config_only = 0;
    show_screen_text(title_welcome, text_welcome);
    is_fast_cpu = classify_cpu_speed() >= 4;
    scan_dos_drives();
    show_copyright_or_press_key(COPYRIGHT_YEAR);
    setvect(3, null_int1_int3_handler);
    setvect(1, null_int1_int3_handler);
#if FULL_INSTALL
    while (!check_original_disk()) message_box(text_insert_original, ROW_CENTER, 0);
#else
    check_original_disk();
    disk_check_result = LEFTOVER_CHECK_RESULT;         /* the changed code sets AL = 1; AH is left from an address */
#endif
    vga_rom_checksum[0] = run_encrypted_checksum(enc_vga_rom_checksum, ENC_VGA_ROM_SIZE, 0);
    bios_rom_checksum[0] = run_encrypted_checksum(enc_bios_rom_checksum, ENC_BIOS_ROM_SIZE, 0);
    route_fingerprint = compute_route_fingerprint();
    configure_options_full();
    if (!FULL_INSTALL) write_config_file(install_path, config_file_name);       /* install_path is empty: current directory */
    else {                                              /* file_rules writes the file */
        show_screen_text(title_copying, text_copying);
        if (dest_media == MEDIA_HARD_DISK) sprintf(base_dir, "%s%s\\", install_path + 2, "");
        else strcpy(base_dir, "\\");
        progress_for_all_products = 0;
        install_all_archives();
        mkdir(install_path);
        save_dest_dir();
        chdir(install_path);
    }
    build_final_message(FULL_INSTALL ? config_only : 1);
}

/* 15a9: type of the distribution disks: from a file on disk 1, else the user is asked */
void choose_source_media(void)
{
    FILE *f;

    disk1_marker_name[0] = source_drive + 'A';
    if ((f = fopen(disk1_marker_name, "rb")) != 0) {
        source_media = fgetc(f) - '0';
        fclose(f);
    } else if (f == 0 || source_media > MEDIA_720K || source_media < MEDIA_360K) {
        if (automagic_mode == 0) {
            show_screen_text(title_source_disks, text_source_disks);
            switch (run_menu(menu_source_media, ROW_SOURCE_MENU, 0)) {
            case 1: source_media = MEDIA_360K; break;
            case 2: source_media = MEDIA_720K; break;
            case 3: source_media = MEDIA_1200K; break;
            case 4: source_media = MEDIA_1440K; break;
            case 5: source_media = MEDIA_360K; break;
            default: source_media = MEDIA_720K;
            }
        }
    }
}

/* 1653: destination medium, drives, directory. Not called in the program as delivered */
void choose_install_drives(void)
{
    disk_check_copy = disk_check_result;
again:
    show_screen_text(title_destination_disks, text_destination_disks);
    switch (run_menu(menu_dest_media, ROW_MENU, 0)) {
    case 1: dest_media = MEDIA_360K; break;     /* hidden */
    case 2: dest_media = MEDIA_1200K; break;
    case 3: dest_media = MEDIA_720K; break;
    case 4: dest_media = MEDIA_1440K; break;
    case 5: dest_media = MEDIA_HARD_DISK; break;
    }
    if (dest_media == MEDIA_360K) {
        if (no_other_floppy_drive()) {
            message_box(text_single_360k, ROW_FLOPPY_MESSAGE, 0);
            goto again;
        }
        dest_drive = find_drive_by_media(MEDIA_360K);
        if ((second_floppy_drive = find_second_floppy_drive()) == DRIVE_NONE) message_box(text_two_360k, ROW_FLOPPY_MESSAGE, 0);
        else {
            message_box(text_single_360k, ROW_FLOPPY_MESSAGE, 0);
            message_box(text_use_larger_drive, ROW_LARGER_DRIVE, 0);
            goto again;
        }
    }
    if (dest_media != MEDIA_HARD_DISK) announce_needed_disks();
    else choose_install_directory();

    show_screen_text(title_source_drive, text_source_drive);
    strcpy(menu_drives[0], "Drive to copy FROM");
    source_drive = run_menu(menu_drives, ROW_DRIVE_MENU, startup_drive + 1) - 1;
    choose_source_media();
    if (dest_media != MEDIA_HARD_DISK) {
        show_screen_text(title_destination_drive, text_destination_drive);
        strcpy(menu_drives[0], " Drive to copy TO ");
        /* the source drive cannot be the destination if it is of the other size */
        if ((dest_media == MEDIA_720K || dest_media == MEDIA_1440K) && source_media != MEDIA_720K && source_media != MEDIA_1440K)
            *menu_drives[source_drive + 1] = 0;
        if ((dest_media == MEDIA_360K || dest_media == MEDIA_1200K) && source_media != MEDIA_360K && source_media != MEDIA_1200K)
            *menu_drives[source_drive + 1] = 0;
        dest_drive = run_menu(menu_drives, ROW_DRIVE_MENU, startup_drive + 1) - 1;
        menu_drives[source_drive + 1][0] = ' ';
        sprintf(install_path, "%c:\\", dest_drive + 'A');
    }
    *menu_drives[source_drive + 1] = ' ';
}

/* 1810: returns 1, or -1 to be called again */
int16_t choose_video_card(void)
{
    int16_t confirmed;
    int16_t result = 1;

    if (detected_video_card == CARD_UNKNOWN) detected_video_card = video_card;
    else video_card = detected_video_card;
    show_screen_text(title_video_card, text_video_card);
    confirmed = 0;
    set_text_box_width(0);
    if (video_card < CARD_CGA) {
        if (!message_box(text_no_graphics_question, ROW_VIDEO_QUESTION, 1)) exit_with_message(text_no_graphics);
        else confirmed = 1;
    } else if (video_card != CARD_UNKNOWN && *video_card_table[video_card].letter != 0)
        confirmed = message_box(text_video_detected, ROW_VIDEO_QUESTION, 1);
    else {
        message_box(text_video_unknown, ROW_VIDEO_UNKNOWN, 0);
        result = -1;
    }
    if (!confirmed) {
        if ((video_card = run_menu(menu_video, ROW_MENU, 0) - 1) > detected_video_card) {
            message_box(text_video_too_high, ROW_VIDEO_TOO_HIGH, 0);
            result = -1;
        }
    }
    if (video_card == CARD_CGA || video_card == CARD_TGA) {
        if (video_memory_needs[product_index][video_card] > free_memory_kb) {
            message_box(text_no_video_memory, ROW_VIDEO_MEMORY, 0);
            video_card = run_menu(menu_video, ROW_MENU, 0) - 1;
        }
    }
    return result;
}

/* 191e */
void choose_sound_card(void)
{
    show_screen_text(title_sound, text_sound);
    sound_card = run_menu(menu_sound, ROW_MENU, NO_DEFAULT_ENTRY);
}

/* 1940 */
void choose_controller(void)
{
    show_screen_text(title_controller, text_controller);
    controller = run_menu(menu_controller, ROW_MENU, 0);
}

/* 1961: decrypts a routine to 0000:0000, over the interrupt vectors, and calls it there, so that no debugger can follow. The first byte
   is not encrypted, the others are XORed with (first byte + 6). Then the vectors come back. write_back > 0 stored the last bytes of
   the routine in the program again (never used) */
int16_t run_encrypted_checksum(char *code, int16_t size, int16_t write_back)
{
    char far *vector;
    int16_t (far *routine)(void);
    int16_t checksum;
    char key;
    char saved_vectors[ROM_ROUTINE_AREA];
    int16_t i;

    routine = 0;
    disable();
    vector = 0;
    for (i = 0; i < ROM_ROUTINE_AREA; i++) saved_vectors[i] = *vector++;
    key = *code + 6;
    vector = 0;
    *vector = *code++;
    vector++;
    for (i = 1; i < size; i++) *vector++ = *code++ ^ key;
    while (i++ < ROM_ROUTINE_AREA) *vector++ = 0;
    checksum = (*routine)();
    if (write_back != 0) {
        vector = MK_FP(0, size);
        for (i = 1; i <= write_back; i++) *--code = *--vector;
    }
    vector = 0;
    for (i = 0; i < ROM_ROUTINE_AREA; i++) *vector++ = saved_vectors[i];
    enable();
    return checksum;
}

/* 1a3f */
int16_t is_qemm_loaded(void)
{
    struct ffblk found;

    return findfirst("QEMM386$", &found, 0) == 0 ? 1 : 0;
}

/* 1a65: older way to a number for this machine: check sum of the ROMs, the first method that gives the same number each time.
   The result is not used: select_route_fingerprint follows */
void select_route_by_rom(void)
{
    int16_t i;

    setvect(3, null_int1_int3_handler);
    setvect(1, null_int1_int3_handler);
    if (is_qemm_loaded()) forced_hash_method = HASH_BIOS_ROM;   /* QEMM changes the upper memory */
    hash_method = forced_hash_method;
    switch (forced_hash_method) {
    case HASH_VIDEO_ROM:
        route_code = vga_rom_checksum[0];
        break;
    case HASH_BIOS_AND_OPTION_ROMS:
        route_code = bios_rom_checksum[0];
        break;
    case HASH_BIOS_ROM:
        route_code = run_encrypted_checksum(enc_bios_only_checksum, ENC_BIOS_ONLY_SIZE, 0);
        break;
    case HASH_UNSTABLE:
        break;
    default:
        if (vga_rom_checksum[0] == vga_rom_checksum[1]) vga_rom_checksum[2] = run_encrypted_checksum(enc_vga_rom_checksum, ENC_VGA_ROM_SIZE, 0);
        if (bios_rom_checksum[0] == bios_rom_checksum[1]) bios_rom_checksum[2] = run_encrypted_checksum(enc_bios_rom_checksum, ENC_BIOS_ROM_SIZE, 0);
        if (vga_rom_checksum[0] != vga_rom_checksum[1] || vga_rom_checksum[1] != vga_rom_checksum[2]) {
            if (bios_rom_checksum[0] != bios_rom_checksum[1] || bios_rom_checksum[1] != bios_rom_checksum[2]) {
                for (i = 0; i < 3; i++) vga_rom_checksum[i] = run_encrypted_checksum(enc_bios_only_checksum, ENC_BIOS_ONLY_SIZE, 0);
                if (vga_rom_checksum[0] != vga_rom_checksum[1] || vga_rom_checksum[1] != vga_rom_checksum[2]) hash_method = HASH_UNSTABLE;
                else {
                    route_code = vga_rom_checksum[0];
                    hash_method = HASH_BIOS_ROM;
                }
            } else {
                route_code = bios_rom_checksum[0];
                hash_method = HASH_BIOS_AND_OPTION_ROMS;
            }
        } else {
            route_code = vga_rom_checksum[0];
            hash_method = HASH_VIDEO_ROM;
        }
    }
}

/* 1ba8: what LEGEND.CFG gets */
void select_route_fingerprint(void)
{
    route_code = route_fingerprint;
    hash_method = HASH_FINGERPRINT;
}

/* 1bb9: 1 = original distribution disk in the start-up drive or in A. The delivered program returns at once */
int16_t check_original_disk(void)
{
#if FULL_INSTALL
    setvect(3, null_int1_int3_handler);
    setvect(1, null_int1_int3_handler);
    disk_check_result = verify_protected_track(startup_drive);
    if (disk_check_result != 1 && disk_check_result == 0 && startup_drive != 0) disk_check_result = verify_protected_track(0);
#endif
    return disk_check_result;
}

/* 1c11: "You will need 2 blank, formatted ... disks" */
void announce_needed_disks(void)
{
    char *pronoun, *plural, **play_labels;
    int16_t labels_per_product;
    char label_list[MESSAGE_BUFFER_SIZE], message[MESSAGE_BUFFER_SIZE];
    int16_t i, count;

    count = 1;
    switch (dest_media) {
    case MEDIA_360K:
        count = play_disk_count_360k[product_index];
        labels_per_product = play_labels_per_product_360k;
        play_labels = play_labels_360k;
        break;
    case MEDIA_720K:
        count = play_disk_count_720k[product_index];
        labels_per_product = play_labels_per_product_720k;
        play_labels = play_labels_720k;
        break;
    case MEDIA_1440K:
        count = play_disk_count_1440k[product_index];
        labels_per_product = play_labels_per_product_1440k;
        play_labels = play_labels_1440k;
        break;
    case MEDIA_1200K:
        count = play_disk_count_1200k[product_index];
        labels_per_product = play_labels_per_product_1200k;
        play_labels = play_labels_1200k;
        break;
    }
    sprintf(label_list, "\"%s", play_labels[labels_per_product*product_index]);
    if (count < 2) {
        pronoun = "it";
        plural = "";
        strcat(label_list, "\".");
    } else {
        plural = "s";
        pronoun = "them";
        strcat(label_list, "");
        strcat(label_list, count == 2 ? "\" and " : "\", ");
        for (i = 1; i < count; i++) {
            strcat(label_list, "\"");
            strcat(label_list, play_labels[labels_per_product*product_index + i]);
            strcat(label_list, "\"");
            strcat(label_list, count - 1 == i ? "." : count - 2 == i ? " and " : ", ");
        }
    }
    sprintf(message, "You will need %1d blank, formatted %s floppy disk%s for this in\371stal\371la\371tion.  Label %s %s\n\nDo you have %s? (Y/N)",
        count, media_names[dest_media], plural, pronoun, label_list, pronoun);
    if (!message_box(message, ROW_NEEDED_DISKS, 1)) exit_with_message(text_create_disks);
}

/* 1db7: asks for the directory on the hard disk until it can be created */
void choose_install_directory(void)
{
    char chosen_path[DIRECTORY_SIZE], saved_directory[DIRECTORY_SIZE];
    int16_t done, saved_drive;

    done = 0;
    while (!done) {
        sprintf(chosen_path, "C:%s", dest_dir);
        if (product_index < product_count) {
            if (!message_box(text_default_dir_question, ROW_CENTER, 1)) input_install_path(text_enter_directory, chosen_path, ROW_ENTER_DIRECTORY);
            else sprintf(chosen_path, "C:%s%s\0", dest_dir, product_dirs[product_index]);
        }
        trim_spaces(chosen_path);
        if (!is_hard_drive(chosen_path[0] - 'A')) {
            message_box(text_not_hard_disk, ROW_NOT_HARD_DISK, 0);
            continue;
        }
        dest_drive = chosen_path[0] - 'A';
        set_text_box_width(DIRECTORY_QUESTION_WIDTH);
        if (product_index < product_count) {
            sprintf(message_buffer, "The program will be installed in subdirectory\n\n %s%s \n\n Is this correct? (Y/N)", chosen_path, "");
            if (!message_box(message_buffer, ROW_CENTER, 1)) continue;
        }
        set_text_box_width(DIRECTORY_QUESTION_WIDTH);
        saved_drive = getdisk();
        getcwd(saved_directory, DIRECTORY_SIZE - 1);
        switch (make_directory_path(chosen_path, 0)) {
        case 1:
            break;
        case 2:
            if (!message_box(text_directory_exists, ROW_CENTER, 1)) continue;
            break;
        default:
            exit_with_message(text_directory_failed);
        }
        done = 1;
    }
    setdisk(saved_drive);
    chdir(saved_directory);
    strcpy(install_path, chosen_path);
}

/* 1f12: 1 = everything as wanted */
int16_t confirm_options_full(void)
{
    char disk_warning_end;
    char *unused = text_buffer;
    char message[TEXT_BUFFER_SIZE], disk_warning[DISK_WARNING_SIZE];
    char question[] = "Is this ok (Y/N)?";

    putchar(BELL);
    disk_warning[0] = 0;
    disk_warning_end = 0;
    if (product_index < product_count)
        sprintf(message, "You have elected to use the following:\n\n\nVIDEO: %s\nSOUND: %s\nLOCATOR: %s",
            video_card_table[video_card].description, menu_sound[sound_card], menu_controller[controller], disk_warning_end);
    strcat(message, disk_warning);
    strcat(message, "\n\n\0");
    strcat(message, question);
    if (!message_box(message, ROW_CONFIRM, 1)) return 0;
    return 1;
}

/* 1fe9: not called */
int16_t confirm_options_brief(void)
{
    char *unused = text_buffer;
    char message[TEXT_BUFFER_SIZE];
    char question[] = "Is this ok (Y/N)?";

    putchar(BELL);
    sprintf(message, "You have elected to use:\n\n %s,\n\n%s\n%s.\n\n%s",
        video_card_table[video_card].description, menu_sound[sound_card], menu_controller[controller], question);
    if (!message_box(message, ROW_CONFIRM_BRIEF, 1)) return 0;
    return 1;
}

/* 207f: not called */
void chdir_to_dest_root(void)
{
    if (dest_media == MEDIA_HARD_DISK) {
        sprintf(message_buffer, "%c:\\", dest_drive + 'A');
        chdir(message_buffer);
    }
}

/* 20a9 */
void save_dest_dir(void)
{
    strcpy(dest_dir, install_path + 2);
    setdisk(dest_drive);
}

/* 20c5: the text at the end: how to start the program, or that the configuration is changed */
void build_final_message(int16_t config_only)
{
    int16_t kind;

    if ((final_message = malloc(FINAL_MESSAGE_SIZE)) == 0) exit(-1);
    if (automagic_mode == 0) {
        if (!config_only) {
            switch (dest_media) {
            case MEDIA_HARD_DISK: kind = 1; break;
            default: kind = 0;
            }
            strcpy(final_message, howto_run_messages[kind]);
        }
    } else strcpy(final_message, text_automagic_done);
    set_text_box_width(TEXT_WIDTH);
    if (config_only) {
        strcpy(final_message, text_config_updated);
        message_box(final_message, ROW_UPDATED, 0);
    }
}

/* 214f: ends the program; exit code 1, also after success */
void pascal exit_with_message(char *message)
{
    restore_screen(message);
    if (final_message != 0) free(final_message);
    exit(1);
}

struct name_node {
    struct name_node *next;
    char *name;
};

/* 2175: searches the drive for a directory that holds all files of the list "NAME.EXT,NAME.EXT". Returns its path (malloc) or 0.
   Not called */
char *find_dir_with_files(char *file_list, char drive)
{
    int16_t search, found, new_directory;
    char *list, *separator, *name;
    struct name_node *names, *new_node;
    struct ffblk level[DIRECTORY_DEPTH], file;
    char path[MAXPATH], test_path[MAXPATH];
    struct name_node *node;
    int16_t depth;

    list = strdup(file_list);
    if ((names = malloc(sizeof(struct name_node))) == 0) message_box("NOT ENOUGH MEMORY", ROW_CENTER, 0);
    names->next = 0;
    new_node = names;
    node = 0;
    name = list;
    separator = strchr(name, ',');
    while (separator != 0) {
        new_node->name = name;
        if (node != 0) node->next = new_node;
        node = new_node;
        *separator++ = 0;
        if (strlen(name) > LIST_NAME_LENGTH) name[LIST_NAME_LENGTH] = 0;
        name = separator;
        separator = strchr(name, ',');
        if ((new_node = malloc(sizeof(struct name_node))) == 0) message_box("NOT ENOUGH MEMORY", ROW_CENTER, 0);
    }
    if (node != 0) node->next = new_node;
    node = new_node;
    node->name = name;
    node->next = 0;

    found = 0;
    new_directory = 1;
    strcpy(path, "x:\\*.*");
    path[0] = drive + 'A';
    depth = 0;
    search = findfirst(path, &level[depth], FA_ALL);
    do {
        if (new_directory) {                            /* are all files here? */
            strcpy(test_path, path);
            node = 0;
            do {
                if (node != 0) node = node->next;
                else node = names;
                if (node != 0) {
                    strrchr(test_path, '\\')[1] = 0;
                    strcat(test_path, node->name);
                }
            } while (node != 0 && findfirst(test_path, &file, FA_FILES) == 0);
            if (node == 0) {
                free(list);
                *strrchr(path, '\\') = 0;
                if (path[strlen(path) - 1] == ':') strcat(path, "\\");
                if ((list = malloc(strlen(path) + 1)) == 0) message_box("NOT ENOUGH MEMORY", ROW_CENTER, 0);
                strcpy(list, path);
                found = 1;
            }
            new_directory = 0;
        }
        if (search != 0 && depth != 0) {                /* back to the directory above */
            depth--;
            *strrchr(path, '\\') = 0;
            *strrchr(path, '\\') = 0;
            strcat(path, "\\*.*");
        } else if (level[depth].ff_attrib == FA_DIREC && strcmp(level[depth].ff_name, ".") != 0 && strcmp(level[depth].ff_name, "..") != 0) {
            strrchr(path, '\\')[1] = 0;
            strcat(path, level[depth].ff_name);
            strcat(path, "\\*.*");
            depth++;
            search = findfirst(path, &level[depth], FA_ALL);
            new_directory = 1;
        }
    } while (!found && (new_directory || (search = findnext(&level[depth])) == 0 || depth != 0));
    while (names != 0) {
        node = names;
        names = names->next;
        free(node);
    }
    if (found) return list;
    free(list);
    return 0;
}

/* 24e3: creates each directory of the path "C:\A\B". keep 0: only a test, they are removed again.
   Returns 0 not possible, 1 done, 2 the last one exists already */
int16_t make_directory_path(char *path, int16_t keep)
{
    int16_t result;
    char new_path[DIRECTORY_SIZE], saved_directory[DIRECTORY_SIZE];
    char *part, *next;

    result = 1;
    if ((part = strchr(path, '\\')) == 0) return 1;
    if (getdisk() != dest_drive) {
        setdisk(dest_drive);
        chdir("\\");
    }
    getcwd(saved_directory, DIRECTORY_SIZE - 1);
    strcpy(new_path, saved_directory);
    if (strlen(new_path) == 3) new_path[2] = 0;         /* C:\ */
    if (part + 1 == 0) next = 0;
    else if ((next = strchr(part + 1, '\\')) == 0) strcat(new_path, part);
    else strncat(new_path, part, strlen(part) - strlen(next));
    if (mkdir(new_path) != 0) {
        if (errno != EACCES) return 0;
        if (next == 0) result = 2;
    }
    if (next != 0) {
        if (chdir(new_path) != 0) return 0;
        result = make_directory_path(next, keep);
    }
    chdir(saved_directory);
    if (!keep) rmdir(new_path);
    return result;
}

/* 2608: not called */
char find_ff_terminator(char *text)
{
    while (*text++ + 1 != 0);
    return *--text;
}

/* 2620: removes blanks at both ends */
char *trim_spaces(char *text)
{
    int16_t length;
    char *p;

    for (p = text; p != 0; p++) if (*p != ' ') break;
    length = strlen(text);
    memmove(text, p, length - (p - text));
    p = text + (length - (p - text));
    *p-- = 0;
    while (*p == ' ') *p-- = 0;
    return text;
}

/* 2675: takes the place of INT 1 and INT 3, against debuggers */
void interrupt null_int1_int3_handler(void)
{
}

/* 268f: not called. Original bug: after a read error it starts again, but position moves on by the error code, so the copy begins
   with that many bytes of old memory */
int16_t copy_file(char *source_path, char *dest_path)
{
    char huge *position;
    char far *buffer;
    uint32_t bytes_read;
    int32_t bytes_left;
    int32_t source_size, source_position, dest_position;
    int16_t source_done, write_done;
    uint32_t block_size, buffer_size;
    struct SREGS segregs;
    union REGS regs;
    int16_t in, out;

    out = -1;
    source_size = 0;
    source_position = 0;
    dest_position = 0;
    source_done = 0;
    write_done = 0;
    block_size = 0;
    buffer_size = 0;
    if ((in = _open(source_path, O_RDONLY)) < 0) show_file_error(source_path, "Unable to read program file.", 1);
    lseek(in, 0L, SEEK_END);
    source_size = tell(in);
    lseek(in, 0L, SEEK_SET);
    buffer_size = farcoreleft();
    buffer = farmalloc(buffer_size);
    while (!source_done) {
        position = buffer;
        block_size = buffer_size < COPY_BLOCK_MAX ? buffer_size : COPY_BLOCK_MAX;
        bytes_read = 0;
        bytes_left = 0;
        source_position = tell(in);
        while (!source_done && bytes_read < buffer_size) {
            regs.x.ax = DOS_READ;
            regs.x.bx = in;
            regs.x.cx = block_size;
            segregs.ds = FP_SEG(position);
            regs.x.dx = FP_OFF(position);
            int86x(INT_DOS, &regs, &regs, &segregs);
            if (regs.x.cflag == 0) {
                if (eof(in)) source_done = 1;
                bytes_read += regs.x.ax;
            } else if (regs.x.ax == 0) source_done = 1;
            else {
                lseek(in, 0L, SEEK_SET);                /* starts again after an error */
                lseek(out, 0L, SEEK_SET);
            }
            source_position = tell(in);
            position += regs.x.ax;
            poll_exit_key();
        }
        if (!eof(in)) source_done = 0;
        position = buffer;
        bytes_left = bytes_read;
        write_done = 0;
        if (out == -1) {
            if ((out = _creat(dest_path, FA_ARCH)) < 0) show_file_error(dest_path, "Unable to write program file.", 1);
        }
        dest_position = tell(out);
        while (!write_done && bytes_left > 0) {
            regs.x.ax = DOS_WRITE;
            regs.x.bx = out;
            regs.x.cx = block_size < bytes_left ? block_size : bytes_left;
            segregs.ds = FP_SEG(position);
            regs.x.dx = FP_OFF(position);
            int86x(INT_DOS, &regs, &regs, &segregs);
            if (regs.x.cflag == 0) {
                if (regs.x.ax == 0) write_done = 1;     /* disk full: the copy stays incomplete without a message */
                else {
                    bytes_left -= regs.x.ax;
                    position += regs.x.ax;
                    bytes_written += regs.x.ax;
                }
            } else if (regs.x.ax == 5) show_file_error(dest_path, "Unable to write output file.", 0);
            dest_position = tell(out);
            poll_exit_key();
        }
        if (eof(in)) write_done = 1;
    }
    farfree(buffer);
    _close(out);
    _close(in);
    return 1;
}

/* 2994: appends a file of the destination drive to another one and deletes it. Not called */
void append_and_delete_file(char *target_name, char *source_name)
{
    FILE *target;
    char drive[2];
    int16_t handle;
    int32_t bytes_left;
    char source_path[MAXPATH], target_path[MAXPATH];
    char *buffer;
    FILE *source;

    if ((buffer = malloc(APPEND_BLOCK)) == 0) show_file_error(buffer, "Unable to allocate memory.", 1);
    drive[0] = dest_drive + 'A';
    drive[1] = ':';                     /* bug: no 0 at the end */
    fnmerge(source_path, drive, base_dir, source_name, "");
    if ((source = fopen(source_path, "rb")) == 0) show_file_error(source_path, "Unable to create input file.", 1);
    handle = fileno(source);
    bytes_left = filelength(handle) - APPEND_BLOCK;
    fnmerge(target_path, drive, base_dir, target_name, "");
    if ((target = fopen(target_path, "ab")) == 0) show_file_error(target_path, "Unable to create output file.", 1);
    while (bytes_left > 0) {
        fread(buffer, 1, APPEND_BLOCK, source);
        fwrite(buffer, 1, APPEND_BLOCK, target);
        bytes_left = bytes_left - APPEND_BLOCK;
    }
    fread(buffer, 1, bytes_left + APPEND_BLOCK, source);
    fwrite(buffer, 1, bytes_left + APPEND_BLOCK, target);
    fclose(source);
    fclose(target);
    remove(source_path);
    free(buffer);
}

/* 2aeb: not called */
void replace_file(char *old_name, char *new_name)
{
    char drive[2];
    FILE *f;
    char old_path[MAXPATH], new_path[MAXPATH];

    drive[0] = dest_drive + 'A';
    drive[1] = ':';
    fnmerge(old_path, drive, base_dir, old_name, "");
    fnmerge(new_path, drive, base_dir, new_name, "");
    f = fopen(new_path, "wb");
    fclose(f);
    remove(new_path);
    rename(old_path, new_path);
}

/* 2b68: not called */
void delete_dest_file(char *name)
{
    char drive[2];
    char path[MAXPATH];

    drive[0] = dest_drive + 'A';
    drive[1] = ':';
    fnmerge(path, drive, base_dir, name, "");
    remove(path);
}
