/* Overland map: messages and status line, pointer to node, drawing of sites, units and sky, meeting an Evil army */
#include "leg.h"

#define POSITION_IN_TEXT 0                      /* the text starts with TXT_CURSOR */
#define map_mobs         (&party_mob)           /* party, patrols and armies as one array */
#define draw_list        shop_stock             /* high byte unit number, low byte y */
#define FIRST_ARMY       9
#define work_bytes(offset) FARPTR(uint8_t, work_buffer_segment, (offset))

/* Moves the shown lines up by one text row; the oldest of three is overwritten */
static void scroll_messages(uint8_t lines_minus_1)
{
    uint16_t far *source, far *dest;
    Offset offset;
    int16_t plane, row, rows, i;

    if (lines_minus_1 >= OVERLAND_MSG_LINES) lines_minus_1 = OVERLAND_MSG_LINES - 1;
    rows = 8 * (lines_minus_1 + 1);
    offset = OVERLAND_MSG_TEXT - lines_minus_1 * TEXT_ROW_BYTES;
    for (plane = 0; plane < SCREEN_PLANES; plane++, offset += PLANE_BYTES) {
        source = FARPTR(uint16_t, SEG_BACK_BUFFER, offset);
        dest = FARPTR(uint16_t, SEG_BACK_BUFFER, offset - TEXT_ROW_BYTES);
        for (row = 0; row < rows; row++) {
            for (i = 0; i < OVERLAND_MSG_WORDS; i++) *dest++ = *source++;
            source++;
            dest++;
        }
    }
}

/* Makes room for a new line and sets its colours */
static void begin_map_message(void)
{
    if (!(message_rows_pending & SIGN_BIT)) scroll_messages(message_rows_pending);
    message_rows_pending++;
    if (message_rows_pending > OVERLAND_MSG_LINES) message_rows_pending = OVERLAND_MSG_LINES;
    text_colour = OVERLAND_MSG_COLOUR;
    text_background_colour = OVERLAND_MSG_PAPER;
    if (message_rows_pending == 0) message_timer = MSG_FIRST_FRAMES;
}

/* b9b2 Adds a line of plain text to the messages of the map */
void post_map_message_raw(char *text)
{
    begin_map_message();
    print_control_string((uint8_t *)text, OVERLAND_MSG_TEXT);
}

/* b9b6 Adds a line made of word numbers to the messages of the map */
void post_map_message(uint8_t *message)
{
    begin_map_message();
    print_message(OVERLAND_MSG_WIDTH_LAST, message, OVERLAND_MSG_TEXT);
}

/* ba54 Removes the oldest message line when its time is over */
void expire_map_messages(void)
{
    uint8_t lines_minus_1 = message_rows_pending;

    if (lines_minus_1 & SIGN_BIT) return;
    if (message_timer-- != 0) return;
    message_rows_pending--;
    message_timer = MSG_NEXT_FRAMES;
    fill_rect(8, (uint8_t)(OVERLAND_MSG_BOTTOM_Y - 8 * lines_minus_1), OVERLAND_MSG_WIDTH, 8, OVERLAND_MSG_PAPER);
}

/* Battle against an Evil army: its strength, level and pictures, and a random place in the wilderness */
static void prepare_field_battle(MapMob *army, uint16_t slot)
{
    int16_t i;

    monster_reserve = (uint8_t)army->strength;
    monster_level = (uint8_t)(calc_party_level().average + slot);
    dungeon_index = DUNGEON_FIELD_BATTLE;
    dungeon_level = 0;
    room_map_x = (random_byte() & 7) + BATTLE_ROOM_FIRST;
    room_map_y = (random_byte() & 7) + BATTLE_ROOM_FIRST;
    room_entry_cell.x = BATTLE_ENTRY_CELL;
    room_entry_cell.y = 0;
    for (i = 0; i < 4; i++)
        monster_sprite_files[i] = army_monster_sets[slot * 4 + i];
    for (i = 0; i < MAP_LEVEL_CELLS; i++)
        level_room_map[i] = EMPTY_SQUARE;
}

/* c43e The moving party meets an Evil army: scene of the enemy banner (hide or fight), then back to the map */
void check_army_encounter(void)
{
    NearbyArmy near_army = find_nearby_army();
    uint8_t strength;

    if (!near_army.found) return;
    prepare_field_battle(near_army.army, ARMY_COUNT - near_army.slots_left);
    if (!load_enemy_banner_scene()) {
        screen_mode_flags = MODE_LEFT_DUNGEON | MODE_SAVE_FORBIDDEN;
        run_town_screen();
    }
    near_army = find_nearby_army();
    strength = LOW(monster_reserve);                    /* what is left of the army */
    if (monster_reserve & SIGN_BIT_WORD) {
        if (strength < RESERVE_SPENT) strength = MOB_STRENGTH_MAX;
        else strength = RESERVE_SPENT;
    }
    else if (strength > MOB_STRENGTH_MAX) strength = MOB_STRENGTH_MAX;
    near_army.army->strength = strength;
    party_mob.steps_left = -1;
    party_mob.dest = party_mob.grid;
    party_mob.target_x = party_mob.x;
    party_mob.target_y = party_mob.y;
    restart_at(AT_OVERLAND);
}

