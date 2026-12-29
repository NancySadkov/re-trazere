#ifndef PROTOS_H
#define PROTOS_H

#include "types.h"

typedef struct HotAreaHit {
    int16_t index;                    /* DX */
    bool8 none;                       /* SF */
} HotAreaHit;

typedef struct NearestHero {
    uint8_t hero_index;               /* AL */
    bool8 none;                       /* SF */
} NearestHero;

typedef struct NearestMonster {
    Monster *monster;                 /* SI */
    uint8_t distance;                 /* AH */
    bool8 none;                       /* SF */
} NearestMonster;

typedef struct CellDistance {
    uint8_t distance;                 /* DL */
    uint8_t signs;                    /* DH */
    uint8_t columns;                  /* BL */
    uint8_t rows;                     /* BH */
} CellDistance;

typedef struct CellActor {
    uint8_t index;                    /* DL */
    Actor *actor;                     /* SI */
    bool8 none;                       /* SF */
    OccupancyCode occupancy;          /* BL */
} CellActor;

typedef struct CellAhead {
    Cell cell;                        /* CX */
    uint16_t facing;                  /* BX */
    bool8 inside;                     /* CF */
} CellAhead;

typedef struct WindowInput {
    ScanCode key;                     /* AL */
    CommandResult zero;               /* AH */
} WindowInput;

typedef struct DoorLock {
    Item key_item;                    /* AL */
    LockedDoor *lock;                 /* BX */
    TemplateObject *template_door;    /* BP */
} DoorLock;

typedef struct LockSearch {
    Item key_item;                    /* AL */
    LockedDoor *lock;                 /* BX */
} LockSearch;

typedef struct TriggerSearch {
    RoomTrigger *trigger;             /* SI */
    bool8 found;                      /* ZF */
} TriggerSearch;

typedef struct LevelMapBit {
    uint16_t row_bits;                /* AX */
    Offset mask_offset;             /* BX */
    uint8_t target_level;             /* DL */
    uint8_t own_level;                /* DH */
    uint16_t *level_map;              /* SI */
    Offset row_offset;              /* BP */
    bool8 no_map;                     /* SF */
} LevelMapBit;

typedef struct FixtureAim {
    Cell cell;                        /* CX */
    uint8_t direction;                /* DL */
    Rune effect;                      /* DH */
    uint8_t range;                    /* AL */
    Offset fixture_offset;          /* BX */
    Rune *program;                    /* SI */
} FixtureAim;

typedef struct TemplateSearch {
    TemplateObject *object;           /* BX */
    bool8 found;                      /* ZF */
} TemplateSearch;

typedef struct ObjectSearch {
    RoomObject *object;               /* BX */
    bool8 found;                      /* ZF */
} ObjectSearch;

typedef struct CombatStats {
    uint8_t to_hit;                   /* AL */
    uint8_t parry;                    /* AH */
    uint8_t damage_die;               /* BL */
    uint8_t flat_damage;              /* BH */
    uint8_t strength;                 /* CL */
    uint8_t dexterity;                /* CH */
    uint8_t level_term;               /* DL */
    uint8_t armour;                   /* DH */
} CombatStats;

typedef struct WeaponLookup {
    uint8_t die;                      /* BL */
    uint8_t flat;                     /* BH */
    uint8_t to_hit;                   /* AL */
    uint8_t parry;                    /* AH */
} WeaponLookup;

typedef struct PathResult {
    PathStatus status;                /* DH */
    bool8 found;                      /* ZF */
} PathResult;

typedef struct FloodResult {
    PathStatus status;                /* DH */
    Cell *wave;                       /* SI */
    Cell *wave_end;                   /* BX */
} FloodResult;

typedef struct FloodPathResult {
    PathStatus status;                /* CH */
    PathStatus waves_left;            /* DH */
    Cell *wave;                       /* SI */
    Cell *wave_end;                   /* BX */
} FloodPathResult;

typedef struct PathVisit {
    Cell *queue;                      /* DI */
    bool8 goal_found;                 /* ZF */
} PathVisit;

typedef struct NewMonster {
    Monster *monster;                 /* DI */
    bool8 full;                       /* SF */
} NewMonster;

typedef struct ExitCell {
    Cell cell;                        /* DX */
    uint16_t side;                    /* BX */
    bool8 found;                      /* ZF */
} ExitCell;

typedef struct FollowerStart {
    uint8_t next_delay;               /* BH */
    Facing leader_facing;             /* BL */
} FollowerStart;

typedef struct PickedItem {
    Item item;                        /* DL */
    uint8_t count;                    /* DH */
    bool8 none;                       /* SF */
} PickedItem;

typedef struct FurnitureRoll {
    uint8_t cell_xy;                  /* AL */
    uint8_t gfx;                      /* AH */
    bool8 dropped;                    /* ZF */
} FurnitureRoll;

typedef struct PlacedObject {
    uint8_t cell_xy;                  /* AL */
    uint8_t gfx;                      /* AH */
} PlacedObject;

typedef struct AdjoiningDoor {
    TemplateObject *object;           /* BX */
    uint8_t template_no;              /* AL */
    bool8 not_found;                  /* SF */
} AdjoiningDoor;

typedef struct FloorItemSearch {
    uint8_t cell_xy;                  /* DH */
    bool8 found;                      /* ZF */
    bool8 not_found;                  /* SF */
} FloorItemSearch;

typedef struct FloorPileLookup {
    uint8_t *piles;                   /* SI */
    Offset pile_offset;             /* BX */
    bool8 found;                      /* ZF */
} FloorPileLookup;

typedef struct DecimalDigits {
    uint8_t thousands;                /* DH */
    uint8_t hundreds;                 /* DL */
    uint8_t tens;                     /* AH */
    uint8_t units;                    /* AL */
} DecimalDigits;

typedef struct DigitSplit {
    uint8_t digit;                    /* DL */
    uint16_t remainder;               /* AX */
} DigitSplit;

typedef struct NumberEnd {
    Offset text_pos;                /* DI */
    uint16_t width_left;              /* BP */
} NumberEnd;

typedef struct HexDigits {
    uint16_t text;                    /* DX */
    uint8_t low_digit;                /* AL */
} HexDigits;

typedef struct HexDigit {
    uint8_t digit;                    /* AL */
    uint8_t digit_copy;               /* DH */
} HexDigit;

typedef struct CountedString {
    uint8_t *text;                    /* BX */
    uint16_t length;                  /* CX */
    uint16_t all_ones;                /* AX */
} CountedString;

typedef struct TextCursor {
    Offset text_pos;                /* DI */
    uint16_t width_left;              /* DX */
} TextCursor;

typedef struct MessageStep {
    Offset text_pos;                /* DI */
    uint16_t width_left;              /* DX */
    uint8_t *next;                    /* SI */
    bool8 word_printed;               /* CF */
} MessageStep;

typedef struct DigitCursor {
    Offset text_pos;                /* DI */
    uint16_t width_left;              /* DX */
    uint8_t printed;                  /* CL */
} DigitCursor;

typedef struct TextCodeResult {
    Offset text_pos;                /* DI */
    uint8_t *next;                    /* SI */
    bool8 not_handled;                /* CF */
} TextCodeResult;

