/* Movement and actions of one hero or monster per frame: pauses, combat poses, walking along a path, doors, floor plates,
   exits, others in the way. */
#include "leg.h"
#include "cell.h"

#define LAST_STEP_PHASE 3                                   /* sprite_frame: 4 pictures per step */

static void set_idle_frame(Actor *actor)
{
    actor->sprite_frame = actor->facing;
    actor->action = ACTION_IDLE;
}

/* A trigger on the cell fires; floor plates click */
static void enter_cell(Actor *actor)
{
    Cell cell;
    uint8_t tile;

    cell = actor->cell;
    if (!trigger_cell_map[CELL_INDEX(cell)]) return;
    tile = room_tiles[CELL_INDEX(cell)];
    if (tile >= TILE_TOGGLE && tile < TILE_TOGGLE_END) play_sound_effect(SFX_PRESSURE_PLATE);
    fire_cell_trigger(PACKED_XY(cell), cell.x, cell.y, actor);
}

/* The actor is where it wanted to be. A hero tries its orders and keeps the target while some are left */
static void reached_target(Actor *actor)
{
    if (!IS_MONSTER(current_actor_index)) run_pending_hero_command((HeroRecord *)actor);
    if (IS_MONSTER(current_actor_index) || actor->order.action_mode == ACT_NONE) {
        actor->target.x = LOW(CELL_NONE);
        actor->path_steps_left = PATH_NOT_PLANNED;
    }
    set_idle_frame(actor);
}

/* Next picture of a combat action (number in the low nibble of action, picture in the high nibble). Attacks end with a pause */
static void animate_action(Actor *actor)
{
    uint8_t action = (actor->action - 1) & ACTION_NUMBER_MASK, picture = actor->action >> 4, speed;
    uint16_t frame;

    actor->action += ACTION_PICTURE_STEP;
    frame = POSE_ACTION_FIRST + 5 * actor->facing + action_anim_offsets[(uint8_t)(picture + action_anim_offsets[action])];
    if (frame > BYTE_MAX) {                                     /* ff ends the list */
        actor->action = ACTION_IDLE;
        frame = actor->facing;
        if (action < ATTACK_ACTIONS) {
            speed = IS_MONSTER(current_actor_index) ? actor->order.monster->speed : ((HeroRecord *)actor)->speed;
            actor->delay = speed > SPEED_BASE ? 0 : SPEED_BASE - speed >> 1;
        }
    }
    actor->sprite_frame = frame;
    actor->delay++;
    if (actor->flags & ACTOR_HASTE) actor->delay = 0;
}

/* Goes to the next cell of the path; the new cell is occupied at once, the picture follows in 4 frames */
static void begin_step(Actor *actor, Cell next)
{
    uint16_t index;

    actor->action = ACTION_WALKING;
    actor->sprite_frame = (actor->facing + 1) * (LAST_STEP_PHASE + 1);
    occupancy_map[CELL_INDEX(next)] = LOW(current_actor_index) | OCC_ACTOR;
    index = CELL_INDEX(actor->cell);
    occupancy_map[index] = tile_to_occupancy(room_tiles[index]);
    actor->cell = next;
    actor->path_hi = actor->path_hi << 2 | actor->path_lo >> WORD_BITS - 2;
    actor->path_lo <<= 2;
    actor->path_steps_left--;
    enter_cell(actor);
}

/* An idle friend in the way is sent to the cell of the actor, if it has nothing better to do. Returns 1 if it goes */
static bool8 ask_to_step_aside(Actor *other, Actor *actor, Cell cell)
{
    if (other->action != ACTION_WALKING && !(other->action & SIGN_BIT)) return false;
    if (other->delay != 0) return false;
    if (!(other->target.x & SIGN_BIT) && !(other->path_steps_left & SIGN_BIT)
        && (actor->path_steps_left < other->path_steps_left || (actor->facing ^ 2) != other->facing)) return false;
    if (find_path(cell, STEP_ASIDE_AXIS_ORDER, actor->facing, other).status != PATH_FOUND) return false;
    other->path_steps_left = 0;
    return true;
}

/* No way into the cell. If it was the target the actor is near enough, except in an exit; otherwise it looks for another path */
static void stop_before(Actor *actor, Cell cell)
{
    if (!SAME_CELL(actor->target, cell)) repath_around_blocker(actor);
    else if (TILE_AT(actor->cell) >= TILE_FIRST_FLOOR) reached_target(actor);
    else set_idle_frame(actor);
}

