/* The files of the game inside of the program (resource 1, written by port/build.py) */
#pragma once
#include <cstdint>
bool find_asset(const char *name, const uint8_t **data, uint32_t *size);    /* LEGEND.CFG comes from the options */
bool set_option(const char *name, const char *value);       /* VIDEO, SOUND, LOCATOR */
bool wants_mt32();
void read_options(const char *file_name);                   /* a LEGEND.CFG of the original game */
