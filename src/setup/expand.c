/* Variables in texts and paths: $DstDrv$ */
#include "setup.h"

#define VARIABLE_MARK '$'
#define VARIABLE_NAME_SIZE 20

/* the places in variable_names */
enum text_variable {
    TEXTVAR_PROGRAM,                    /* $$ */
    TEXTVAR_CMD, TEXTVAR_D3D1, TEXTVAR_D5D1, TEXTVAR_D5D2, TEXTVAR_DATA_DRIVE, TEXTVAR_DEST_DIR, TEXTVAR_DEST_DRIVE, TEXTVAR_DEST_MEDIA,
    TEXTVAR_DEST_ROOT_DIR,
    TEXTVAR_MACHINE_NAME,               /* not implemented: an empty text */
    TEXTVAR_PRODUCT_NAME, TEXTVAR_SHORT_NAME, TEXTVAR_S3D1, TEXTVAR_S5D1, TEXTVAR_S5D2, TEXTVAR_SOUND_CARD, TEXTVAR_SOURCE_DRIVE,
    TEXTVAR_SOURCE_MEDIA, TEXTVAR_STARTUP_DRIVE, TEXTVAR_VIDEO_LETTER, TEXTVAR_VIDEO_NAME, TEXTVAR_INSTALL_DIR
};

/* Copies template to out and puts the value of every variable $name$ into it. The names are sorted; an unknown name
   gives an empty text. Original bug: a single $ without a second one writes to address 0 */
char *pascal expand_text_variables(char *template, char *out)
{
    int16_t variable, difference;
    char variable_name[VARIABLE_NAME_SIZE];
    char *variable_names[] = {                          /* the order of enum text_variable */
        "", "cmd", "d3d1", "d5d1", "d5d2", "DataDrv", "DstDir", "DstDrv", "DstMedia", "DstRootDir", "MachineName",
        "ProductName", "s", "s3d1", "s5d1", "s5d2", "SndCard", "SrcDrv", "SrcMedia", "StartupDrv", "VidCard",
        "VidName", "Zpath", 0
    };
    char *end;

    *out = 0;
    while ((end = strchr(template, VARIABLE_MARK)) != 0) {
        *end = 0;
        strcat(out, template);
        template = end + 1;
        *end = VARIABLE_MARK;
        end = strchr(template, VARIABLE_MARK);
        *end = 0;
        strcpy(variable_name, template);
        template = end + 1;
        *end = VARIABLE_MARK;
        for (variable = 0; (difference = stricmp(variable_names[variable], variable_name)) < 0; variable++);
        if (difference == 0) {
            char drive_text[2] = "x";
            char *media_codes[6] = { "5", "3", "5H", "3H", "H" };
            int16_t last_char;

            switch (variable) {
            case TEXTVAR_PROGRAM: strcat(out, long_name); break;
            case TEXTVAR_CMD: strcat(out, product_commands[product_index]); break;
            case TEXTVAR_D3D1: strcat(out, play_labels_720k[0]); break;
            case TEXTVAR_D5D1: strcat(out, play_labels_360k[0]); break;
            case TEXTVAR_D5D2: strcat(out, play_labels_360k[1]); break;
            case TEXTVAR_DATA_DRIVE: drive_text[0] = second_floppy_drive + 'A'; strcat(out, drive_text); break;
            case TEXTVAR_DEST_DIR:
                strcat(out, product_dirs[product_index]);
                last_char = strlen(out) - 1;
                if (out[last_char] == '\\') out[last_char] = 0;
                break;
            case TEXTVAR_DEST_DRIVE: drive_text[0] = dest_drive + 'A'; strcat(out, drive_text); break;
            case TEXTVAR_DEST_MEDIA: strcat(out, media_codes[dest_media]); break;
            case TEXTVAR_DEST_ROOT_DIR: strcat(out, dest_dir); break;
            case TEXTVAR_MACHINE_NAME: break;
            case TEXTVAR_PRODUCT_NAME: strcat(out, product_names[product_index]); break;
            case TEXTVAR_SHORT_NAME: strcat(out, short_name); break;
            case TEXTVAR_S3D1: strcat(out, source_labels_720k[0]); break;
            case TEXTVAR_S5D1: strcat(out, source_labels_360k[0]); break;
            case TEXTVAR_S5D2: strcat(out, source_labels_360k[1]); break;
            case TEXTVAR_SOUND_CARD: strcat(out, sound_cfg_names[sound_card]); strupr(out); break;
            case TEXTVAR_SOURCE_DRIVE: drive_text[0] = source_drive + 'A'; strcat(out, drive_text); break;
            case TEXTVAR_SOURCE_MEDIA: strcat(out, media_codes[source_media]); break;
            case TEXTVAR_STARTUP_DRIVE: drive_text[0] = startup_drive + 'A'; strcat(out, drive_text); break;
            case TEXTVAR_VIDEO_LETTER: strcat(out, video_card_table[video_card].letter); break;
            case TEXTVAR_VIDEO_NAME: strcat(out, video_card_table[video_card].description); break;
            case TEXTVAR_INSTALL_DIR: strcat(out, install_path + 2); break;
            }
        }
    }
    strcat(out, template);
    return out;
}
