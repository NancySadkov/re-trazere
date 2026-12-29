/* Overland map: start of a game, loading and preparing the map, main loop, version box
   and the defeat when the castle of the King has fallen. */
#include "leg.h"

#define BACKGROUND_COPY 0                       /* the clean map picture in save_block_segment */

/* b63b New game: shops, the party beside its first town, no patrols and armies */
void init_overland_new_game(void)
{
    int16_t i;
    Offset visited;

    init_site_shops();
    party_mob.grid.each.x = PARTY_START_CELL_X;
    party_mob.grid.each.y = PARTY_START_CELL_Y;
    party_mob.x = party_mob.target_x = PARTY_START_X;
    party_mob.y = party_mob.target_y = PARTY_START_Y;
    party_mob.dest.each.x = NO_DESTINATION;
    party_mob.steps_left = -1;
    party_mob.wait_timer = -1;
    party_mob.strength = MOB_STRENGTH_MAX;
    for (i = 1; i <= MOBS_WITHOUT_PARTY; i++)
        (&party_mob)[i].strength = -1;
    visited = level_map_offsets[0];
    level_room_bitmaps[SWAP(visited) + DS_LEVEL_VISITED - DATA_OFFSET(level_room_bitmaps)] |= LEVEL_VISITED_ROOM_0;
}

/* b68c Shop scenes of all sites from site_type: keeps and special places have none */
void init_site_shops(void)
{
    int16_t site;
    uint8_t type, kind, *set;
    SceneByte *shop;

    rng_state = RNG_ZERO_SUBSTITUTE;
    for (site = SITE_LAST; site >= 0; site--) {
        shop = site_shops[site].shop;
        shop[0] = shop[1] = shop[2] = shop[3] = SCENE_NOT_LOADED;
        type = site_type[site];
        kind = type & SITE_TYPE_MASK;
        if (kind < SCENE_TOWN) continue;
        if (kind != SCENE_TOWN) {
            set = &village_shop_pairs[type >> 3 & VILLAGE_SHOPS_MASK];
            shop[0] = SCENE_APOTHECARY;
            shop[1] = SCENE_TAVERN;
            shop[2] = set[1];
            shop[3] = set[0];
        }
        else if (type == SITE_TYPE_TREIHADWYL) {
            shop[0] = SCENE_BLACKSMITH;
            shop[1] = SCENE_TAVERN;
            shop[2] = SCENE_ARTIFICER;
            shop[3] = SCENE_GUILD;
        }
        else {                                          /* the table holds swapped words */
            set = &town_shop_sets[type >> 2 & TOWN_SHOPS_MASK];
            shop[0] = set[1];
            shop[1] = set[0];
            shop[2] = set[3];
            shop[3] = set[2];
        }
    }
}

static void copy_words(uint16_t far *dest, uint16_t far *source, uint16_t count)
{
    do *dest++ = *source++; while (--count != 0);
}

/* b6f7 Music, WORLD.PAC (common part and the map picture for this video type, both still packed)
   and the pictures of the town screens */
void load_overland_graphics(void)
{
    uint16_t far *source;
    uint16_t far *dest = FARPTR(uint16_t, SEG_TILES, PACKED_ROADS);
    uint16_t picture_bytes = WORLD_PICTURE_BYTES;

    load_overworld_music();
    play_music(0);
    load_packed_file(name_world_pac, FARPTR(uint8_t, work_buffer_segment, 0));
    source = FARPTR(uint16_t, work_buffer_segment, 0);
    copy_words(dest, source, WORLD_COMMON_WORDS);
    source += WORLD_COMMON_WORDS;
    if (video_type == VIDEO_CGA) {
        source += WORLD_PICTURE_BYTES / 2;
        picture_bytes = WORLD_PICTURE_BYTES_CGA;
    }
    copy_words(dest + WORLD_COMMON_WORDS, source, picture_bytes >> 1);
    load_packed_file(path_spelbits_pac, (uint8_t far *)object_frames);
    load_packed_file(name_abordpc_pac, border_gfx);
    load_packed_file(name_uinv_pac, uinv_gfx);
}

/* Palette registers of the overland map */
static void set_overland_palette(void)
{
    if (video_type > VIDEO_VGA)
        set_dac_registers(0, PALETTE_COLOURS, DATA_PTR(uint8_t, OVERLAND_PALETTE_DAC));
    else if (video_type == VIDEO_VGA) {                 /* mode 0Dh uses the DAC registers 0-7 and 10h-17h */
        set_dac_registers(0, PALETTE_BLOCK, DATA_PTR(uint8_t, OVERLAND_PALETTE_DAC));
        set_dac_registers(PALETTE_HIGH_DAC, PALETTE_BLOCK, DATA_PTR(uint8_t, OVERLAND_PALETTE_DAC_HIGH));
    }
    else if (video_type >= VIDEO_EGA_FIRST)
        set_ega_registers(0, ega_overland_palette);
}

