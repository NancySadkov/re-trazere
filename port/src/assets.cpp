#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>
#include "assets.h"

/* The resource: number of files, then for each its name (24 bytes), offset and size, then the contents */
struct Entry { char name[24]; uint32_t offset, size; };

/* What SETUP asks for. ROUTE is the check sum of the machine that INTRO computes; here the machine is always the same (dos.cpp) */
static const struct { const char *name; const char *values[5]; } options[3] = {
    {"VIDEO", {"VGA", "EGA", "CGA", "Tandy"}}, {"SOUND", {"adlib", "roland", "speaker", "none"}}, {"LOCATOR", {"Mouse", "Keyboard"}}};
static int chosen[3];

static bool same_start(const char *text, const char *name)
{
    return _strnicmp(text, name, strlen(name)) == 0;
}

bool set_option(const char *name, const char *value)
{
    if (_stricmp(name, "SOUND") == 0) value = same_start(value, "opl") ? "adlib" : same_start(value, "mt") ? "roland" : value;      /* other names for the same */
    for (int i = 0; i < 3; i++)
        if (_stricmp(name, options[i].name) == 0)
            for (int j = 0; options[i].values[j]; j++)
                if (((value[0] ^ options[i].values[j][0]) & 0x5f) == 0) {   /* INTRO looks at the first letter only, too */
                    chosen[i] = j;
                    return true;
                }
    return false;
}

void read_options(const char *file_name)
{
    char line[100], *value;
    FILE *f = fopen(file_name, "rb");

    if (!f) return;
    while (fgets(line, sizeof(line), f))
        for (auto &o : options)
            if (same_start(line, o.name) && *(value = line + strlen(o.name)) == '=') set_option(o.name, value + 1);
    fclose(f);
}

bool find_asset(const char *name, const uint8_t **data, uint32_t *size)
{
    static const uint8_t *all;
    static char configuration[200];
    const Entry *e;
    uint32_t count, i;

    if (_stricmp(name, "LEGEND.CFG") == 0) {
        *size = (uint32_t)snprintf(configuration, sizeof(configuration), "VIDEO=%s\r\nSOUND=%s\r\nLOCATOR=%s\r\nROUTE=34490\r\r\n", options[0].values[chosen[0]],
            options[1].values[chosen[1]], options[2].values[chosen[2]]);
        *data = (const uint8_t *)configuration;
        return true;
    }
    if (!all) {
        HRSRC r = FindResourceA(nullptr, MAKEINTRESOURCEA(1), (LPCSTR)RT_RCDATA);
        if (!r) return false;
        all = (const uint8_t *)LockResource(LoadResource(nullptr, r));
    }
    memcpy(&count, all, 4);
    e = (const Entry *)(all + 4);
    for (i = 0; i < count; i++)
        if (_stricmp(e[i].name, name) == 0) {
            *data = all + e[i].offset;
            *size = e[i].size;
            return true;
        }
    return false;
}

bool wants_mt32() { return chosen[1] == 1; }
