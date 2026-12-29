/* Trazere.exe: options, then what TRAZERE.BAT does */
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include "machine.h"
#include "host.h"
#include "assets.h"

static const char usage[] =
    "Trazere.exe [options]\n\n"
    "--video vga | ega | cga | tandy\n--sound opl3 | mt32 | speaker | none     (opl3 = AdLib)\n--locator mouse | keyboard\n"
    "--fullscreen   (also Alt+Enter)\n--scale 1 to 8   size of the window, 320 x 240 times this\n--folder PATH   for the saved games; default: the folder of the program\n\n"
    "A LEGEND.CFG in that folder is used for the first three (SOUND=opl3 or SOUND=mt32), unless they are given here.\nmt32 needs MT32_CONTROL.ROM and MT32_PCM.ROM in the folder.";

int main(int argc, char **argv)
{
    const char *folder = SDL_GetBasePath(), *value;
    char config[1100];
    int i, scale = 3;
    bool full = false, wrong = false;

#ifdef HARNESS
    if (argc > 1 && !strcmp(argv[1], "--test")) return pc::harness::main(argc - 2, argv + 2);
#endif
    for (i = 1; i + 1 < argc; i++) if (!strcmp(argv[i], "--folder")) folder = argv[i + 1];
    snprintf(pc::game_directory, sizeof(pc::game_directory), "%s", folder ? folder : ".");
    snprintf(config, sizeof(config), "%s/LEGEND.CFG", pc::game_directory);
    read_options(config);
    for (i = 1; i < argc && !wrong; i++) {
        value = i + 1 < argc ? argv[i + 1] : "";
        if (!strcmp(argv[i], "--fullscreen")) full = true;
        else if (!strcmp(argv[i], "--folder")) i++;
        else if (!strcmp(argv[i], "--scale")) { scale = atoi(value); wrong = scale < 1 || scale > 8; i++; }
        else if (!strncmp(argv[i], "--", 2) && set_option(argv[i] + 2, value)) i++;
        else wrong = true;
    }
    if (wrong) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "The Four Crystals of Trazere", usage, nullptr);
        return 2;
    }
    if (!pc::host_open(scale, full)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The Four Crystals of Trazere", SDL_GetError(), nullptr);
        return 1;
    }
    if (wants_mt32() && !pc::mt32_ready(pc::game_directory)) {
        if (getenv("TRAZERE_SCRIPT")) fprintf(stderr, "no MT-32, OPL3 instead\n");
        else SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, "The Four Crystals of Trazere",
            "The sound MT-32 needs the files MT32_CONTROL.ROM and MT32_PCM.ROM of a Roland MT-32 in the folder of the game.\n\nThe music plays on the OPL3 (AdLib) now.", nullptr);
        set_option("SOUND", "opl3");
    }
    pc::sound_reset();
    pc::set_video_mode(3);
    i = pc::run_game();
    pc::close_files();
    SDL_Quit();
    return i;
}