typedef struct PlaneWords {
    uint16_t plane0;                  /* BX */
    uint16_t plane1;                  /* CX */
    uint16_t plane2;                  /* DX */
    uint16_t plane3;                  /* BP */
} PlaneWords;

typedef struct Planes01 {
    uint16_t plane0;                  /* BX */
    uint16_t plane1;                  /* CX */
} Planes01;

typedef struct Planes012 {
    uint16_t plane0;                  /* BX */
    uint16_t plane1;                  /* CX */
    uint16_t plane2;                  /* DX */
} Planes012;

typedef struct Planes12 {
    uint16_t plane1;                  /* CX */
    uint16_t plane2;                  /* DX */
} Planes12;

typedef struct Planes02 {
    uint16_t plane0;                  /* BX */
    uint16_t plane2;                  /* DX */
} Planes02;

typedef struct PixelAddress {
    Offset offset;                  /* AX */
    uint16_t bit;                     /* CX */
} PixelAddress;

typedef struct StoredMissile {
    uint8_t slot;                     /* AL */
    SpellProgram *node;               /* DI */
    bool8 full;                       /* SF */
} StoredMissile;

typedef struct StoredContinuous {
    uint8_t slot;                     /* AL */
    bool8 full;                       /* SF */
    Rune *next_rune;                  /* SI */
    int16_t runes_left;               /* BP */
    SpellProgram *node_end;           /* DI */
} StoredContinuous;

typedef struct ProgramSlot {
    uint16_t slot;                    /* AX */
    SpellProgram *node;               /* DI */
    bool8 full;                       /* SF */
} ProgramSlot;

typedef struct SpellPowerRoll {
    uint8_t power;                    /* BH */
    uint8_t spell_slot;               /* BL */
} SpellPowerRoll;

typedef struct TargetDirection {
    uint8_t direction;                /* DL */
    bool8 same_cell;                  /* SF */
} TargetDirection;

typedef struct PartyGold {
    uint16_t gold_lo;                 /* AX */
    uint16_t gold_hi;                 /* DX */
    HeroRecord *hero;                 /* DI */
} PartyGold;

typedef struct TownKeyResult {
    TownCommand command;              /* AL */
    bool8 unknown;                    /* SF */
} TownKeyResult;

typedef struct PartyLevel {
    uint8_t monster_level;            /* AL */
    uint8_t average;                  /* AH */
} PartyLevel;

typedef struct RiddleResult {
    bool8 cancelled;                  /* ZF */
    bool8 correct;                    /* SF */
    char *typed;                      /* SI */
} RiddleResult;

typedef struct RunePageStart {
    Rune first_rune;                  /* AL */
    bool8 more_pages;                 /* CF */
} RunePageStart;

typedef struct TextInput {
    uint16_t length;                  /* BP */
    bool8 cancelled;                  /* ZF */
} TextInput;

typedef struct SellOffer {
    uint16_t price;                   /* AX */
    uint16_t slot;                    /* BX */
    HeroRecord *hero;                 /* DI */
} SellOffer;

typedef struct PowerCrystalPlace {
    uint16_t item;                    /* AX */
    uint16_t slot;                    /* BX */
    HeroRecord *hero;                 /* BP */
    bool8 missing;                    /* SF */
} PowerCrystalPlace;

typedef struct PartyItemPlace {
    uint16_t hero_index;              /* CX */
    uint16_t slot;                    /* BX */
    HeroRecord *hero;                 /* BP */
    bool8 missing;                    /* SF */
} PartyItemPlace;

typedef struct SiegeRound {
    int16_t garrison;                 /* BX */
    int16_t attackers;                /* DX */
    bool8 attackers_destroyed;        /* SF */
} SiegeRound;

typedef struct FreeArmySlot {
    uint16_t slot;                    /* CX */
    MapMob *army;                     /* DI */
    bool8 is_first;                   /* ZF */
    bool8 none_free;                  /* SF */
} FreeArmySlot;

typedef struct RouteExpansion {
    Offset queue_tail;              /* DI */
    bool8 goal_reached;               /* ZF */
} RouteExpansion;

typedef struct NearbyArmy {
    MapMob *army;                     /* SI */
    uint16_t slots_left;              /* CX */
    MapMob *party;                    /* DI */
    bool8 found;                      /* SF */
} NearbyArmy;

typedef struct DosOpenResult {
    uint16_t handle;                  /* BX */
    bool8 failed;                     /* CF */
} DosOpenResult;

typedef struct LoadedScene {
    Offset next_offset;             /* BP */
    bool8 failed;                     /* CF */
} LoadedScene;