/* The cell is taken by furniture, a locked door or somebody: attack, wait, or look for another way */
static void step_blocked(Actor *actor, Cell cell)
{
    CellActor other;
    bool8 is_monster = IS_MONSTER(LOW(current_actor_index)), attack = false, friendly = true;
    MonsterStats *stats;

    other = find_actor_at_cell(cell);
    if (!other.none) {
        if (!is_monster) {
            if (IS_MONSTER(other.index)) {
                friendly = false;
                attack = (actor->order.action_mode & ACT_ATTACK) != 0;
            }
        } else if (actor->flags & MONSTER_ENTHRALLED) {
            if (IS_MONSTER(other.index)) attack = true;
        } else if (!IS_MONSTER(other.index)) {
            stats = actor->order.monster;
            friendly = false;
            if (other.index == (stats->prey & PREY_INDEX_MASK)) {
                attack = true;
                if (actor->flags & MONSTER_ERRATIC) stats->prey |= PREY_NONE;
            }
        }
        if (attack) {
            repath_around_blocker(actor);
            melee_attack(other.index, LOW(current_actor_index), (HeroRecord *)other.actor, (HeroRecord *)actor);
            return;
        }
        if (friendly && ask_to_step_aside(other.actor, actor, cell)) {
            set_idle_frame(actor);
            return;
        }
    }
    stop_before(actor, cell);
}

/* A monster in front of a locked door in an exit goes back, the second time it leaves the game */
static void monster_turns_back(Actor *actor, Cell door_cell)
{
    uint16_t index = CELL_INDEX(actor->cell);
    MonsterStats *stats = actor->order.monster;
    bool8 again;

    if (room_tiles[index] < TILE_LEVEL_EXIT) {
        actor->delay = DOOR_TURN_BACK_DELAY;
        actor->facing ^= 2;
        stats->entered_room = 0;
        again = actor->flags & MONSTER_FOLLOWER;
        actor->flags |= MONSTER_FOLLOWER;
        if (again) {
            occupancy_map[index] = OCC_EXIT;
            free_node16((SpellNode *)actor);
            free_node16((SpellNode *)stats);
            monster_actors[current_actor_index - ACTOR_FIRST_MONSTER] = NO_ADDRESS(Monster);
            return;
        }
    }
    step_blocked(actor, door_cell);
}

/* Doors stand on the north or west side of their cell. Returns 1 if the door in the way decides what the actor does */
static bool8 handle_door(Actor *actor)
{
    RoomObject *door;
    Cell door_cell;
    uint8_t facing = actor->facing, door_xy;
    bool8 across;
    int16_t i;

    door_cell = actor->cell;
    door_xy = PACKED_XY(door_cell);
    if (facing == FACE_NORTH || facing == FACE_WEST) {
        door_xy += dir_packed_delta[facing];
        door_cell.x += dir_dx[facing];
        door_cell.y += dir_dy[facing];
    }
    for (i = door_count, door = room_doors; i >= 0; i--, door++) if (door->cell_xy == door_xy) break;
    if (i < 0) return false;

    across = ((door->gfx & GFX_FLIPPED) != 0) == (facing & 1);      /* the way leads through the door, not past it */
    if (!across) return false;
    if (SAME_CELL(door_cell, actor->target) && !IS_MONSTER(current_actor_index) && actor->order.action_mode & (ACT_OPEN | ACT_SHUT)) {
        reached_target(actor);
        return true;
    }
    if ((door->gfx & GFX_TYPE_MASK) == (GFX_DOORWAY_FLIPPED & GFX_TYPE_MASK)) return false;
    if ((door->gfx_other & GFX_TYPE_MASK) >= GFX_LOCKED_DOOR) {
        if (IS_MONSTER(current_actor_index)) monster_turns_back(actor, door_cell);
        else {
            actor->path_steps_left = PATH_NOT_PLANNED;
            actor->target = actor->cell;
            stop_before(actor, door_cell);
        }
        return true;
    }
    if ((door->state & DOOR_PHASE_MASK) == 0) {
        door->state++;
        play_sound_effect(door->gfx_other + SFX_DOOR_BIAS);
    } else if ((door->state & DOOR_PHASE_MASK) >= DOOR_PHASE_OPEN) door->state ^= DOOR_PHASE_MASK;  /* closing: open it again */
    set_idle_frame(actor);
    return true;
}

/* The actor looks in the direction of its next step */
static void try_step(Actor *actor)
{
    Cell next;
    uint16_t index;

    if ((int16_t)door_count >= 0 && handle_door(actor)) return;
    next.x = actor->cell.x + dir_dx[actor->facing];
    next.y = actor->cell.y + dir_dy[actor->facing];
    index = CELL_INDEX(next);
    switch (occupancy_map[index]) {
    case OCC_FREE:
        break;
    case OCC_EXIT:                                          /* closed for monsters; the hero that leaves becomes the active one */
        if (IS_MONSTER(LOW(current_actor_index))) {
            step_blocked(actor, next);
            return;
        }
        if (selected_hero != LOW(current_actor_index)) set_active_hero_redraw(LOW(current_actor_index));
        break;
    case OCC_TOGGLE_TILE:
        room_tiles[index] ^= 1;
        draw_floor_cell(next.y, next.x);
        draw_floor_items();
        break;
    default:
        step_blocked(actor, next);
        return;
    }
    begin_step(actor, next);
}

