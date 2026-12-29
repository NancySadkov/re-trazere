/* The four heroes as a group: access by number, start values for a dungeon, healing.
   The orders of the player are in heroact.c, movement is in actors.c. */
#include "leg.h"
#include "cell.h"

/* 2664 */
HeroRecord *get_active_hero(void)
{
    return get_hero_by_index(selected_hero);
}

/* 2679 */
HeroRecord *get_hero_by_index(uint8_t hero_index)
{
    return &heroes[hero_index & 3];
}

/* 268b Clears the state that belongs to one visit of a dungeon or battlefield */
void init_dungeon_session(void)
{
    int16_t i;

    screen_mode_flags = MODE_DUNGEON;
    game_over_countdown = 0;
    playing_song = PLAYING_SONG_UNKNOWN;
    for (i = 0; i < HERO_COUNT; i++) reset_hero_action_state(&heroes[i]);
    room_state_flags = 0;
    ambient_anim_sequence = 0;
    ambient_anim_frame = 0;
    message_ring_write = 0;
    message_rows_pending = 0;
    message_ring_top = 0;
    message_timer = 0;
    dead_heroes_mask = 0;
    active_song = SONG_NONE;
    for (i = 0; i < HERO_COUNT; i++) {
        damage_popups[i].damage = 0;
        damage_popups[i].timer = 0;
    }
    recompute_party_stats();
}

/* 26f4 No effects, no orders, nothing held in the inventory, looking at the player */
void reset_hero_action_state(HeroRecord *hero)
{
    hero->flags = ACTOR_NONE;
    hero->facing = FACE_SOUTH;
    hero->order.action_mode = ACT_NONE;
    hero->held_index = NOT_HELD;
    compute_effective_stats((HeroStatView *)hero);
}

/* 2a29 Healing per frame: 1 point every 256 frames, every 16 frames more by the healing song (the Troubadour gets twice as much),
   1 point every frame by a regeneration spell */
void regenerate_hero_hp(void)
{
    uint8_t song_beat = frame_counter & REGENERATION_FRAME_MASK;
    uint16_t gain = frame_counter == 0, hp;
    HeroRecord *hero;
    int16_t i;

    if (song_beat == 0 && active_song != SONG_NONE && (active_song & SONG_MASK) == SONG_HEALING_RATE)
        gain += (active_song >> 3) + 1 >> 1;
    for (i = 0, hero = heroes; i < HERO_COUNT; i++, hero++) {
        if (hero->cell.y & NOT_THERE) continue;
        hp = hero->hp + gain;
        if (song_beat == 0 && hero->hero_class == CLASS_TROUBADOUR) hp += gain;
        if (hero->flags & ACTOR_REGENERATION) hp++;
        if (hp >= hero->hp_max) hp = hero->hp_max;
        hero->hp = hp;
        update_health_column(hero);
    }
}

/* 2a9f */
void update_all_heroes(void)
{
    HeroRecord *hero = heroes;
    int16_t i;

    current_actor_index = 0;
    for (i = 0; i < HERO_COUNT; i++, hero++) {
        update_actor((Actor *)hero);
        current_actor_index++;
    }
}
