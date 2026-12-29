/* Movement of the party, patrols and armies on the overland map: choice of a destination,
   shortest route over the road grid, steps from node to node and pixel by pixel. */
#include "leg.h"

#define ROUTE_FAILED 0xff
#define QUEUE_END    0xff
#define DIRECTION_BITS 3                    /* of a step in MapMob.route */
#define work_bytes(offset) FARPTR(uint8_t, work_buffer_segment, (offset))

static uint8_t cell_number(GridCell cell)
{
    return (uint8_t)(cell.each.y << 4 | cell.each.x);
}

/* The King is only attacked when all other sites are in enemy hands */
static bool8 is_target_allowed(int16_t site)
{
    int16_t other;

    if (site_garrison[site] < 0) return false;
    if (site == SITE_LAST_GARRISON)
        for (other = SITE_LAST_SPAWN; other >= 0; other--)
            if (site_garrison[other] >= 0) return false;
    return true;
}

/* bfea Orders for all units that stand still: next step of the route, a route to the destination,
   or (not for the party) a random destination */
void choose_mob_orders(void)
{
    MapMob *mob = &party_mob;
    int16_t i, site;
    uint8_t node;

    for (i = 0; i < MOB_COUNT; i++, mob++) {
        if (mob->strength < 0 || mob->target_x != mob->x || mob->target_y != mob->y || mob->wait_timer >= 0)
            continue;
        if (mob->steps_left >= 0)
            step_mob_route(mob);
        else if (!(mob->dest.each.x & SIGN_BIT) && mob->grid.xy != mob->dest.xy)
            find_mob_route(mob);
        else {
            mob->dest.each.x = NO_DESTINATION;
            if (mob == &party_mob) continue;
            site = random_byte() & SITE_ROLL_MASK;
            if (site >= SITE_ROLL_LIMIT || !is_target_allowed(site)) continue;
            node = site_node[site];
            mob->dest.xy = WORD(node & CELL_LOW_NIBBLE, node >> 4);
        }
    }
}

/* Moves the 16 three-bit directions of a route up by one, new_direction becomes the last */
static void shift_route(MapMob *mob, uint8_t new_direction)
{
    mob->route[0] = mob->route[0] << DIRECTION_BITS | mob->route[1] >> WORD_BITS - DIRECTION_BITS;
    mob->route[1] = mob->route[1] << DIRECTION_BITS | mob->route[2] >> WORD_BITS - DIRECTION_BITS;
    mob->route[2] = mob->route[2] << DIRECTION_BITS | new_direction;
}

/* Starts the walk to the next node; the speed follows from the distance and the horses of the party */
static void commit_route_step(MapMob *mob, GridCell cell)
{
    ScreenXY far *place = FARPTR(ScreenXY, work_buffer_segment, WORK_NODE_X) + cell_number(cell);
    uint16_t coordinate, distance, shorter, columns, rows;

    mob->grid = cell;
    coordinate = place->x;
    mob->target_x = SWAP(coordinate);
    coordinate = place->y;
    mob->target_y = SWAP(coordinate) - MAP_NODE_NOT_ON_MAP;
    shift_route(mob, 0);
    mob->steps_left--;

    columns = mob->x - mob->target_x;
    if (columns & SIGN_BIT_WORD) columns = -columns;
    rows = mob->y - mob->target_y;
    if (rows & SIGN_BIT_WORD) rows = -rows;
    distance = columns < rows ? rows : columns;
    shorter = columns < rows ? columns : rows;
    distance -= (uint16_t)(shorter + 2) >> 2;
    if (mob == &party_mob)
        switch (steed_type) {
        case STEED_NAG:     break;
        case STEED_NONE:    distance = (uint16_t)(3 * distance + 2) >> 1 >> 1; break;
        case STEED_CHARGER: distance = (uint16_t)(3 * distance + 2) >> 1; break;
        default:            distance *= 2; break;
        }
    mob->speed = LOW(distance);
}

/* The unit stops at the site and goes on with resolve_site_arrivals; the message names the site */
static void arrive_at_site(MapMob *mob, GridCell cell, uint8_t *message, uint8_t *name, uint8_t site)
{
    *name = (uint8_t)(site + SITE_NAME_WORD);
    post_map_message(message);
    mob->dest.each.x = NO_DESTINATION;
    mob->steps_left = 0;
    commit_route_step(mob, cell);
}

static void patrol_arrives(MapMob *patrol, GridCell cell, uint8_t site)
{
    patrol->wait_timer = SIEGE_ROUND_FRAMES;
    msg_men_reach[2] = keep_sites[(patrol - patrol_mobs) >> 1] + SITE_NAME_WORD;
    arrive_at_site(patrol, cell, msg_men_reach, &msg_men_reach[4], site);
}

