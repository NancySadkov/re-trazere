/* LEGEND.CFG */
#include "setup.h"
#include <mem.h>

#define CFG_NAME_SIZE 20                /* value of SOUND= or LOCATOR= */
#define CONFIG_PATH_SIZE 60
#define BATCH_PATH_SIZE 50

static struct {
    char video[4];
    char sound[CFG_NAME_SIZE];
    char locator[CFG_NAME_SIZE];
    int16_t route;                      /* check number of this machine: the game compares it */
    int16_t hash;                       /* how the check number was computed: always HASH_FINGERPRINT */
} cfg;

/* Original bug: when the file cannot be created, fclose(NULL) follows the message */
void write_config_file(char *directory, char *file_name)
{
    char path[CONFIG_PATH_SIZE];
    char *s;
    FILE *file;

    memset(&cfg, 0, sizeof(cfg));
    strcpy(cfg.video, video_card_table[video_card].config_name);
    strcpy(cfg.locator, menu_controller[controller]);
    strcpy(cfg.sound, sound_cfg_names[sound_card]);
    cfg.hash = HASH_FINGERPRINT;
    cfg.route = route_code;
    strcpy(path, directory);
#if FULL_INSTALL                        /* patched out: the directory is empty, the file goes into the current one */
    s = path;
    while (*s != 0) s++;
    s--;
    if (*s != '\\') strcat(path, "\\");
#endif
    strcat(path, file_name);
    if ((file = fopen(path, "w")) != NULL) {
        fprintf(file, "VIDEO=%s\n", cfg.video);
        fprintf(file, "SOUND=%s\n", cfg.sound);
        fprintf(file, "LOCATOR=%s\n", cfg.locator);
        fprintf(file, "HASH=%d\r\n", cfg.hash);
        fprintf(file, "ROUTE=%u\r\n", cfg.route);
    } else show_file_error(file_name, "Unable to create configuration file.", 1);
    fclose(file);
}

void empty_stub_config(void)
{
}

/* A batch file that starts the interpreter of another game ("wa30"). Not used */
int16_t write_run_batch(char *file_name)
{
    char path[BATCH_PATH_SIZE];
    FILE *file;

    strcpy(path, install_path);
    strcat(path, "\\");
    strcat(path, file_name);
    if ((file = fopen(path, "w")) != NULL) {
        fputs("wa30 -w:", file);
        fputs(install_path, file);
        fputs(" %1 %2 %3\n", file);
    } else return 0;
    fclose(file);
    return 1;
}

void empty_stub_batch(void)
{
}
