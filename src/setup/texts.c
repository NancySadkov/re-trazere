/* All texts and tables of the program: messages, menus, products, disks, rules for the files of the archives.
   Texts may contain $variables$ (expand_text_variables in expand.c); \371 (F9h) marks a place where a word may be divided.
   Menus: title first; an empty string is not shown, so "\0..." hides an entry and keeps its number. */
#include "setup.h"

#define INSTALL_SIZE_KB 1300            /* unpacked files, for a video card that the game supports */
#define VIDEO_MEMORY_KB 44

char program_title[] = "Mindscape's Legend Install Program";
char version_text[] = "1.0.0";
char text_alt_x[] = " Alt-X exits this program ";
char text_exit_question[] = "Exit the installation program now? (Y/N)";
char long_name[] = "Mindscape Legend";	/* $$ in the texts */
char short_name[] = "Mindscape Legend";	/* $s$ */
char disk1_marker_name[] = "X:\\DI1.QPZ";	/* first character of the file: type of the distribution disks */
char disk_marker_name[] = "X:\\DI?.QPZ";	/* file on distribution disk ? */
char *product_dirs[2] = { "\\LEGEND", 0 };
char dest_dir[MAXPATH] = "";	/* $DstDir$ */
struct subdir subdir_table[4] = { { "", LAST_DISK_NONE }, { "PACS", 0 }, { "ROOMS", 0 }, { "SPIT", 0 } };
int16_t unused_disk_counts[3] = { 2, 4, 1 };
int16_t play_disk_count_720k[6] = { 2, 0, 0, 0, 0, 2 };	/* number of play disks, one entry per product */
int16_t play_disk_count_360k[6] = { 0, 0, 0, 0, 0, 0 };	/* 0: not possible on 360K disks */
int16_t play_disk_count_1440k[6] = { 1, 0, 0, 0, 0, 1 };
int16_t play_disk_count_1200k[6] = { 2, 0, 0, 0, 0, 2 };
char *source_labels_720k[3] = { "Legend Disk #1", "Legend Disk #2", 0 };	/* names of the distribution disks */
char *source_labels_360k[5] = { "Legend Disk #1", "Legend Disk #2", "Legend Disk #3", "Legend Disk #4", 0 };
int16_t play_labels_per_product_360k = PLAY_LABELS_360K;
char *play_labels_360k[PRODUCT_ROWS * PLAY_LABELS_360K] = { "Play Disk #1", "Play Disk #2", 0 };	/* names of the play disks, one row per product */
int16_t play_labels_per_product_720k = PLAY_LABELS;
char *play_labels_720k[PRODUCT_ROWS * PLAY_LABELS] = { "Play Disk #1", "Play Disk #2", 0 };
int16_t play_labels_per_product_1200k = PLAY_LABELS;
char *play_labels_1200k[PRODUCT_ROWS * PLAY_LABELS] = { "Play Disk #1", "Play Disk #2", 0 };
int16_t play_labels_per_product_1440k = PLAY_LABELS;
char *play_labels_1440k[PRODUCT_ROWS * PLAY_LABELS] = { "Play Disk #1", 0 };
char *disk_label_prefixes[2] = { "LEGEND", 0 };	/* volume label of a play disk without its number */
char *product_names[2] = { "Legend", 0 };	/* $ProductName$ */
char *product_commands[2] = { "LEGEND", 0 };	/* $cmd$ */
int16_t first_source_disk_720k[6] = { 1, 0, 0, 0, 0, 1 };	/* numbers of the distribution disks per product */
int16_t first_source_disk_360k[6] = { 1, 0, 0, 0, 0, 1 };
int16_t first_source_disk_1200k[6] = { 1, 0, 0, 0, 0, 1 };
int16_t last_source_disk_720k[6] = { 2, 0, 0, 0, 0, 2 };
int16_t last_source_disk_360k[6] = { 4, 0, 0, 0, 0, 4 };
int16_t last_source_disk_1200k[6] = { 1, 0, 0, 0, 0, 1 };
/* per product and video card: 100 % of the progress bar */
int16_t install_size_kb[2][6] = {
    { 1, 1, INSTALL_SIZE_KB, INSTALL_SIZE_KB, INSTALL_SIZE_KB, INSTALL_SIZE_KB },
    { 0, 0, 0, 0, 0, 0 }
};
int16_t product_count = 1;
int16_t product_index = 0;
int16_t progress_for_all_products = 0;
int16_t current_archive_index = -1;	/* index of archive_names */
/* KB per product and video card */
int16_t video_memory_needs[2][8] = {
    {
        VIDEO_MEMORY_KB, VIDEO_MEMORY_KB, VIDEO_MEMORY_KB, VIDEO_MEMORY_KB, VIDEO_MEMORY_KB, VIDEO_MEMORY_KB,
        VIDEO_MEMORY_KB, VIDEO_MEMORY_KB
    },
    {
        VIDEO_MEMORY_KB, VIDEO_MEMORY_KB, VIDEO_MEMORY_KB, VIDEO_MEMORY_KB, VIDEO_MEMORY_KB, VIDEO_MEMORY_KB,
        VIDEO_MEMORY_KB, VIDEO_MEMORY_KB
    }
};
/* by CARD_ */
struct video_card video_card_table[6] = {
    { "M", "MDA", "a Monochrome Display Adapter" },
    { "H", "HGA", "a Hercules or Compatible Adapter" },
    { "C", "CGA", "a Color Graphics Adapter (CGA)" },
    { "E", "EGA", "an Enhanced Graphics Adapter (EGA)" },
    { "V", "VGA", "a Video Graphics Array (VGA)" },
    { "T", "TGA", "a Tandy Graphics Adapter (TGA)" }
};
char *media_names[5] = { "5.25\"", "3.5\"", "5.25\" 1.2Mb", "3.5\" 1.44Mb", "Hard Disk" };	/* by MEDIA_ */
char *final_message = 0;	/* allocated, shown at the end */
char text_config_updated[] = "The configuration file has been updated according to your new config specs.";
int16_t automagic_mode = 0;	/* 1: no questions; always 0 */
char *archive_names[6] = { "LEGEND01.TZF", "LEGEND02.TZF", "LEGEND03.TZF", "LEGEND04.TZF", "LEGEND05.TZF", 0 };
struct file_rule file_rules[6] = {
    { "*.*", "*.*", { 0, 1, 1, 1, 1 }, 0, 0, 0, 0, 1 },
    { "*.*", "*.*", { 0, 1, 1, 1, 1 }, 0, 0, 1, 1, 0 },
    { "*.*", "*.*", { 0, 2, 2, 1, 1 }, 0, 0, 2, 1, 0 },
    { "*.*", "*.*", { 0, 2, 2, 1, 1 }, 0, 0, 3, 2, 0 },
    { "*.*", "*.*", { 0, 2, 2, 1, 1 }, 0, 0, 4, 3, 0 },
    { 0, 0, { 0, 0, 0, 0, 0 }, 0, 0, 0, 0, 0 }
};
char title_welcome[] = "WELCOME";
char text_welcome[] =
    "The $$ will run on all IBM personal computers and compatibles with 512K or more of memory, and at least a CGA  "
    "graphics adapter.  You can install $$ to two 720K floppy disks or higher ,or, preferably, a hard disk drive. \n\n"
    "If you have a mouse, $s$ will use it; if not, the keyboard will work fine.  The installation program will tailor $$ "
    "to your particular computer system.\n\n"
    "The Installation program will prompt you every step of the way.  If you make a mistake, don't worry.  Just press "
    "Alt-X to exit the program, and begin again.";