/* Next node of the route is a site of the kingdom: patrols and the party pass it unless it is their destination */
static void reach_friendly_site(MapMob *mob, GridCell cell, uint8_t site)
{
    if (mob >= army_mobs) {
        if (mob->dest.xy != cell.xy && find_mob_route_avoiding(cell_number(cell), mob) == 0)
            return;                                     /* the army goes round the site */
        mob->wait_timer = SIEGE_ROUND_FRAMES;
        arrive_at_site(mob, cell, msg_under_siege, &msg_under_siege[0], site);
    }
    else if (mob->dest.xy != cell.xy)
        commit_route_step(mob, cell);
    else if (mob == &party_mob) {
        mob->wait_timer = PARTY_ARRIVAL_FRAMES - 8 * steed_type;
        arrive_at_site(mob, cell, msg_approaching, &msg_approaching[1], site);
    }
    else
        patrol_arrives(mob, cell, site);
}

/* Next node of the route is an enemy site: armies take men along, patrols attack, the party cannot pass */
static void reach_enemy_site(MapMob *mob, GridCell cell, uint8_t site)
{
    uint16_t men;
    uint8_t strength;

    if (mob >= army_mobs) {
        mob->wait_timer = TAKEOVER_FRAMES;
        men = (site_garrison[site] & GARRISON_MEN_MASK) >> 2;
        site_garrison[site] = men | GARRISON_ENEMY;
        strength = LOW(men) + mob->strength;
        mob->strength = strength & SIGN_BIT ? MOB_STRENGTH_MAX : strength;
        commit_route_step(mob, cell);
        return;
    }
    if (mob->dest.xy != cell.xy) {
        if (find_mob_route_avoiding(cell_number(cell), mob) == 0) return;
        /* original bug: the failed search leaves its random first direction in the register of the site number,
           the message then names one of the sites 0-7. The direction is the last number of random_byte. */
        site = rng_state & DIRECTION_MASK;
    }
    if (mob == &party_mob) {
        mob->dest.each.x = NO_DESTINATION;
        mob->steps_left = -1;
    }
    else
        patrol_arrives(mob, cell, site);
}

/* c084 Next step of a stored route; sites on the way have their own rules */
void step_mob_route(MapMob *mob)
{
    uint8_t direction = (uint8_t)(mob->route[0] >> WORD_BITS - DIRECTION_BITS);
    uint8_t node;
    GridCell cell;
    int16_t site;

    cell.each.x = mob->grid.each.x + grid_step_x[direction];
    cell.each.y = mob->grid.each.y + grid_step_y[direction];
    node = (uint8_t)(cell.each.x << 4 | cell.each.y);
    for (site = SITE_LAST; site >= 0; site--)
        if (site_node[site] == node) break;
    if (site < 0)
        commit_route_step(mob, cell);
    else if (site_garrison[site] < 0)
        reach_enemy_site(mob, cell, (uint8_t)site);
    else
        reach_friendly_site(mob, cell, (uint8_t)site);
}

/* c26f Route to the destination over all roads. Cell 0 (not a node) is the one to avoid */
uint8_t find_mob_route(MapMob *mob)
{
    return find_mob_route_avoiding(0, mob);
}

/* The search left in each cell the direction to the destination: collects up to 16 steps from the cell of the mob */
static void store_route(MapMob *mob, uint8_t cell, uint8_t steps_minus_1)
{
    uint8_t far *visited = work_bytes(WORK_VISITED);
    int16_t i;
    uint8_t direction;

    if (steps_minus_1 >= MOB_ROUTE_MAX + 1) steps_minus_1 = MOB_ROUTE_MAX;
    mob->steps_left = steps_minus_1;
    mob->route[0] = mob->route[1] = mob->route[2] = 0;
    for (i = 0; i <= steps_minus_1; i++) {
        direction = visited[cell] & DIRECTION_MASK;
        shift_route(mob, direction);
        cell += grid_step_index[direction];
    }
    for (; i < MOB_ROUTE_MAX + 1; i++)
        shift_route(mob, 0);
}

/* c271 Breadth-first search from the destination back to the unit, not through avoid_cell.
   Returns 0 and the route in the record, or ROUTE_FAILED. The party prefers straight steps,
   all others start with a random direction. */