/* c4e7 First Evil army less than 3 pixels away from the moving party */
NearbyArmy find_nearby_army(void)
{
    NearbyArmy result;
    uint16_t columns, rows;

    result.party = &party_mob;
    result.army = army_mobs;
    result.slots_left = ARMY_COUNT;
    result.found = false;
    if (party_mob.x == party_mob.target_x && party_mob.y == party_mob.target_y) return result;
    for (; result.slots_left > 0; result.slots_left--, result.army++) {
        if (result.army->strength < 0) continue;
        columns = result.army->x < party_mob.x ? party_mob.x - result.army->x : result.army->x - party_mob.x;
        rows = result.army->y < party_mob.y ? party_mob.y - result.army->y : result.army->y - party_mob.y;
        if ((uint16_t)(columns + rows) < ENCOUNTER_DISTANCE) {
            result.found = true;
            return result;
        }
    }
    result.slots_left = 1;
    return result;
}

/* c52c Marker of every site: normal or The King, own or enemy */
void draw_site_markers(void)
{
    int16_t site;
    Offset image;

    for (site = SITE_LAST_GARRISON; site >= 0; site--) {
        image = WORK_SITE_MARKERS;
        if (site_type[site] == 0) image += MARKER_BYTES;
        if (site_garrison[site] < 0) image += ENEMY_MARKER_STEP;
        blit4_masked((uint8_t)(site_marker_xy[site].y - 3), site_marker_xy[site].x, 1, 3, work_bytes(image));
    }
}

/* Weekday, day, month and year in the status line */
static void draw_date_line(void)
{
    date_line_weekday = weekday + WEEKDAY_NAME_WORD;
    date_line_suffix = day_suffix_index[day_of_month] + W_ST;
    date_line_day = day_of_month + 1;
    date_line_month = game_month + W_DJINUARY;
    date_line_year = game_year + YEAR_BASE;
    print_message(OVERLAND_MSG_WIDTH_LAST, msg_date, POSITION_IN_TEXT);
}

/* c5a8 Bottom line of the map: name and defence of the site under the pointer (node x, y in the low and high byte), else the date */
void draw_map_status_line(uint16_t node)
{
    uint8_t cell = (uint8_t)(LOW(node) << 4 | HIGH(node));
    int16_t site;
    int16_t garrison;

    if (cell == 0) {
        draw_date_line();
        return;
    }
    for (site = SITE_LAST; site >= 0; site--)
        if (site_node[site] == cell) break;
    status_line_site = (uint8_t)(site + SITE_NAME_WORD); /* the word before the first site for other nodes */
    status_line_dash = TXT_END;
    if (site >= 0 && site_garrison[site] != 0) {
        garrison = site_garrison[site];
        status_line_dash = WORD_DASH;
        if (garrison < 0) {
            status_line_word1 = W_ENEMY;
            status_line_word2 = W_OCCUPIED;
        }
        else {
            if (garrison < GARRISON_LIGHTLY) status_line_word1 = W_BARELY;
            else if (garrison < GARRISON_WELL) status_line_word1 = W_LIGHTLY;
            else if (garrison < GARRISON_HEAVILY) status_line_word1 = W_WELL;
            else status_line_word1 = W_HEAVILY;
            status_line_word2 = W_DEFENDED;
        }
    }
    print_message(OVERLAND_MSG_WIDTH_LAST, msg_site_status, POSITION_IN_TEXT);
}

/* c618 Node of the road net under the pointer, 0 if none. A hidden picture holds its grid x in the
   even pixel and its y in the odd one */
uint16_t pick_map_node(void)
{
    uint16_t y = pointer_y, x, mask;
    uint16_t far *planes;
    uint8_t node_x;

    if (y >= HITMAP_BOTTOM || y < HITMAP_TOP) return 0;
    x = pointer_x & ~1;
    planes = FARPTR(uint16_t, work_buffer_segment, (y - HITMAP_TOP) * HITMAP_ROW_BYTES + (x >> 1 & HITMAP_BLOCK_MASK));
    mask = bit_masks_word[x & WORD_BITS - 1 ^ WORD_BITS - 1];
    node_x = read_hitmap_pixel(mask, planes);
    return WORD(read_hitmap_pixel(mask >> 1, planes), node_x);
}