/* The actor stands still on a cell: next step, turn, or a new path */
static void move_to_target(Actor *actor)
{
    ActorFlags flags;
    PathResult path;
    uint8_t wanted_facing;

    if (SAME_CELL(actor->target, actor->cell)) {
        reached_target(actor);
        return;
    }
    if (actor->path_steps_left & SIGN_BIT) {
        if (actor->target.x & SIGN_BIT) {
            set_idle_frame(actor);
            return;
        }
        flags = actor->flags;
        wanted_facing = random_byte();                      /* here only the order of the axes */
        actor->flags &= ~ACTOR_TELEPORT;
        path = find_path_through_actors(actor->target, wanted_facing, actor);
        actor->flags = flags;
        if (path.status & SIGN_BIT) {
            if (IS_MONSTER(current_actor_index)) actor->order.monster->prey = NO_PREY;
            actor->target.x = LOW(CELL_NONE);
            actor->path_steps_left = PATH_NOT_PLANNED;
            set_idle_frame(actor);
            return;
        }
    }
    wanted_facing = actor->path_hi >> WORD_BITS - 2;
    if (wanted_facing != actor->facing) turn_toward_step(wanted_facing, actor);
    else try_step(actor);
}

/* 2f1e One frame of the actor with number current_actor_index */
void update_actor(Actor *actor)
{
    bool8 entering;

    if (actor->delay != 0) {
        if (actor->delay != DELAY_FROZEN && --actor->delay == 0 && !((actor->cell.x | actor->cell.y) & NOT_THERE)) enter_cell(actor);
        return;
    }
    if (actor->cell.y & NOT_THERE) {                        /* dead */
        actor->delay = DELAY_FROZEN;
        actor->cell.x |= NOT_THERE;
        return;
    }
    entering = actor->cell.x & NOT_THERE;
    actor->cell.x &= ~NOT_THERE;
    if (entering && IS_MONSTER(LOW(current_actor_index))) occupancy_map[(uint8_t)CELL_INDEX(actor->cell)] = LOW(current_actor_index) | OCC_ACTOR;

    if (!(actor->action & SIGN_BIT)) {
        if (actor->action != ACTION_WALKING) {
            animate_action(actor);
            return;
        }
        if (++actor->sprite_frame & LAST_STEP_PHASE) return;
        if (IS_MONSTER(current_actor_index)) actor->order.monster->entered_room = ROOM_ENTERED;
        else if (try_leave_room((HeroRecord *)actor)) return;
    }
    move_to_target(actor);
}

/* 3332 New path to the target, half of the time through others. If there is none, a hero that attacks stays where it is;
   a monster gives up its prey and is no longer enthralled */
void repath_around_blocker(Actor *actor)
{
    uint8_t actors_block = random_byte() & 1, axis_order = random_byte(), random;
    MonsterStats *stats;

    if (!find_path(actor->target, actors_block, axis_order, actor).found) {
        if (!IS_MONSTER(current_actor_index)) {
            if (room_tiles[CELL_INDEX(actor->cell)] >= TILE_FIRST_FLOOR && actor->order.action_mode & ACT_ATTACK) {
                actor->target = actor->cell;
                actor->path_steps_left = PATH_NOT_PLANNED;
            }
        } else {
            stats = actor->order.monster;
            actor->path_steps_left = PATH_NOT_PLANNED;
            stats->prey |= PREY_NONE;
            actor->flags &= ~MONSTER_ENTHRALLED;
            random = random_byte();
            if ((random & NEW_PREY_CHANCE_MASK) == 0) stats->prey = random & 3;
        }
    }
    set_idle_frame(actor);
}

/* 338f A quarter turn the shorter way, to the right if both are the same. While walking the turn waits for the next frame */
void turn_toward_step(Facing wanted_facing, Actor *actor)
{
    if (actor->action != ACTION_WALKING) actor->facing = (actor->facing + ((wanted_facing - actor->facing & 3) == 3 ? 3 : 1)) & 3;
    set_idle_frame(actor);
}

/* 33b6 */
CellActor find_actor_at_cell(Cell cell)
{
    CellActor result;

    result.occupancy = occupancy_map[(uint8_t)CELL_INDEX(cell)];
    result.index = ACTOR_NOBODY;
    result.actor = 0;
    result.none = true;
    if (result.occupancy >= OCC_ACTOR) {
        result.index = result.occupancy & ACTOR_INDEX_MASK;
        result.actor = IS_MONSTER(result.index) ? (Actor *)figure_pointers[result.index] : (Actor *)&heroes[result.index];
        if (IS_FREE_SLOT(result.actor)) result.index = ACTOR_NOBODY;
        else result.none = false;
    }
    return result;
}