void entry(Segment psp_segment);                                       /* 0000 */
void wait_three_ticks_and_seed(void);                                   /* 0179 */
void wait_ticks_and_seed_shop_rng(void);                                /* 017f */
void import_select_characters(void);                                    /* 01a1 */
void play_music(uint8_t tune);                                          /* 02a9 */
void play_sound_effect(SoundEffect effect);                             /* 02f2 */
void shutdown_sound_driver(void);                                       /* 033e */
void stop_all_sound(void);                                              /* 036f */
void load_dungeon_music(void);                                          /* 0395 */
void load_overworld_music(void);                                        /* 0399 */
void check_quit_key(void);                                              /* 0419 */
void quit_to_dos(void);                                                 /* 0443 */
void install_timer_interrupt(void);                                     /* 049d */
void int8_timer_handler(void);                                          /* 04c5 */
uint8_t int24_critical_error_handler(void);                             /* 0504 */
void poll_pointer_input(void);                                          /* 0507 */
void int9_keyboard_handler(void);                                       /* 0611 */
void draw_mouse_pointer(void);                                          /* 069a */
void draw_pointer_tandy(void);                                          /* 06b0 */
void erase_mouse_pointer(void);                                         /* 073b */
void erase_pointer_tandy(void);                                         /* 0751 */
void draw_pointer_cga(void);                                            /* 077b */
void erase_pointer_cga(void);                                           /* 07f3 */
void erase_pointer_ega(void);                                           /* 081e */
void draw_pointer_ega(void);                                            /* 0852 */
void draw_ornate_window(uint16_t x, uint8_t y, uint16_t width, uint16_t height); /* 092d */
void draw_ornate_window_with_palette(uint16_t x, uint8_t y, uint16_t width, uint16_t height, ColourMap *colour_map);  /* 0930 */
void draw_vertical_window_edge(uint16_t x, uint8_t y, uint8_t height, uint8_t last_piece, handler blitter);  /* 09c2 */
void draw_horizontal_window_edge(uint16_t x, uint8_t y, uint16_t width, uint8_t last_piece, handler blitter);  /* 0a01 */
void draw_inventory_screen(void);                                       /* 0a34 */
void refresh_inventory_contents(void);                                  /* 0bbd */
void draw_inventory_header(void);                                       /* 0c85 */
HeroRecord *calc_selected_character_stats(void);                        /* 0d39 */
void compute_effective_stats(HeroStatView *hero);                       /* 0d3c */
void draw_item_slot_grid(uint8_t *corner_image, uint16_t x, uint8_t y, uint16_t columns, uint16_t mirror_dx, uint8_t mirror_dy, uint16_t dims);  /* 0dc7 */
void draw_inventory_items(void);                                        /* 0de2 */
void draw_icon_with_outline(Offset image, uint16_t x, uint8_t y, uint16_t outline_colour);  /* 0eec */
void draw_portrait_frames(void);                                        /* 0f3a */
void clear_portrait_oval(uint16_t x, uint8_t y, uint8_t colour);        /* 0fb2 */
void draw_floor_items(void);                                            /* 0feb */
void draw_actor_sprite(uint16_t object_code);                           /* 109a */
void advance_burst_effects(void);                                       /* 1182 */
void draw_burst_effect(uint16_t object_code);                           /* 11b3 */
void draw_stationary_spell(uint16_t object_code, Offset screen_offset); /* 1215 */
void draw_spell_missile(uint16_t object_code);                          /* 125c */
void load_party_sprites(void);                                          /* 12ed */
void load_monster_sprites(void);                                        /* 1316 */
void animate_retreat_icon(void);                                        /* 1350 */
void run_dungeon(void);                                                 /* 13a0 */
void dungeon_frame_loop(void);                                          /* 13c7 */
void handle_dungeon_key(HeroRecord *hero);                              /* 1466 */
void unused_key_command(void);                                          /* 14bd */
void party_defeated(void);                                              /* 150b */
void click_room_view(HeroRecord *hero);                                 /* 152a */
void require_world_disk(void);                                          /* 16d8 */
void require_dungeon_disk(void);                                        /* 1700 */
void require_game_disk(void);                                           /* 1721 */
void leave_dungeon(void);                                               /* 1742 */
void show_dungeon_map(void);                                            /* 1806 */
void draw_dungeon_map_rooms(void);                                      /* 18ae */
void draw_dungeon_map_row(uint16_t row);                                /* 18fd */
void run_inventory_screen(void);                                        /* 197b */
void inventory_poll_loop(void);                                         /* 1997 */
void inventory_refresh_and_poll(void);                                  /* 19d2 */
void click_inventory_slot(HeroRecord *hero);                            /* 19da */
ItemCategory get_item_category(Item item);                              /* 1a38 */
void click_equip_icon(HeroRecord *hero);                                /* 1a47 */
void open_disk_menu_from_town(void);                                    /* 1b54 */
void click_disk_icon(void);                                             /* 1b6c */
void disk_menu_then_inventory(void);                                    /* 1b76 */
void enter_inventory_screen(void);                                      /* 1b79 */
void run_disk_menu(void);                                               /* 1b7f */
void disk_menu_finish(void);                                            /* 1c56 */
void resume_loaded_game(void);                                          /* 1ce7 */
void click_drop_icon(HeroRecord *hero);                                 /* 1d34 */
void click_exit_inventory(void);                                        /* 1dca */
void recompute_party_stats(void);                                       /* 1df9 */
void play_song_music(uint8_t song);                                     /* 1e28 */
void click_portrait_hero0(HeroRecord *hero);                            /* 1e41 */
void click_portrait_hero1(HeroRecord *hero);                            /* 1e45 */
void click_portrait_hero2(HeroRecord *hero);                            /* 1e49 */
void click_portrait_hero3(HeroRecord *hero);                            /* 1e4d */
void select_or_give_to_hero(HeroIndex target_index, HeroRecord *hero);  /* 1e4f */
void order_party_retreat(HeroRecord *hero);                             /* 1eac */
void use_offhand_item(HeroRecord *hero);                                /* 1ede */
void use_weapon_item(HeroRecord *hero);                                 /* 1ee7 */
void use_equipped_magic_item(HeroRecord *hero);                         /* 1f0b */
void resume_dungeon_view(void);                                         /* 1f3c */
void check_cheat_name(void);                                            /* 1f74 */
void load_dungeon_fixture_gfx(void);                                    /* 2016 */
uint16_t far *copy_fixture_variant_block(uint8_t variant, uint8_t far *src, uint16_t word_count, uint16_t far *dst);  /* 207f */
void load_dungeon_tile_gfx(void);                                       /* 20a3 */
void cmd_gather_and_attack(HeroRecord *hero);                           /* 20fa */
void select_berserker(void);                                            /* 2160 */
void select_troubadour(void);                                           /* 2165 */
void select_assassin(void);                                             /* 216a */
void select_runemaster(void);                                           /* 216f */
void select_active_hero(HeroIndex hero_index);                          /* 2172 */
void set_active_hero_redraw(HeroIndex hero_index);                      /* 21ba */
void order_push(HeroRecord *hero);                                      /* 21e8 */
void order_take(HeroRecord *hero);                                      /* 21ee */
void order_look(HeroRecord *hero);                                      /* 21f4 */
void order_open(HeroRecord *hero);                                      /* 21fa */
void order_shut(HeroRecord *hero);                                      /* 2200 */
void order_class_ability(HeroRecord *hero);                             /* 2206 */
uint16_t roll_three_d6(void);                                           /* 2418 */
uint16_t roll_n_plus_one_d6(uint16_t dice_minus_1);                     /* 241b */
uint16_t roll_n_plus_one_d8(uint16_t dice_minus_1);                     /* 2430 */
uint16_t random_percent(void);                                          /* 2447 */
uint16_t random_below_six(void);                                        /* 244b */
uint16_t random_below(uint8_t limit);                                   /* 244d */
uint8_t random_byte(void);                                              /* 2457 */
uint16_t seed_room_random(void);                                        /* 2474 */
uint8_t seeded_random_byte(void);                                       /* 24cd */
void timer_tick_update(void);                                           /* 255e */
HotAreaHit hit_test_rects(int16_t last_index, HotArea *areas);          /* 2634 */
HeroRecord *get_active_hero(void);                                      /* 2664 */
HeroRecord *get_hero_by_index(uint8_t hero_index);                      /* 2679 */
void init_dungeon_session(void);                                        /* 268b */
void reset_hero_action_state(HeroRecord *hero);                         /* 26f4 */
void build_room_draw_list(void);                                        /* 2708 */
DrawEntry *add_actor_to_draw_list(uint8_t draw_id, uint8_t zero, Actor *actor, DrawEntry *entry);  /* 27a5 */
bool8 try_leave_room(HeroRecord *hero);                                 /* 27cc */
void collect_pursuing_monsters(Cell exit_cell);                         /* 28ff */
NearestHero find_nearest_visible_hero(Monster *monster);                /* 297a */
bool8 target_nearest_enemy_monster(Actor *actor);                       /* 29ad */
NearestMonster find_nearest_uncharmed_monster(Cell own_cell);           /* 29d8 */
CellDistance manhattan_distance(Cell from, Cell to);                    /* 2a10 */
void regenerate_hero_hp(void);                                          /* 2a29 */
void update_all_heroes(void);                                           /* 2a9f */
void update_all_monsters(void);                                         /* 2ac4 */
void monster_cast_spell(Monster *monster);                              /* 2c0a */
void monster_teleport_along_path(Cell target, uint8_t axis_order, Monster *monster);  /* 2d79 */
void spawn_reinforcements(void);                                        /* 2dec */
void update_actor(Actor *actor);                                        /* 2f1e */
void repath_around_blocker(Actor *actor);                               /* 3332 */
void turn_toward_step(Facing wanted_facing, Actor *actor);              /* 338f */
CellActor find_actor_at_cell(Cell cell);                                /* 33b6 */
void run_pending_hero_command(HeroRecord *hero);                        /* 33f3 */
CommandResult do_push(HeroRecord *hero);                                /* 3492 */
CommandResult do_take(HeroRecord *hero);                                /* 34ea */
CommandResult show_hero_message(uint8_t *message);                      /* 35fe */
CommandResult say_hero_finds_treasure(void);                            /* 360d */
CommandResult do_look(HeroRecord *hero);                                /* 3612 */
CommandResult do_open(HeroRecord *hero);                                /* 3742 */
CommandResult do_shut(HeroRecord *hero);                                /* 3746 */
CommandResult operate_container_ahead(uint8_t open_or_shut, HeroRecord *hero);  /* 38de */
CommandResult do_attack_nearest(HeroRecord *hero);                      /* 392c */
void append_item_name(Item item, Offset offset, uint8_t *message);    /* 3937 */
CellAhead get_cell_ahead(Actor *actor);                                 /* 39c5 */
ScanCode show_window_wait_key(TextWindow *window);                      /* 39dd */
WindowInput show_window_on_blank(TextWindow *window);                   /* 39f5 */
CommandResult show_inscription(TextWindow *window, HeroRecord *hero);   /* 39fa */
WindowInput show_window_wait_input(TextWindow *window);                 /* 3a02 */
void draw_text_window(TextWindow *window);                              /* 3a17 */
ScanCode wait_key_or_click(void);                                       /* 3a6b */
ScanCode wait_key_press(void);                                          /* 3a8c */
DoorLock get_door_key_item(RoomObject *door);                           /* 3a9d */
LockSearch find_locked_door_entry(uint8_t level_code, uint8_t room, uint8_t cell_xy);  /* 3aca */
void fire_cell_trigger(uint8_t cell_xy, uint8_t spell_range, Rune spell_effect, Actor *actor);  /* 3af1 */
TriggerSearch find_room_trigger(uint8_t level_code, uint8_t room, uint8_t cell_xy);  /* 3b2e */
void set_room_tile(uint8_t cell_xy, uint8_t tile, uint8_t room, RoomTrigger *trigger);  /* 3d1c */
bool8 teleport_actor_between_cells(uint8_t dest_xy, uint8_t source_xy); /* 3ec3 */
LevelMapBit locate_level_map_bit(RoomTrigger *trigger);                 /* 3fa0 */
void show_victory_picture(void);                                        /* 412e */
FixtureAim aim_fixture_at_param(uint8_t range, Rune effect, RoomTrigger *trigger);  /* 4205 */
FixtureAim aim_fixture_at_cell(uint8_t range, Rune effect, uint8_t cell_xy);  /* 4208 */
TemplateSearch find_template_object(uint8_t cell_xy, uint8_t room);     /* 426b */
ObjectSearch find_live_door(uint8_t cell_xy);                           /* 4282 */
ObjectSearch find_live_fixture(uint8_t cell_xy);                        /* 4287 */
void melee_attack(uint8_t target_index, uint8_t attacker_index, HeroRecord *target, HeroRecord *attacker);  /* 429c */
void start_anim_if_idle(uint8_t action_minus_1, HeroRecord *figure);    /* 42db */
void calc_backstab_flag(uint8_t attacker_index, HeroRecord *target, HeroRecord *attacker);  /* 42e9 */
void calc_guard_flag(HeroRecord *attacker, HeroRecord *target);         /* 4303 */
void roll_attack_damage(HeroRecord *attacker, HeroRecord *defender, uint8_t attacker_index, uint8_t defender_index);  /* 432b */
CombatScratch far *calc_attack_and_defence(HeroRecord *attacker, HeroRecord *defender, uint8_t attacker_index, uint8_t defender_index);  /* 43fb */
void calc_attack_score(HeroRecord *attacker, uint8_t attacker_index, CombatScratch far *combat);  /* 444e */
CombatStats get_combat_stats(HeroRecord *figure, uint8_t figure_index); /* 44af */
uint8_t stat_bonus(uint8_t stat);                                       /* 4516 */
uint8_t get_level_term(HeroRecord *hero);                               /* 4524 */
WeaponLookup get_weapon_stats(uint16_t zero, HeroRecord *hero);         /* 4530 */
void apply_damage(void);                                                /* 4562 */
void kill_hero(uint8_t hero_index, HeroRecord *hero);                   /* 47b9 */
void drop_item_and_redraw_tile(Cell cell, Item item);                   /* 481c */
void draw_damage_popups(void);                                          /* 487d */
void print_message_line(uint8_t *message);                              /* 4901 */
void path_mark_actors(uint8_t code);                                    /* 4974 */
void path_mark_one_actor(uint8_t code, uint8_t *grid, Actor *actor);    /* 49a6 */
PathResult find_path_through_actors(Cell goal, uint8_t axis_order, Actor *actor);  /* 49bd */
PathResult find_path(Cell goal, uint8_t actors_block, uint8_t axis_order, Actor *actor);  /* 49bf */
FloodResult flood_from_cell(Cell start, Cell second_start, uint8_t max_waves, uint8_t axis_order, Actor *actor);  /* 49d6 */
FloodPathResult flood_fill_path(Cell actor_cell, Cell start, Cell second_start, uint8_t max_waves, uint8_t actors_block, uint8_t axis_order, Actor *actor);  /* 49da */
PathVisit path_visit_cell(Cell cell, uint8_t goal_index, uint8_t direction, uint8_t zero, Cell *queue);  /* 4aed */
PathVisit path_expand_cell(Cell cell, uint8_t goal_index, uint8_t wave, uint8_t zero, Cell *queue);  /* 4b1b */
PathVisit path_expand_y(Cell cell, uint8_t goal_index, uint8_t zero, Cell *queue);  /* 4b24 */
PathVisit path_expand_x(Cell cell, uint8_t goal_index, uint8_t zero, Cell *queue);  /* 4b49 */
OccupancyCode tile_to_occupancy(uint8_t tile);                          /* 4b67 */
void rebuild_occupancy_grid(void);                                      /* 4b98 */
void occupancy_mark_actor(OccupancyCode code, uint8_t zero, Actor *actor);  /* 4c26 */
NewMonster alloc_monster(void);                                         /* 4c3f */
void place_monster_group(void);                                         /* 4c72 */
ExitCell pick_random_exit_cell(void);                                   /* 4d15 */
uint8_t calc_monster_upgrade_points(void);                              /* 4da2 */
void give_monster_loot(uint8_t *category_list, MonsterStats *stats);    /* 4dbf */
void populate_room_monsters(void);                                      /* 4dde */
void set_monster_rank_sprite(Monster *monster);                         /* 4e7e */
void create_boss_encounter(void);                                       /* 4ef6 */
void create_boss_monster(uint16_t boss_index, uint16_t hp, uint8_t level); /* 4f2d */
void distribute_monster_upgrades(uint8_t points);                       /* 4f98 */
int16_t upgrade_monster_stat(int16_t points, Monster *monster);         /* 5025 */
void upgrade_add_hp(MonsterStats *stats);                               /* 5043 */
void upgrade_add_level(MonsterStats *stats);                            /* 504b */
void upgrade_add_speed(MonsterStats *stats);                            /* 5056 */
void init_room_monsters(void);                                          /* 505b */
void init_monster(Monster *monster);                                    /* 5077 */
void carry_monsters_to_next_room(void);                                 /* 50ce */
void dismiss_all_monsters(void);                                        /* 5144 */
FollowerStart make_monster_follower(Cell cell, Facing leader_facing, uint8_t delay, Monster *monster);  /* 5199 */
void clear_missile_spells(void);                                        /* 51c7 */
void clear_area_spells(void);                                           /* 51d2 */
void place_container_loot(void);                                        /* 51f2 */
PickedItem pick_item_by_price_tier(uint16_t tier, uint8_t *category_list); /* 5260 */
void place_party_at_entry(void);                                        /* 52ea */
void open_entry_door(void);                                             /* 5396 */
void enter_room(void);                                                  /* 53e1 */
void build_fixed_room(uint16_t room_word);                              /* 551f */
void shape_wall_tiles(void);                                            /* 5522 */
void load_room_template(uint16_t room_word);                            /* 55d3 */
FurnitureRoll randomise_furniture(uint8_t cell_xy, uint8_t gfx);        /* 56a4 */
void build_draw_list(void);                                             /* 5765 */
void sort_draw_list(void);                                              /* 582c */
PlacedObject transform_object(uint8_t cell_xy, uint8_t gfx, uint8_t transform);  /* 5888 */
void get_corridor_exits_here(void);                                     /* 58f0 */
void get_corridor_exits(int16_t map_x, int16_t map_y);                  /* 58f8 */
uint8_t get_neighbour_exit_mask(uint16_t map_x, Side side, uint16_t map_y); /* 5929 */
void build_wilderness_battlefield(void);                                /* 59aa */
void build_corridor_room(void);                                         /* 5adc */
AdjoiningDoor find_adjoining_door_record(RoomObject *door);             /* 5c87 */
PickupResult pick_up_floor_item(uint8_t cell_xy, HeroRecord *hero);     /* 5cc5 */
void floor_pile_take_one(Offset pile_offset, uint8_t *piles, uint8_t *items, Offset entry_offset);  /* 5d0d */
void floor_pile_remove_entry(Offset pile_offset, uint8_t *piles, uint8_t *items, Offset entry_offset);  /* 5d13 */
void floor_store_make_space(void);                                      /* 5d41 */
FloorItemSearch floor_record_find_item(uint8_t first_item, uint8_t end_item, Offset record_offset, uint8_t *store);  /* 5d93 */
void floor_add_item(uint8_t cell_xy, uint8_t item, uint8_t count);      /* 5dc4 */
FloorPileLookup floor_find_pile(uint8_t cell_xy);                       /* 5e3b */
void floor_open_room_record(void);                                      /* 5e6b */
void floor_purge_wilderness(void);                                      /* 5ee8 */
void compose_frame(void);                                               /* 5f2f */
Offset copy_message_rows(uint8_t rows, Offset src, Segment src_segment, Offset dst, Segment dst_segment); /* 603c */
void copy_work_to_compose(void);                                        /* 606f */
void copy_compose_to_work(void);                                        /* 6097 */
void present_full_screen(void);                                         /* 60ab */
void present_screen(void);                                              /* 60b1 */
void present_cga(uint8_t zero, PlanarBytes far *src, uint8_t far *dst); /* 61f9 */
void present_tandy(PlanarBytes far *src, uint8_t far *dst);             /* 6276 */
void clear_status_and_cancel_actions(HeroRecord *hero);                 /* 6303 */
void highlight_action(ActionIndex action, HeroRecord *hero);            /* 630f */
void toggle_hand_action(ActionIndex action, HeroRecord *hero);          /* 632d */
void restore_mascot_corner(void);                                       /* 6384 */
void animate_corner_mascot(void);                                       /* 63b2 */
void draw_dungeon_hud(void);                                            /* 643a */
void save_quick_tile_areas(void);                                       /* 64a4 */
void restore_quick_tile_areas(void);                                    /* 64e7 */
void draw_quick_item_tiles(void);                                       /* 652f */
void save_health_columns(void);                                         /* 656b */
void restore_health_columns(void);                                      /* 65a3 */
void redraw_party_panel(void);                                          /* 65dd */
void restore_and_draw_party_panel(void);                                /* 6605 */
void draw_party_panel(void);                                            /* 6608 */
void update_health_column(HeroRecord *hero);                            /* 6625 */
void draw_health_head(int16_t y, int16_t x, int16_t head_index, HeroRecord *hero, Segment dst_segment);  /* 66d4 */
void draw_health_heads_upward(uint16_t level, uint8_t column_x, uint8_t column_y, HeroRecord *hero, Segment dst_segment);  /* 670e */
void draw_portraits(void);                                              /* 672c */
void draw_quick_items(void);                                            /* 679e */
void draw_hud_object(uint16_t object);                                  /* 6802 */
void blit3_optional_mirror(uint8_t mirror_flag, uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image);  /* 683b */
void draw_action_bar(void);                                             /* 6845 */
void draw_status_strip(void);                                           /* 6913 */
int16_t draw_status_icon(int16_t y, Offset icon);                     /* 6967 */
Offset print_number_left_aligned(uint16_t number, Offset text_pos); /* 6983 */
Offset print_number_3_digits(uint16_t number, Offset text_pos);     /* 6997 */
DecimalDigits number_to_digits_blank_zeros(uint16_t number);            /* 69ab */
DecimalDigits number_to_digits(uint16_t number);                        /* 69bd */
DigitSplit extract_decimal_digit(uint16_t value, uint16_t weight);      /* 69da */
NumberEnd print_long_number(uint16_t value_lo, uint16_t value_hi, Offset text_pos, uint16_t width_left);  /* 69e8 */
HexDigits byte_to_hex(uint8_t value);                                   /* 6a4f */
HexDigit nibble_to_hex(uint8_t value);                                  /* 6a60 */
void init_tables_and_spell_pools(void);                                 /* 6a6d */
uint16_t reverse_word_bits(uint16_t bits);                              /* 6cd0 */
CountedString find_word(Word word);                                 /* 6cd7 */
CountedString find_counted_string(uint8_t index, uint8_t *list);        /* 6cda */
TextCursor print_item_word(uint8_t item_word, uint16_t width_left, Offset text_pos);  /* 6ce7 */
TextCursor print_counted_string(uint8_t index, uint8_t *list, uint16_t width_left, Offset text_pos);  /* 6cf7 */
TextCursor print_word(Word word, uint16_t width_left, Offset text_pos); /* 6cfc */
TextCursor print_word_ds(Word word, uint16_t width_left, Offset text_pos); /* 6d09 */
TextCursor print_chars_counted(uint8_t *text, uint16_t length, uint16_t width_left, Offset text_pos);  /* 6d0c */
TextCursor print_message(int16_t width_left, uint8_t *message, Offset text_pos);  /* 6d1a */
MessageStep handle_message_code(uint8_t code, uint16_t width_left, uint8_t *args, Offset text_pos);  /* 6d3a */
DigitCursor print_two_digits_no_zero(uint8_t units, uint8_t tens, int8_t printed, uint16_t width_left, Offset text_pos);  /* 6d5b */
DigitCursor print_digit_suppress_zero(uint8_t digit, int8_t printed, uint16_t width_left, Offset text_pos);  /* 6d62 */
TextCursor print_raw_n(int16_t chars_left, uint8_t *text, Offset text_pos); /* 6d82 */
TextCursor pad_with_spaces(int16_t blanks_left, Offset text_pos);     /* 6d8c */
Offset print_control_string_set_ds(uint8_t *text, Offset text_pos); /* 6da1 */
Offset print_control_string(uint8_t *text, Offset text_pos);        /* 6da6 */
TextCodeResult handle_text_code(TextCode code, uint8_t *args, Offset text_pos);  /* 6db6 */
Offset draw_char(uint8_t ch, Offset text_pos);                      /* 6e06 */
void print_big_text(int16_t y, int16_t x, uint8_t *text);               /* 6e6f */
void draw_big_char(uint8_t ch, int16_t y, int16_t x);                   /* 6e81 */
void draw_corner_walls(void);                                           /* 6ebb */
void draw_wall_triangle(int16_t last_tile, uint16_t row_bytes, uint16_t far *tile, PlanarWords far *dst, int16_t row_step);  /* 6f3b */
void draw_inventory_wallpaper(void);                                    /* 6f76 */
Offset draw_wallpaper_cell(int16_t line_step, uint8_t far *cell, Offset start_offset);  /* 6fb6 */
void blit3_four_way_mirror(int16_t x_distance, uint8_t y, uint8_t y_distance, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image);  /* 6ff6 */
void blit4_opaque(uint8_t width_words, uint8_t rows, uint8_t far *image, Offset dst);  /* 7048 */
void blit4_opaque_es(uint8_t width_words, uint8_t rows, Pixels4 far *image, Offset dst, Segment dst_segment);  /* 704d */
void blit4_masked(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image);  /* 707c */
void draw_item_icon(uint8_t y, int16_t x, uint16_t icon);               /* 718f */
void draw_hero_sprite(uint8_t y, int16_t x, ImageOffset image);         /* 71b2 */
void draw_sprite32(uint8_t y, int16_t x, ImageOffset image, Segment image_segment);  /* 71b7 */
void blit3_flip_v(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image);  /* 71c0 */
void blit3_aligned(uint8_t width_words, uint8_t rows, uint8_t far *image, PlanarWords far *dst);  /* 71c8 */
uint8_t far *blit3(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image);  /* 71d3 */
void blit3_dir(uint8_t y, uint8_t upward, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image);  /* 71d5 */
void blit3_es(uint8_t y, uint8_t upward, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image, Segment dst_segment);  /* 71da */
void blit3_flip_hv(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image);  /* 72e4 */
void blit3_mirror_h(uint8_t y, int16_t x, uint8_t width_words, uint8_t rows, uint8_t far *image);  /* 72ec */
PlaneWords expand_3plane_word(Pixels3 far *src);                        /* 7449 */
PlaneWords recolour_outline(uint16_t plane0, uint16_t plane1, uint16_t plane2, uint16_t plane3);  /* 74b1 */
Planes01 or_planes_1_0(uint16_t mask, uint16_t plane0, uint16_t plane1); /* 74e3 */
Planes012 or_planes_0_2_1(uint16_t mask, uint16_t plane0, uint16_t plane1, uint16_t plane2);  /* 74e8 */
Planes12 or_planes_2_1(uint16_t mask, uint16_t plane1, uint16_t plane2); /* 74ea */
uint16_t or_plane_1(uint16_t mask, uint16_t plane1);                    /* 74ec */
Planes02 or_planes_0_2(uint16_t mask, uint16_t plane0, uint16_t plane2); /* 74ef */
uint16_t or_plane_2(uint16_t pixels, uint16_t plane2);                  /* 74f1 */
void select_colour_map(uint8_t map_index);                              /* 7510 */
void select_colour_map_from(uint8_t map_index, ColourMap *table);       /* 7513 */
void set_colour_map(ColourMap *colour_map);                             /* 751d */
void animate_room_objects(void);                                        /* 7569 */
void draw_room(void);                                                   /* 760a */
void draw_display_object(uint16_t object_code, Offset cell_offset);   /* 7634 */
uint8_t draw_object_image(uint8_t image, int8_t mirror_flag, int8_t previous_width, Offset cell_offset);  /* 768f */
void blit4_masked_aligned(uint8_t width_words, uint8_t rows, Pixels4 far *src, Offset dst, Segment dst_segment);  /* 7757 */
void draw_room_floor(void);                                             /* 77a3 */
void draw_floor_cell(uint16_t row, uint16_t col);                       /* 77ee */
void clear_back_buffer(void);                                           /* 7912 */
void set_game_palette(void);                                            /* 7921 */
SpellNode *alloc_node16(void);                                           /* 798d */
void free_node16(SpellNode *node);                                       /* 79be */
PixelAddress pixel_to_offset(uint16_t x, uint16_t y);                   /* 79c8 */
void fill_rect(uint16_t x, uint8_t y, uint16_t width, uint16_t height, uint8_t colour); /* 79e4 */
void draw_rect_outline(uint16_t x, uint8_t y, uint16_t width, uint16_t height, uint8_t colour);  /* 79ef */
void draw_vline(uint16_t x, uint8_t y, uint16_t height, uint8_t colour); /* 7a09 */
void draw_hline(uint16_t x, uint8_t y, uint16_t width, uint8_t colour); /* 7a57 */
void plot_masked_byte_shifted(uint8_t mask, uint8_t first_bit, uint8_t colour, uint8_t far *dst);  /* 7a89 */
void plot_masked_byte(uint8_t mask, uint8_t colour, uint8_t far *dst);  /* 7a8b */
void run_spell_triggered(Rune *runes, uint8_t cell_x, uint8_t cell_y, uint8_t direction);  /* 7b14 */
void run_spell_program(Rune *runes, uint8_t cell_x, uint8_t cell_y, uint8_t direction, uint16_t target_cell);  /* 7b1c */
void free_unused_spell_programs(NEAR_PTR(SpellProgram) *table);                  /* 7cd1 */
StoredMissile store_missile_program(Rune *runes, int16_t runes_minus_1, uint16_t target_cell, Segment data_segment);  /* 7ced */
StoredContinuous store_persistent_program(Rune *runes, int16_t runes_minus_1);  /* 7d24 */
ProgramSlot alloc_persistent_slot(void);                                /* 7d61 */
ProgramSlot alloc_program_slot(NEAR_PTR(SpellProgram) *table);                   /* 7d64 */
void apply_effects_at_cell(uint8_t cell_x, uint8_t cell_y, Rune *runes_end);  /* 7d80 */
uint16_t rune_skill_bonus(uint16_t effect);                             /* 7e2e */
void apply_spell_effect(uint16_t effect, uint8_t occupant, HeroRecord *target, uint8_t cell_x, uint8_t cell_y, HeroRecord *caller_target);  /* 7e65 */
void remove_persistent_at_cell(uint8_t cell_xy);                        /* 7f4f */
void redraw_status_if_selected(uint8_t hero_index);                     /* 7f8f */
void strip_spell_status(HeroRecord *target, uint8_t target_index);      /* 7f99 */
SpellPowerRoll roll_spell_power(HeroRecord *hero, uint8_t spell_slot);  /* 82a4 */
void cast_prepared_spell(HeroRecord *hero, uint8_t spell_slot);         /* 82b9 */
uint8_t face_target_cell(HeroRecord *hero, uint16_t target_cell);       /* 837b */
void use_equipped_item(HeroRecord *hero, uint16_t equip_slot, ActionBits action);  /* 83a6 */
void item_effect_hide_user(HeroRecord *hero);                           /* 8475 */
void item_effect_berserk_user(HeroRecord *hero);                        /* 847a */
void item_effect_full_heal(HeroRecord *hero);                           /* 847f */
void item_effect_full_heal_entry(HeroRecord *hero);                     /* 8496 */
void item_effect_nothing(void);                                         /* 8499 */
void item_effect_luck_plus_one(HeroRecord *hero);                       /* 849a */
void item_effect_unused_six(void);                                      /* 84a0 */
void item_effect_unused_seven(void);                                    /* 84a1 */
void item_effect_luck_plus_three(HeroRecord *hero);                     /* 84a2 */
void consume_item_charge(HeroRecord *hero, uint16_t equip_slot);        /* 84a8 */
void add_missile_spell(uint8_t cell_xy, uint8_t slot, uint8_t direction); /* 8520 */
void update_missile_spells(void);                                       /* 8574 */
TargetDirection direction_to_target(uint16_t from_cell, uint16_t to_cell); /* 86c8 */
void add_tile_effect(uint8_t cell_xy, uint8_t kind);                    /* 8709 */
void add_continuous_spell(uint8_t cell_xy, uint8_t slot);               /* 8765 */
void update_continuous_spells(void);                                    /* 87af */
void set_mixing_screen_palette(void);                                   /* 880b */
void restore_cauldron_background(void);                                 /* 886d */
void animate_mixing_idle_creature(void);                                /* 889e */
void draw_mixing_flask(uint8_t pose);                                   /* 8909 */
void overlay_mixing_foreground(void);                                   /* 8976 */
void animate_runemaster_mixing(void);                                   /* 89dc */
void draw_mixing_sprite_group(uint16_t group, uint8_t *groups, MixingPart *parts);  /* 8a31 */
void draw_selected_reagents(void);                                      /* 8a72 */
void draw_reagent_stock_counts(void);                                   /* 8ab4 */
int16_t draw_reagent_icons(void);                                       /* 8ae1 */
void draw_rune_panel(void);                                             /* 8b03 */
void draw_rune_button(Rune rune);                                       /* 8b28 */
void draw_mixing_screen(void);                                          /* 8baf */
void draw_selected_rune_large(void);                                    /* 8c1b */
void draw_mixing_status_line(void);                                     /* 8c4c */
void print_mixing_spell_number(void);                                   /* 8cf9 */
void run_spell_mixing_screen(void);                                     /* 8d2a */
void mix_click_shape_rune(void);                                        /* 8dc1 */
void mix_click_effect_rune(void);                                       /* 8dfb */
void mix_click_exit(void);                                              /* 8e35 */
void mix_click_store_spell(void);                                       /* 8e43 */
void mix_click_reset_spell(void);                                       /* 8e8d */
int8_t find_free_spell_slot(void);                                      /* 8ebe */
void mix_click_add_reagent(void);                                       /* 8ed2 */
void mix_click_remove_reagent_first(void);                              /* 8f16 */
void mix_click_remove_reagent_middle(void);                             /* 8f1b */
void mix_click_remove_reagent_last(void);                               /* 8f20 */
void mix_click_mix_rune(void);                                          /* 8f4f */
void show_rune_recipe_chart(void);                                      /* 8fda */
void draw_rune_recipe_chart(void);                                      /* 901a */
void run_spell_list_dialog(void);                                       /* 90c9 */
void spell_list_abort_action(void);                                     /* 9178 */
void spell_list_click_slot(uint8_t clicked_slot_rev, uint16_t *spells); /* 9185 */
void spell_list_delete_spell(void);                                     /* 91cb */
void spell_list_mix_another(void);                                      /* 91f5 */
void spell_list_show_recipe(Offset *spells);                          /* 92a4 */
int16_t count_spell_reagents(Rune *runes);                              /* 9390 */
void draw_spell_list_panel(void);                                       /* 93c0 */
void draw_spell_slot_numbers_plain(void);                               /* 9454 */
void draw_spell_slot_numbers(int8_t selected_slot_rev, int8_t hovered_slot_rev);  /* 9457 */
void draw_spell_slot_number_range(int8_t selected_slot_rev, int8_t hovered_slot_rev, Offset text_position, int16_t last_slot_rev);  /* 945d */
void draw_spell_list_buttons(int16_t hovered_button);                   /* 94a0 */
void enter_town(uint16_t site);                                         /* 9500 */
void run_town_screen(void);                                             /* 9511 */
void town_input_loop(void);                                             /* 951f */
void show_hovered_item_price(void);                                     /* 9590 */
void town_click_leave(void);                                            /* 95f9 */
void leave_town_to_overland(void);                                      /* 9611 */
void town_select_portrait_first(void);                                  /* 9614 */
void town_select_portrait_second(void);                                 /* 9618 */
void town_select_portrait_third(void);                                  /* 961c */
void town_split_gold(void);                                             /* 964f */
void town_pool_gold(void);                                              /* 9697 */
PartyGold collect_party_gold(void);                                     /* 969d */
void town_open_inventory(void);                                         /* 96c5 */
void town_open_spell_mixing(void);                                      /* 96c8 */
void town_reenter_after_modal(void);                                    /* 96d2 */
void town_click_inventory_slot(void);                                   /* 96fc */
TownKeyResult translate_town_key(ScanCode key);                         /* 9720 */
void town_click_mix(void);                                              /* 9732 */
void town_click_cancel(void);                                           /* 9736 */
void town_click_page_up(void);                                          /* 973a */
void town_click_page_down(void);                                        /* 973e */
void town_click_menu_line(void);                                        /* 9742 */
void town_dispatch_command(TownCommand command);                        /* 9754 */
void town_handle_command(ScanCode key);                                 /* 9758 */
void town_run_command(TownCommand command, bool8 no_command);           /* 975b */
PartyLevel calc_party_level(void);                                      /* 9770 */
void load_dungeon_monster_gfx(void);                                    /* 97e8 */
void start_dungeon(uint16_t last_level, uint8_t level_bonus, DungeonId dungeon, uint8_t *tilesets);  /* 9805 */
void return_to_town_after_dungeon(void);                                /* 986f */
void change_dungeon_level(uint16_t exit_side);                          /* 9875 */
void load_dungeon_level(void);                                          /* 9890 */
void save_dungeon_level(void);                                          /* 997d */
void resolve_field_battle(void);                                        /* 9a28 */
void after_field_battle(void);                                          /* 9a40 */
void wait_key_with_town_animation(void);                                /* 9aaa */
RiddleResult ask_riddle(char *question, char *answer);                  /* 9bf3 */
bool8 match_answer_word(char *typed, char *word_text);                  /* 9c41 */
void show_castle_page(uint16_t state, char *text);                      /* 9e32 */
void handle_castle_subpage(TownCommand command, uint16_t state);        /* 9e3b */
void show_rune_purchase_page(uint16_t page);                            /* 9f8a */
RunePageStart find_rune_purchase_page(uint16_t page);                   /* 9ff9 */
void handle_rune_purchase(uint16_t command, uint16_t state);            /* a033 */
TextInput input_text_field(uint16_t max_length, TextField *field);      /* a2b2 */
void show_reclothe_page(void);                                          /* a36f */
void handle_guild_subpage(TownCommand command, uint16_t state);         /* a3b9 */
SellOffer calc_item_sell_price(void);                                   /* a61a */
uint16_t calc_item_buy_price(uint16_t item);                            /* a669 */
void handle_item_shop_subpage(TownCommand command, uint16_t state);     /* a6aa */
void show_item_buy_list(void);                                          /* a775 */
void build_blacksmith_stock(void);                                      /* a844 */
void build_artificer_stock(void);                                       /* a8d5 */
uint16_t calc_reagent_price(void);                                      /* a9ea */
void enter_scene_slot(uint16_t slot);                                   /* ae40 */
void draw_location_bottom_panel(void);                                  /* ae73 */
void draw_party_status_panel(void);                                     /* af14 */
uint16_t draw_party_portrait(uint8_t hero_index, uint16_t x);           /* b00d */
void draw_equipped_item_name(void);                                     /* b05b */
void redraw_location_menu(void);                                        /* b097 */
void draw_location_menu(void);                                          /* b09a */
PowerCrystalPlace find_any_power_crystal(void);                         /* b2c5 */
PartyItemPlace find_party_item(Item item);                              /* b2da */
void set_panel_palette(uint8_t far *colours);                           /* b2fa */
void clear_menu_text_panel(void);                                       /* b312 */
uint16_t seed_rng_by_place_day(void);                                   /* b329 */
void print_no_credit(void);                                             /* b352 */
void print_centred_word(Word word, uint8_t row, uint8_t colour);    /* b358 */
void print_centred_item_word(uint8_t item_word, uint8_t row, uint8_t colour); /* b37e */
void draw_scene_frame(SceneId scene);                                   /* b3a0 */
void draw_scene_frame_layer(SceneId scene, Offset border_offset, uint16_t colour_index_base);  /* b3b3 */
void open_scene(SceneId scene, Offset packed_offset);                 /* b455 */
void start_scene_anim(uint16_t animation);                              /* b4a0 */
void tick_scene_animation(void);                                        /* b522 */
void init_overland_new_game(void);                                      /* b63b */
void init_site_shops(void);                                             /* b68c */
void load_overland_graphics(void);                                      /* b6f7 */
void setup_overland_screen(void);                                       /* b765 */
void build_no_road_mask(void);                                          /* b860 */
void overland_main_loop(void);                                          /* b882 */
void overland_frame_loop(void);                                         /* b88e */
void show_version_on_v(void);                                           /* b956 */
void check_kingdom_fallen(void);                                        /* b969 */
void post_map_message_raw(char *text);                                  /* b9b2 */
void post_map_message(uint8_t *message);                                /* b9b6 */
void expire_map_messages(void);                                         /* ba54 */
void resolve_site_arrivals(void);                                       /* ba8b */
SiegeRound fight_siege_round(int16_t garrison, int16_t attackers, MapMob *mob);  /* bc04 */
uint16_t roll_unshrine_direction(void);                                 /* bc2b */
uint16_t roll_unshrine_for_day(uint8_t day);                            /* bc2e */
void update_unshrine(void);                                             /* bc4f */
void grow_garrisons(void);                                              /* bccb */
void dispatch_keep_patrols(void);                                       /* bd58 */
FreeArmySlot find_free_army_slot(void);                                 /* be8e */
void spawn_midnight_armies(void);                                       /* bea4 */
uint8_t spawn_evil_armies(uint8_t nothing_spawned, Segment work_segment); /* bee5 */
void choose_mob_orders(void);                                           /* bfea */
void step_mob_route(MapMob *mob);                                       /* c084 */
uint8_t find_mob_route(MapMob *mob);                                    /* c26f */
uint8_t find_mob_route_avoiding(uint8_t avoid_cell, MapMob *mob);       /* c271 */
RouteExpansion expand_route_node(uint16_t cell, uint8_t goal_cell, uint8_t first_direction, uint8_t zero, uint16_t far *queue_tail);  /* c359 */
void move_overland_mobs(void);                                          /* c3dd */
void check_army_encounter(void);                                        /* c43e */
NearbyArmy find_nearby_army(void);                                      /* c4e7 */
void draw_site_markers(void);                                           /* c52c */
void draw_map_status_line(uint16_t node);                               /* c5a8 */
uint16_t pick_map_node(void);                                           /* c618 */
uint8_t read_hitmap_pixel(uint16_t pixel_mask, uint16_t far *planes);   /* c667 */
void draw_overland_mobs(void);                                          /* c68d */
void update_clock_and_sky(void);                                        /* c712 */
void draw_sky_body(uint8_t flicker_frame, uint8_t column);              /* c752 */
void advance_clock(uint16_t minutes);                                   /* c785 */
void advance_hour(void);                                                /* c7a5 */
DosOpenResult dos_open_read(char *name);                                /* c82b */
bool8 dos_read_file(uint16_t handle, uint16_t byte_count, uint8_t far *buffer); /* c833 */
bool8 dos_close_file(uint16_t handle);                                  /* c838 */
bool8 load_file_to_scene_buffer(char *name, Offset dest_offset);      /* c840 */
bool8 load_file_to_screen_buffer(char *name);                           /* c84c */
bool8 load_file_to_segment(Segment dest_segment, char *name);          /* c84f */
bool8 load_file(char *name, uint8_t far *dest);                         /* c853 */
bool8 load_enemy_banner_scene(void);                                    /* c8c6 */
LoadedScene load_scene_slot_zero(uint8_t scene_file);                   /* c8d7 */
LoadedScene load_scene_file(uint8_t scene_file, Offset dest_offset);  /* c8da */
bool8 load_site_scenes(void);                                           /* c8f8 */
void load_packed_file(char *name, uint8_t far *dest);                   /* c95e */
void unpack_from_scene_buffer(Offset packed_offset, uint8_t far *dest); /* c96f */
void unpack_from_screen_buffer(uint8_t far *dest);                      /* c976 */
void unpack_pac(uint8_t far *packed, uint8_t far *dest);                /* c97d */
uint8_t far *expand_pac_byte(uint16_t symbol, uint16_t last_pair, uint8_t far *dest); /* c9c5 */
uint8_t far *expand_pac_symbol(uint16_t symbol, uint16_t pair_limit, uint8_t far *dest); /* c9e8 */
void build_pac_lookup(uint16_t last_code, uint8_t far *codes);          /* c9fa */

#endif
