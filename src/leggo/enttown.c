/* The way from the overland map into a town, castle or shrine;
   the town screen itself is in the town modules. */
#include "leg.h"

/* 9500 The party enters a site; if its pictures cannot be loaded it stays on the map */
void enter_town(uint16_t site)
{
    screen_mode_flags = MODE_LEFT_DUNGEON;
    current_site = site;
    if (load_site_scenes())             /* true: error */
        leave_town_to_overland();
    else
        run_town_screen();
}