char text_install_type[] =
    "The installation program will detect the hardware that is available on your machine and will give you options for "
    "using this hardware (e.g. soundcards, monitors, printers, etc). In some cases, you will want to upgrade your system "
    "with new hardware that this product may support AFTER you have already installed the product. In that case, you have "
    "the option to reinstall only for a new configuration (without having to do a complete install). If this is the case "
    "please choose this option below.";
char text_config_missing[] =
    "The configuration file was not found. Either you have not already installed $$, or you have installed it on a "
    "different drive.\n"
    " ";
char text_config_missing_exit[] =
    "\n"
    "The configuration file was not found on that drive. Check drives or do a complete reinstall as you exit to DOS...\n";
char text_config_tailored[] =
    "$$ has been tailored for the configuration that you have specified. You may now run $$ with the new configuration. ";
char title_source_disks[] = "SOURCE DISKS";
char text_source_disks[] =
    "The $$ package comes with both 5.25\" and 3.5\" disks.  You may use either to make your working disks.  Choose the "
    "type of disks you would like to copy FROM from the list below.";
char title_hard_disk_dir[] = "HARD DRIVE DIRECTORY";
char text_hard_disk_dir[] =
    "Since you may only install $$ to a hard disk drive, please choose your desired destination.";
char title_destination_disks[] = "DESTINATION DISKS";
char text_destination_disks[] =
    "Now choose the type of disks you would like to copy the program TO from the list below.  If you have a hard disk, we "
    "suggest that you install the program there.";
