/* Garrisons and armies on the overland map: arrivals at sites, siege rounds, growth of garrisons,
   patrols of the keeps and new Evil armies; also the position of the UnShrine. */
#include "leg.h"

#define RANDOM_ARMY_DICE 3                      /* 4d6 */

/* Splits a cell number x*16+y (site_node) into grid coordinates */
static uint16_t node_to_grid(uint8_t node)
{
    return WORD(node & CELL_LOW_NIBBLE, node >> 4);
}

/* Map position of the node with this grid cell; false if the cell has no node. The position is only set there, unless always is set */
static bool8 stand_on_cell(MapMob *mob, GridXY cell, bool8 always)
{
    ScreenXY far *place = FARPTR(ScreenXY, work_buffer_segment, WORK_NODE_X) + (uint8_t)(cell.y << 4 | cell.x);
    uint16_t x = place->x, y = place->y;

    y = SWAP(y);
    if (y < MAP_NODE_NOT_ON_MAP && !always) return false;
    mob->x = mob->target_x = SWAP(x);
    mob->y = mob->target_y = y - MAP_NODE_NOT_ON_MAP;
    return true;
}

/* Puts a mob on a cell without any orders */
static bool8 place_mob(MapMob *mob, uint16_t grid)
{
    GridCell cell;

    cell.xy = grid;
    if (!stand_on_cell(mob, cell.each, false)) return false;
    mob->grid.xy = grid;
    mob->steps_left = -1;
    mob->wait_timer = -1;
    return true;
}

/* A patrol reaches a site: it joins the garrison or fights the enemy there. Returns the message */
static uint8_t *patrol_arrives(MapMob *patrol, int16_t site)
{
    SiegeRound round;
    int16_t garrison = site_garrison[site];

    if (garrison >= 0) {
        site_garrison[site] += patrol->strength;
        patrol->strength = -1;
        return msg_reinforced;
    }
    round = fight_siege_round(garrison & GARRISON_MEN_MASK, patrol->strength, patrol);
    if (round.garrison < 0) {
        site_garrison[site] = round.attackers < 0 ? 0 : round.attackers;
        patrol->strength = -1;
        return msg_liberated;
    }
    site_garrison[site] = round.garrison | GARRISON_ENEMY;
    if (round.attackers < 0) site_aid_requested[site] = 1;
    msg_men_repulsed[2] = keep_sites[(patrol - patrol_mobs) >> 1] + SITE_NAME_WORD;
    return msg_men_repulsed;
}

/* An Evil army fights the garrison of a site */
static uint8_t *army_attacks(MapMob *army, int16_t site)
{
    SiegeRound round = fight_siege_round(site_garrison[site], army->strength, army);
    uint8_t *message = msg_repels_attack;
    uint8_t men;

    if (round.attackers_destroyed && round.garrison < 0) round.garrison = 0;
    if (round.garrison < 0) {
        men = LOW(round.attackers) >> 1;
        if ((site_type[site] & SITE_TYPE_MASK) != SITE_TYPE_KEEP) men >>= 1;
        site_aid_requested[site] = 1;
        round.garrison = GARRISON_ENEMY | men;
        message = msg_site_falls;
    }
    site_garrison[site] = round.garrison;
    if (round.attackers & SIGN_BIT) message = msg_destroys_hordes;
    return message;
}

/* ba8b Counts down the wait timers; a mob whose time is over acts on the site at its cell */
void resolve_site_arrivals(void)
{
    MapMob *mob = &party_mob;
    uint8_t *message;
    uint8_t node;
    int16_t i, site;
    GridCell cell;

    for (i = 0; i < MOB_COUNT; i++, mob++) {
        if (mob->strength < 0 || mob->wait_timer < 0) continue;
        if (--mob->wait_timer >= 0) continue;
        node = (uint8_t)(mob->grid.each.x << 4 | mob->grid.each.y);
        site = mob == &party_mob ? SITE_LAST : SITE_LAST_GARRISON;
        while (site >= 0 && site_node[site] != node) site--;
        if (site < 0) continue;
        if (mob == &party_mob) {
            if (site_garrison[site] < 0) continue;
            cell.xy = node_to_grid(node);
            stand_on_cell(mob, cell.each, true);    /* not checked: the UnShrine that has left the map is at 0,-3 */
            enter_town(site);
            return;
        }
        if (mob < army_mobs)
            message = patrol_arrives(mob, site);
        else {
            if (site_garrison[site] < 0) continue;
            message = army_attacks(mob, site);
        }
        if (message != msg_men_repulsed) message[0] = (uint8_t)(site + SITE_NAME_WORD);
        post_map_message(message);
    }
}