uint8_t find_mob_route_avoiding(uint8_t avoid_cell, MapMob *mob)
{
    uint16_t far *visited = FARPTR(uint16_t, work_buffer_segment, WORK_VISITED);
    uint16_t far *no_road = FARPTR(uint16_t, work_buffer_segment, WORK_NO_ROAD);
    uint16_t far *cells;
    Offset queue = WORK_QUEUE_A, next_queue = WORK_QUEUE_B, tail;
    uint16_t i;
    uint8_t goal, first_direction, distance;
    RouteExpansion result;

    route_mob_offset = (uint8_t *)mob - (uint8_t *)&party_mob;
    for (i = 0; i < GRID_WORDS; i++)
        visited[i] = no_road[i];
    ((uint8_t far *)visited)[avoid_cell] = NODE_BLOCKED;
    goal = cell_number(mob->grid);
    cells = FARPTR(uint16_t, work_buffer_segment, queue);
    cells[0] = mob->dest.xy;
    *(uint8_t far *)&cells[1] = QUEUE_END;
    first_direction = 0;
    if (route_mob_offset != 0) first_direction = random_byte() & DIRECTION_MASK;

    for (distance = 0; ; distance++) {
        cells = FARPTR(uint16_t, work_buffer_segment, queue);
        tail = next_queue;
        for (; !(*cells & SIGN_BIT); cells++) {
            result = expand_route_node(*cells, goal, first_direction, 0, FARPTR(uint16_t, work_buffer_segment, tail));
            tail = result.queue_tail;
            if (result.goal_reached) {
                store_route(mob, goal, distance);
                return 0;
            }
        }
        *work_bytes(tail) = QUEUE_END;
        if (tail == next_queue) return ROUTE_FAILED;    /* no new cells */
        next_queue = queue;
        queue = queue == WORK_QUEUE_A ? WORK_QUEUE_B : WORK_QUEUE_A;
    }
}

/* c359 Marks the unvisited neighbours of a cell with the way back and appends them to the queue.
   The argument zero is only the high byte of a register in the original. */
RouteExpansion expand_route_node(uint16_t cell, uint8_t goal_cell, uint8_t first_direction, uint8_t zero, uint16_t far *queue_tail)
{
    RouteExpansion result;
    GridCell from, to;
    uint8_t turn = first_direction, direction, number;
    uint8_t far *visited = work_bytes(WORK_VISITED);
    uint8_t roads;

    from.xy = cell;
    roads = work_bytes(WORK_ROADS)[cell_number(from)];
    result.goal_reached = false;
    do {
        direction = turn;
        if (route_mob_offset == 0) {                    /* party: 0 2 4 6 1 3 5 7 */
            direction <<= 1;
            if (direction >= 8) direction++;
        }
        direction &= DIRECTION_MASK;
        turn = turn + 1 & DIRECTION_MASK;
        if (!(bit_masks_byte[direction] & roads)) continue;
        to.each.x = from.each.x + grid_step_x[direction];
        to.each.y = from.each.y + grid_step_y[direction];
        if (to.each.x >= GRID_SIZE || to.each.y >= GRID_SIZE) continue;
        *queue_tail = to.xy;                            /* stays only if the cell is new */
        number = cell_number(to);
        if (visited[number] != 0) continue;
        visited[number] = direction ^ ROUTE_VISITED_BACK;
        queue_tail++;
        if (number == goal_cell) {
            result.goal_reached = true;
            break;
        }
    } while (turn != first_direction);
    result.queue_tail = OFFSET_IN(work_buffer_segment, queue_tail);
    return result;
}

/* c3dd Moves every unit by at most one pixel towards its target, speed/32 pixels per frame */
void move_overland_mobs(void)
{
    MapMob *mob = &party_mob;
    uint16_t x, target_x, smaller;
    uint8_t accumulator;
    TargetDirection step;
    int16_t i;

    for (i = 0; i < MOB_COUNT; i++, mob++) {
        if (mob->strength < 0) continue;
        accumulator = mob->move_accumulator;
        mob->move_accumulator = accumulator - mob->speed & MOB_ACCUMULATOR_MASK;
        if (accumulator >= mob->speed) continue;
        x = mob->x;
        target_x = mob->target_x;
        if (HIGH(x | target_x)) {                       /* direction_to_target takes bytes */
            smaller = x < target_x ? x : target_x;
            x -= smaller;
            target_x -= smaller;
        }
        step = direction_to_target(WORD(mob->y, x), WORD(mob->target_y, target_x));
        if (step.same_cell) continue;
        mob->x += dir_dx[step.direction & DIRECTION_MASK];
        mob->y += dir_dy[step.direction & DIRECTION_MASK];
    }
}