char *menu_source_media[] = {
    "Choose Preferred Source Disks",
    "Copy from 5.25\" disks",
    "Copy from 3.5\"  disks",
    "\0",
    "\0",
    0
};
char *menu_dest_media[] = {
    "Choose Preferred Destination Disks",
    "\0",
    "Copy to two 5.25\" 1.2 Mb disks",
    "Copy to two 3.5\"  disks",
    "Copy to one 3.5\"  1.44Mb disk",
    "Copy to Hard disk (recommended)",
    0
};
/* 0 floppy disks, 1 hard disk */
char *howto_run_messages[2] = {
    "To run your installed copy of $$, put your $d3d1$ in drive $DstDrv$.  Then log to that drive by typing $DstDrv$: and "
    "the Enter key.  Finally, type $cmd$ and the Enter key to start the program.",
    "To run your installed copy of $$, log to drive $DstDrv$ by typing $DstDrv$: followed by the Enter key.  Next, type CD "
    "$DstRootDir$ and press the Enter key.  Then type $cmd$ and press the Enter key to start the program."
};
char text_about_copies[] =
    "\n\n"
    "Because of the special formatting and compression on your original distribution disks, you will not be able to make "
    "copies of them using DOS (e.g., DISKCOPY). However, you may backup and restore the installed files any way you wish.  "
    "You may also run this installation program as many times as you wish -- there is no limit and it creates no hidden "
    "files.";
char text_automagic_done[] = "AutoMagic (tm) installation completed!";
char title_source_drive[] = "SOURCE DRIVE SELECTION";
char text_source_drive[] =
    "Now select the letter of the drive you will use to copy the distribution disk(s) FROM.  For instance, if you plan to "
    "place the distribution disk(s) in drive A and have this installation program create the working copies on drive C, "
    "you would select 'Disk Drive A' from the list below.";
char title_destination_drive[] = "DESTINATION DRIVE SELECTION";
char text_destination_drive[] =
    "Now select the letter of the drive you will use to copy the distribution disks TO.  For instance, if you are "
    "installing to your second floppy drive named drive B, you would select 'Disk Drive B' from the list below.";
char title_confirm[] = "CONFIRM";
char text_confirm[] =
    "Please check the options you've chosen.  If everything looks OK, continue.  Otherwise make any changes you feel are "
    "needed.  You may run this program as many times as you like, so don't worry if you make a mistake.";
char title_copying[] = "COPYING";
char text_copying[] =
    "$ProductName$ will now be copied from the distribution disks to your working disk(s). This will take several minutes "
    "-- please be patient.";