/* b765 Unpacks the map and its parts to the work buffer, keeps a clean copy of the picture and draws everything once */
void setup_overland_screen(void)
{
    int16_t plane;

    screen_mode_flags = 0;
    clear_back_buffer();
    present_full_screen();
    unpack_pac(FARPTR(uint8_t, SEG_TILES, PACKED_HITMAP), FARPTR(uint8_t, work_buffer_segment, 0));
    unpack_pac(FARPTR(uint8_t, SEG_TILES, PACKED_ROADS), FARPTR(uint8_t, work_buffer_segment, WORK_ROADS));
    unpack_pac(FARPTR(uint8_t, SEG_TILES, PACKED_OVERLAND_GFX), FARPTR(uint8_t, work_buffer_segment, WORK_SUN));
    unpack_pac(FARPTR(uint8_t, SEG_TILES, PACKED_MAP_PICTURE), FARPTR(uint8_t, SEG_BACK_BUFFER, 0));
    draw_ornate_window_with_palette(0, OVERLAND_WINDOW_Y, OVERLAND_WINDOW_WIDTH, OVERLAND_WINDOW_HEIGHT,
                                    (ColourMap *)overland_frame_colours);
    message_rows_pending = SCENE_NOT_LOADED;
    for (plane = 0; plane < SCREEN_PLANES; plane++)
        copy_words(FARPTR(uint16_t, save_block_segment, BACKGROUND_COPY + plane * (2 * OVERLAND_MAP_WORDS)),
                   FARPTR(uint16_t, SEG_BACK_BUFFER, plane * PLANE_BYTES), OVERLAND_MAP_WORDS);
    update_clock_and_sky();
    draw_site_markers();
    update_unshrine();
    draw_overland_mobs();
    build_no_road_mask();
    present_full_screen();
    set_overland_palette();
}

/* b860 WORK_NO_ROAD: ff for grid cells without roads, 0 for the others */
void build_no_road_mask(void)
{
    uint8_t far *roads = FARPTR(uint8_t, work_buffer_segment, WORK_ROADS);
    uint8_t far *mask = FARPTR(uint8_t, work_buffer_segment, WORK_NO_ROAD);
    int16_t cell;

    for (cell = 0; cell < GRID_CELLS; cell++)
        mask[cell] = roads[cell] ? 0 : NODE_BLOCKED;
}

/* b882 Enters the overland map; never returns */
void overland_main_loop(void)
{
    setup_overland_screen();
    pointer_button_state &= ~POINTER_CLICK;
    overland_frame_loop();
}

/* A click on a node of the road net is the new destination of the party; on its own cell it enters the site */
static void click_map(void)
{
    GridCell node;
    ScreenXY far *place;
    uint16_t y;

    node.xy = pick_map_node();
    if (node.xy != 0) {
        place = FARPTR(ScreenXY, work_buffer_segment, WORK_NODE_X) + (uint8_t)(node.each.y << 4 | node.each.x);
        y = place->y;
        if (SWAP(y) >= MAP_NODE_NOT_ON_MAP) {
            party_mob.dest.xy = node.xy;
            party_mob.steps_left = -1;
            if (node.xy == party_mob.grid.xy && party_mob.target_x == party_mob.x && party_mob.target_y == party_mob.y)
                party_mob.wait_timer = 1;
        }
    }
    pointer_button_state &= ~POINTER_CLICK;
}

/* b88e Endless loop of the overland map: one frame, then input until the next one is due */
void overland_frame_loop(void)
{
    int16_t plane;

    for (;;) {
        tick_countdown = OVERLAND_FRAME_TICKS;
        frame_counter++;
        for (plane = 0; plane < SCREEN_PLANES; plane++)
            copy_words(FARPTR(uint16_t, SEG_BACK_BUFFER, plane * PLANE_BYTES),
                       FARPTR(uint16_t, save_block_segment, BACKGROUND_COPY + plane * (2 * OVERLAND_MAP_WORDS)), OVERLAND_MAP_WORDS);
        draw_map_status_line(pick_map_node());
        update_clock_and_sky();
        move_overland_mobs();
        check_army_encounter();
        draw_site_markers();
        update_unshrine();
        draw_overland_mobs();
        choose_mob_orders();
        grow_garrisons();
        resolve_site_arrivals();
        dispatch_keep_patrols();
        spawn_midnight_armies();
        expire_map_messages();
        check_kingdom_fallen();
        present_full_screen();
        do {
            while (last_scancode == KEY_KP_MINUS) ;     /* pause */
            check_quit_key();
            show_version_on_v();
            if (pointer_button_state & POINTER_CLICK)
                click_map();
        } while (tick_countdown != 0);
    }
}

/* b956 Key V shows the version of the program */
void show_version_on_v(void)
{
    if (last_scancode == KEY_V)
        show_window_wait_input((TextWindow *)txt_version);
}

/* b969 The kingdom is lost when The King stays in enemy hands for 50 frames; then only loading a game or quitting is left */
void check_kingdom_fallen(void)
{
    uint8_t frames_left = game_over_countdown;

    game_over_countdown = 0;
    if (king_garrison >= 0) return;
    frames_left--;
    if (frames_left != 0) {
        if (frames_left & SIGN_BIT) frames_left = DEFEAT_COUNTDOWN;
        game_over_countdown = frames_left;
        return;
    }
    show_window_wait_input((TextWindow *)txt_kingdom_fallen);
    clear_back_buffer();
    present_full_screen();
    set_game_palette();
    do {
        game_over_countdown = FORCED_DISK_MENU;
        run_disk_menu();
    } while (game_over_countdown & SIGN_BIT);
    restart_at(AT_INVENTORY);
}