/* bc04 One round: the garrison loses attackers + d6, the attackers a quarter of the garrison + d6 */
SiegeRound fight_siege_round(int16_t garrison, int16_t attackers, MapMob *mob)
{
    SiegeRound round;
    uint16_t attackers_lost;

    mob->wait_timer = SIEGE_ROUND_FRAMES;
    attackers_lost = ((uint16_t)garrison >> 2) + roll_n_plus_one_d6(0);
    round.garrison = garrison - (roll_n_plus_one_d6(0) + attackers);
    round.attackers = attackers - attackers_lost;
    if (round.attackers < 0) round.attackers = -1;
    mob->strength = (int8_t)round.attackers;
    round.attackers_destroyed = round.attackers < 0;
    return round;
}

/* bc2b Side of the map where the UnShrine appears today */
uint16_t roll_unshrine_direction(void)
{
    return roll_unshrine_for_day(day_of_month);
}

/* bc2e Side 0-3 (N, E, S, W) for a day; repeatable within a session */
uint16_t roll_unshrine_for_day(uint8_t day)
{
    uint8_t steps = (uint8_t)((day ^ (uint8_t)(day << 3)) + session_random_seed);
    uint16_t number;

    room_rng_state = steps;
    do number = seeded_random_byte(); while (steps-- != 0);
    return number & 3;
}

/* bc4f Draws the UnShrine: phases 0-7 appear, 7 stays, ff07-ff00 fade away */
void update_unshrine(void)
{
    uint16_t x, y;
    uint8_t phase, frame;
    ScreenXY far *place;

    if (unshrine_phase == 0) {
        unshrine_node = unshrine_corner_nodes[roll_unshrine_direction()];
        post_map_message_raw((char *)txt_unshrine_manifests);
    }
    phase = LOW(unshrine_phase);
    if (unshrine_phase & SIGN_BIT_WORD) {
        if (phase & SIGN_BIT) {
            unshrine_node = 0;
            return;
        }
        unshrine_phase -= 2;                            /* with the increment below: one step back */
    }
    frame = 7;
    if (phase <= 7) {
        unshrine_phase++;
        frame = phase;
    }
    place = FARPTR(ScreenXY, work_buffer_segment, WORK_NODE_X) + (uint8_t)(unshrine_node << 4 | unshrine_node >> 4);
    y = place->y;
    y = SWAP(y);
    if (y < MAP_NODE_NOT_ON_MAP) return;
    x = place->x;
    blit4_masked((uint8_t)(y - MAP_NODE_NOT_ON_MAP - 8), SWAP(x) - 7, 1, UNSHRINE_PICTURE_ROWS,
                 FARPTR(uint8_t, work_buffer_segment, WORK_UNSHRINE_PICTURES + frame * UNSHRINE_PICTURE_BYTES));
}

/* bccb Every 256 frames: 3d6 more men for enemy sites and keeps below their limit; towns only ask for aid at times.
   Patrols and armies get reinforcements too. */
void grow_garrisons(void)
{
    int16_t site, i;
    uint16_t men, enemy;
    uint8_t type;
    uint8_t strength, growth;
    MapMob *mob;

    if (frame_counter != 0) return;
    for (site = SITE_LAST_GARRISON; site >= 0; site--) {
        men = roll_n_plus_one_d6(2);
        enemy = site_garrison[site] & GARRISON_ENEMY;
        men += site_garrison[site] & GARRISON_MEN_MASK;
        type = site_type[site] & SITE_TYPE_MASK;
        if (men >= garrison_cap[type]) continue;
        if (enemy) {
            if (type == SITE_TYPE_KEEP) site_aid_requested[site] = 1;
        }
        else if (type != SITE_TYPE_KEEP) {
            if ((random_byte() & 3) == 0) site_aid_requested[site] = 1;
            continue;
        }
        site_garrison[site] = men | enemy;
    }
    mob = patrol_mobs;
    for (i = 0; i < MOBS_WITHOUT_PARTY; i++, mob++) {
        growth = (uint8_t)roll_n_plus_one_d6(0);
        if (mob->strength < 0) continue;
        if (mob < army_mobs) growth <<= 1;
        strength = mob->strength + growth;
        mob->strength = strength & SIGN_BIT ? MOB_STRENGTH_MAX : strength;
    }
}

/* First site on the list of a keep that asks for aid, -1 if there is none */
static int16_t find_site_in_need(int16_t keep)
{
    SiteByte *list = &keep_aid_priority[keep * 8];
    int16_t i;

    for (i = 0; i < 8; i++) {
        if (list[i] & SIGN_BIT) break;
        if (site_aid_requested[list[i]]) return list[i];
    }
    return -1;
}