char text_invalid_drive[] = "You didn't provide a valid drive specification, e.g. `C:'";
char text_not_hard_disk[] = "That is not a valid Hard Disk Drive.  Please choose another Hard Disk and path.";
char title_rearranging[] = "Rearranging";
char text_rearranging[] = "Please wait, the install program is rearranging files. This will take a few minutes.";
char text_default_dir_question[] =
    "Normally, a subdirectory called\n"
    "C:$DstDir$ is created on the hard disk and the program is installed there.\n\n"
    "Is this OK? (Y/N)";
char text_enter_directory[] =
    "Please enter the drive and base directory in which to install the program:  (e.g.  `C:\\XXX')\n\n";
char text_directory_not_found[] =
    "I can't find that directory on that drive.  Please specify a path with a leading `\\', e.g. `C:\\XXX'";
char text_close_error[] =
    "Error closing input or output file(s).\n"
    "Exiting...";
char text_no_memory[] =
    "There is not enough memory in this computer to complete this installation.\n"
    "Exiting...";
/* title, drives A to F; an empty string hides a drive */
char *menu_drives[] = {
    "                                       ",
    "        Disk Drive A",
    "        Disk Drive B",
    "        Disk Drive C",
    "        Disk Drive D",
    "        Disk Drive E",
    "        Disk Drive F",
    0
};
char text_single_360k[] =
    "$$ cannot be run from a single 360k diskette.  You must have two 360k disk drives, or you must install to a Hard Disk.";
char text_two_360k[] =
    "$$ cannot be run from a single 360k diskette.  When you run $$, you will need to use both of your 360k floppy drives.";
char text_use_larger_drive[] =
    "Since your computer has a disk drive with a larger capacity, please install $$ to that drive instead.";
char text_disk_full[] =
    "Your computer does not have enough disk space to run $$. Please free up some hard disk space and try to reinstall.";
char text_directory_exists[] =
    "The subdirectory you specified already exists.  If you have previously installed this program, you may continue.  "
    "Continuing will overwrite any files in the subdirectory with the same names used by the program.\n\n"
    "Is this OK? (Y/N)";
char text_delete_question[] =
    "This program will delete all files currently existing in the directory that you have previously chosen. Is this ok? "
    "If not type 'n' and the install program will overwrite those files. Otherwise, type 'y'.";
char text_directory_failed[] =
    "Sorry, that directory just cannot be created.  Possibly there is a hardware error or you specified a lead-in path "
    "that does not exist. Please use the default subdirectory, or exit this program and create the appropriate path.";
char text_invalid_characters[] =
    "The directory you have chosen contains characters that are not allowed in DOS directory names.  Please choose another "
    "directory name. ";
char text_create_disks[] = "Please create the needed disk or disks and restart this program.";
char text_no_graphics_question[] =
    "This program requires some kind of graphics hardware, and none was detected.\n\n"
    "Do you wish to continue with the installation anyway? (Y/N)";
char title_uh_oh[] = "UH-OH";
char text_no_graphics[] =
    "$s$ requires some sort of color graphics hardware to run (EGA or VGA compatible graphics).  It appears that this "
    "machine does not have any such capability.  If your computer does have a graphics adapter, please run this program "
    "again and specify the type of adapter installed.";
char title_video_card[] = "VIDEO CARD";
char text_video_card[] =
    "Please confirm the video card installed in your system.  If you are unsure about the video adapter installed in your "
    "computer, just follow the program's recommendations.";
char text_video_detected[] =
    "According to the SETUP for your computer, there is $VidName$ installed in your system.\n"
    "Is this OK? (Y/N)";
char text_video_unknown[] =
    "The SETUP for your computer reports a video adapter that this program is not familiar with.  Please choose the "
    "adapter closest to the one you have from the following list.";
char text_video_too_high[] =
    "Your computer does not have the capability to run in the Video Mode that you have selected.  Please choose a "
    "different Video Mode that your computer is capable of using";