/* c667 Colour of one pixel of the hidden picture, four words of 16 pixels */
uint8_t read_hitmap_pixel(uint16_t pixel_mask, uint16_t far *planes)
{
    uint8_t colour = 0;

    pixel_mask = SWAP(pixel_mask);
    if (planes[0] & pixel_mask) colour += 1;
    if (planes[1] & pixel_mask) colour += 2;
    if (planes[2] & pixel_mask) colour += 4;
    if (planes[3] & pixel_mask) colour += 8;
    return colour;
}

/* c68d Draws the party, patrols and armies, the upper ones first */
void draw_overland_mobs(void)
{
    MapMob *mob;
    Offset image;
    uint16_t count = 0, i;
    uint8_t unit;

    for (i = 0; i < MOB_COUNT; i++)
        if (map_mobs[i].strength >= 0)
            draw_list[count++] = WORD(i, map_mobs[i].y);
    draw_list_count = count - 1;
    sort_draw_list();
    for (i = 0; i < count; i++) {
        unit = HIGH(draw_list[i]);
        if (unit == 0)
            image = WORK_PARTY_PICTURES;
        else if (unit < FIRST_ARMY)
            image = WORK_PATROL_PICTURES + (unit - 1 >> 1) * MOB_PICTURE_BYTES;
        else
            image = WORK_ARMY_PICTURES + (unit - FIRST_ARMY) * MOB_PICTURE_BYTES;
        mob = &map_mobs[unit];
        blit4_masked((uint8_t)(mob->y - MOB_PICTURE_DY), mob->x - 7, LOW(MOB_PICTURE_DIMS), HIGH(MOB_PICTURE_DIMS), work_bytes(image));
    }
}

static void draw_sky_picture(uint16_t pictures, uint8_t frame, uint8_t column)
{
    blit4_opaque(LOW(SKY_PART_DIMS), HIGH(SKY_PART_DIMS), work_bytes(pictures + frame * SKY_FRAME_BYTES), SKY_BAR_OFFSET + column);
}

/* c712 Two minutes later: sun or moon moves over the map; at 6 and 18 o'clock both are seen */
void update_clock_and_sky(void)
{
    uint8_t column;

    advance_clock(2);
    ambient_anim_frame = (random_byte() & SKY_FLICKER_STEPS) + 1 + ambient_anim_frame & SKY_FLICKER_MASK;
    column = (uint8_t)((game_hour + SUNRISE_HOUR) % (HOURS_PER_DAY / 2) * 2);
    draw_sky_body(ambient_anim_frame, column);
    if (column != 0) return;
    if (game_hour == SUNRISE_HOUR)
        draw_sky_picture(WORK_MOON, ambient_anim_frame >> 2, SKY_LEFT_COLUMNS);
    else
        draw_sky_picture(WORK_SUN, ambient_anim_frame, SKY_LEFT_COLUMNS);
}

/* c752 The sun from 6 to 17 o'clock, else the moon with every fourth frame */
void draw_sky_body(uint8_t flicker_frame, uint8_t column)
{
    if (game_hour < SUNRISE_HOUR || game_hour >= SUNSET_HOUR)
        draw_sky_picture(WORK_MOON, flicker_frame >> 2, column);
    else
        draw_sky_picture(WORK_SUN, flicker_frame, column);
}

/* c785 Lets minutes pass */
void advance_clock(uint16_t minutes)
{
    minutes += game_minute;
    while (minutes >= MINUTES_PER_HOUR) {
        minutes -= MINUTES_PER_HOUR;
        advance_hour();
    }
    game_minute = LOW(minutes);
}

/* c7a5 Next hour, day, month and year; the UnShrine comes on Beamday at midnight and leaves at 7 o'clock,
   Evil grows with every month */
void advance_hour(void)
{
    game_hour++;
    if (game_hour == UNSHRINE_HOUR && weekday == DAY_BEAMDAY)
        unshrine_phase = UNSHRINE_FADING;
    if (game_hour < HOURS_PER_DAY) return;
    game_hour = 0;
    day_of_month++;
    weekday++;
    if (weekday == DAY_BEAMDAY) unshrine_phase = 0;
    if (weekday > DAY_BEAMDAY) weekday = DAY_MOONDY;
    if (day_of_month < days_in_month[game_month]) return;
    if (evil_level < EVIL_LEVEL_MAX) evil_level++;
    if (evil_base < EVIL_BASE_LIMIT) evil_base += EVIL_BASE_STEP;
    day_of_month = 0;
    game_month++;
    if (game_month < MONTHS_PER_YEAR) return;
    game_month = 0;
    game_year++;
}