/* Men a keep should send to a site */
static uint16_t men_needed(int16_t site)
{
    uint16_t limit, men = site_garrison[site];

    if (men & GARRISON_ENEMY)
        return ((men & GARRISON_MEN_MASK) >> 1) + PATROL_EXTRA_MEN;
    limit = garrison_cap[site_type[site] & SITE_TYPE_MASK];
    if (limit >= GARRISON_TARGET_LIMIT) limit = GARRISON_TARGET_KEEP;
    return limit < men ? 1 : limit - men;
}

/* bd58 Every 64 frames each free keep with an unused patrol sends one to the first site that needs aid */
void dispatch_keep_patrols(void)
{
    int16_t keep, home, target;
    uint16_t men, men_left;
    MapMob *patrol;

    if (frame_counter & DISPATCH_FRAME_MASK) return;
    for (keep = 3; keep >= 0; keep--) {
        home = keep_sites[keep];
        if (site_garrison[home] < 0) continue;
        patrol = &patrol_mobs[keep * 2];
        if (patrol->strength >= 0) patrol++;
        if (patrol->strength >= 0) continue;
        target = find_site_in_need(keep);
        if (target < 0) continue;
        patrol->dest.xy = node_to_grid(site_node[target]);
        place_mob(patrol, node_to_grid(site_node[home]));
        men = men_needed(target);
        if (men > (uint16_t)site_garrison[home]) {      /* too few: send all of them and ask for aid */
            site_aid_requested[home] = 1;
            men = site_garrison[home];
            if (men == 0) continue;
        }
        men_left = site_garrison[home] - men;
        site_garrison[home] = men_left;
        patrol->strength = (int8_t)men;
        site_aid_requested[target] = 0;
    }
}

/* be8e First unused record of the Evil armies */
FreeArmySlot find_free_army_slot(void)
{
    FreeArmySlot free;

    free.army = army_mobs;
    free.none_free = false;
    for (free.slot = 0; free.slot < ARMY_COUNT; free.slot++, free.army++)
        if (free.army->strength < 0) break;
    if (free.slot == ARMY_COUNT) {
        free.slot = COUNT_NONE ^ ARMY_COUNT - 1;                         /* a negative number */
        free.none_free = true;
    }
    free.is_first = free.slot == 0;
    return free;
}

/* bea4 During the hour after midnight, every 32 frames: two or three attempts to send out new armies.
   An hour has 30 frames, so a midnight can pass without any. */
void spawn_midnight_armies(void)
{
    uint8_t nothing_spawned = BYTE_MAX;
    int16_t rounds;

    if (game_hour != 0 || frame_counter & SPAWN_FRAME_MASK) return;
    for (rounds = find_free_army_slot().is_first ? 3 : 2; rounds > 0; rounds--)
        nothing_spawned = spawn_evil_armies(nothing_spawned, work_buffer_segment);
    if (!(nothing_spawned & SIGN_BIT))
        post_map_message_raw((char *)msg_midnight_evil);
}

/* bee5 Garrisons of enemy sites march out by chance, then one army appears at a random node of the map.
   Returns 0 if an army was made, else nothing_spawned. work_segment is always work_buffer_segment. */
uint8_t spawn_evil_armies(uint8_t nothing_spawned, Segment work_segment)
{
    FreeArmySlot free;
    int16_t site;
    uint16_t men;
    uint8_t cell;

    free = find_free_army_slot();
    if (free.none_free) return nothing_spawned;
    for (site = SITE_LAST_SPAWN; site >= 0; site--) {
        if (site_garrison[site] >= 0) continue;
        men = site_garrison[site] & GARRISON_MEN_MASK;
        if (men < random_byte()) continue;
        site_garrison[site] = GARRISON_ENEMY;           /* still held, but empty */
        site_aid_requested[site] = 1;
        men = (men >> 1) + evil_level * free.slot;
        men += roll_three_d6();
        free.army->strength = men >= MOB_STRENGTH_MAX + 1 ? MOB_STRENGTH_MAX : men;
        place_mob(free.army, node_to_grid(site_node[site]));
        free.army->dest.each.x = NO_DESTINATION;
        nothing_spawned = 0;
        free = find_free_army_slot();
        if (free.none_free) return nothing_spawned;
    }
    cell = random_byte();
    if (!place_mob(free.army, WORD(cell >> 4, cell & CELL_LOW_NIBBLE))) return nothing_spawned;
    free.army->dest.each.x = NO_DESTINATION;
    /* original: not limited, 80h and more would mean an inactive army */
    free.army->strength = (int8_t)(evil_level * free.slot + roll_n_plus_one_d6(RANDOM_ARMY_DICE) + evil_base);
    return 0;
}