char *menu_video[] = {
    "Select Video Adapter Type",
    "\0Monochrome Adapter             (MDA)",
    "\0Hercules or Compatible Adapter (HGA)",
    "Color Graphics Adapter           (CGA)",
    "Enhanced Graphics Adapter        (EGA)",
    "Video Graphics Array             (VGA)",
    "Tandy Graphics Adapter         (TGA)",
    "\0Explorer Graphics Adapter      (XGA)",
    "\0Liquid Crystal Display Adapter (LCD)",
    0
};
char text_video_speed[] =
    "With your video adapter, you may install $s$ for either four color CGA graphics or sixteen color EGA/VGA/TGA "
    "graphics.  The EGA/VGA/TGA graphics -- while more colorful -- display more slowly.\n\n"
    "Your computer appears to be fast enough to handle the 16-color graphics.  However, if the game appears to run too "
    "slowly on your computer, run this installation program again and choose CGA graphics.";
char *menu_graphics_type[] = {
    "Choose Graphics Type",
    "Use CGA graphics (faster)",
    "Use EGA/TGA/VGA graphics (more colors)",
    0
};
char *menu_modify_full[] = {
    "Modify which item?",
    "\0Product Selection",
    "Disk Installation",
    "Video Installation",
    "Sound Device",
    "Controller Device",
    "\0",
    "\0",
    0
};
char *menu_modify_brief[] = {
    "Modify which item?",
    "Video Installation",
    "Sound Device",
    "Controller Device",
    "\0",
    "\0",
    0
};
char text_not_completed[] = "Installation NOT completed successfully.";
char text_insert_original[] = "Please insert your original Disk 1 in Drive $StartupDrv$:.";
char text_disk_check_failed[] =
    "You are installing from a damaged or unauthorized disk.  Please make sure you've used your original Disk 1.";
char text_no_video_memory[] =
    "Oops!  Your computer does not have enough memory available to run $$ in the selected Video mode.  You may have too "
    "many memory resident programs installed.  Please choose an alternate video mode from the menu, or exit the "
    "installation program.";
char text_no_memory_to_run[] =
    "Oops!  Your computer does not have enough memory available to run $$.  You may have too many memory resident programs "
    "installed.  If you can free up memory used by TSRs, please do so and run this installation program again.";
char title_sound[] = "SOUND CARD";
char text_sound[] =
    "$s$ contains sounds that are reproduced by your computer.  If you have a special Sound Card, $s$ can use it to create "
    "the best sound quality. \n\n"
    "Please select a sound option from the menu below.";
/* the positions are the values of sound_card */
char *menu_sound[] = {
    " Select Sound Option ",
    "PC Speaker",
    "AdLib Sound Card",
    "\0Disney Sound Source",
    "Roland Sound",
    "\0Pro Audio Sound",
    "Sound Blaster Card",
    "\0Sound Blaster Pro Card",
    "\0Tandy Sound",
    "No sound",
    0
};
/* SOUND= by sound_card */
char *sound_cfg_names[] = {
    "",
    "pcspkr",
    "adlib",
    "source",
    "roland",
    "pasfm",
    "asbfm",
    "sbpfm",
    "tandy",
    "none",
    0
};
char *menu_sound_short[] = {
    " Select Sound Option ",
    "PC Speaker",
    "\0AdLib Sound Card",
    "\0Disney Sound Source",
    "\0Sound Blaster Card",
    "No sound",
    0
};
char title_controller[] = "POINTER";
char text_controller[] =
    "You can operate $s$ games using your keyboard or a mouse.  Choose the controlling device you wish to use from the "
    "list below. ";
char *menu_controller[] = { " Choose Controller Type ", "Keyboard", "Mouse", "\0Joystick", 0 };	/* also LOCATOR= by controller */
char *menu_install_type[] = { " Choose install options ", "Complete install", "Change configuration only", 0 };
