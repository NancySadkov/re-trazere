#ifndef HANDLERS_H
#define HANDLERS_H

/* Numbers of the routines in the handler tables: the offsets of the original program, kept because the tables are part of the data. */

/* inventory_click_handlers */
#define H_CLICK_INVENTORY_SLOT                   0x19da
#define H_CLICK_EQUIP_ICON                       0x1a47
#define H_CLICK_DROP_ICON                        0x1d34
#define H_CLICK_DISK_ICON                        0x1b6c
#define H_CLICK_EXIT_INVENTORY                   0x1dca
#define H_CLICK_PORTRAIT_HERO0                   0x1e41
#define H_CLICK_PORTRAIT_HERO1                   0x1e45
#define H_CLICK_PORTRAIT_HERO2                   0x1e49
#define H_CLICK_PORTRAIT_HERO3                   0x1e4d

/* dungeon_click_handlers */
#define H_CLICK_ROOM_VIEW                        0x152a
#define H_SHOW_DUNGEON_MAP                       0x1806
#define H_RUN_INVENTORY_SCREEN                   0x197b
#define H_ORDER_PARTY_RETREAT                    0x1eac
#define H_USE_OFFHAND_ITEM                       0x1ede
#define H_USE_WEAPON_ITEM                        0x1ee7
#define H_USE_EQUIPPED_MAGIC_ITEM                0x1f0b
#define H_CMD_GATHER_AND_ATTACK                  0x20fa
#define H_SELECT_BERSERKER                       0x2160
#define H_SELECT_TROUBADOUR                      0x2165
#define H_SELECT_ASSASSIN                        0x216a
#define H_SELECT_RUNEMASTER                      0x216f
#define H_ORDER_PUSH                             0x21e8
#define H_ORDER_TAKE                             0x21ee
#define H_ORDER_LOOK                             0x21f4
#define H_ORDER_OPEN                             0x21fa
#define H_ORDER_SHUT                             0x2200
#define H_ORDER_CLASS_ABILITY                    0x2206

/* dungeon_key_handlers */
#define H_UNUSED_KEY_COMMAND                     0x14bd

/* hero_command_table */
#define H_DO_PUSH                                0x3492
#define H_DO_TAKE                                0x34ea
#define H_DO_LOOK                                0x3612
#define H_DO_OPEN                                0x3742
#define H_DO_SHUT                                0x3746
#define H_DO_ATTACK_NEAREST                      0x392c

/* monster_upgrade_handlers */
#define H_UPGRADE_ADD_HP                         0x5043
#define H_UPGRADE_ADD_LEVEL                      0x504b
#define H_UPGRADE_ADD_SPEED                      0x5056

/* item_power_handlers */
#define H_ITEM_EFFECT_HIDE_USER                  0x8475
#define H_ITEM_EFFECT_BERSERK_USER               0x847a
#define H_ITEM_EFFECT_FULL_HEAL                  0x847f
#define H_ITEM_EFFECT_NOTHING                    0x8499
#define H_ITEM_EFFECT_FULL_HEAL_ENTRY            0x8496
#define H_ITEM_EFFECT_LUCK_PLUS_ONE              0x849a
#define H_ITEM_EFFECT_UNUSED_SIX                 0x84a0
#define H_ITEM_EFFECT_UNUSED_SEVEN               0x84a1
#define H_ITEM_EFFECT_LUCK_PLUS_THREE            0x84a2

/* mixing_click_handlers */
#define H_MIX_CLICK_SHAPE_RUNE                   0x8dc1
#define H_MIX_CLICK_EFFECT_RUNE                  0x8dfb
#define H_MIX_CLICK_EXIT                         0x8e35
#define H_MIX_CLICK_STORE_SPELL                  0x8e43
#define H_MIX_CLICK_RESET_SPELL                  0x8e8d
#define H_RUN_SPELL_LIST_DIALOG                  0x90c9
#define H_MIX_CLICK_ADD_REAGENT                  0x8ed2
#define H_MIX_CLICK_REMOVE_REAGENT_FIRST         0x8f16
#define H_MIX_CLICK_REMOVE_REAGENT_MIDDLE        0x8f1b
#define H_MIX_CLICK_REMOVE_REAGENT_LAST          0x8f20
#define H_MIX_CLICK_MIX_RUNE                     0x8f4f
#define H_SHOW_RUNE_RECIPE_CHART                 0x8fda

/* spell_list_handlers */
#define H_SPELL_LIST_CLICK_SLOT                  0x9185
#define H_SPELL_LIST_SHOW_RECIPE                 0x92a4
#define H_SPELL_LIST_MIX_ANOTHER                 0x91f5
#define H_SPELL_LIST_DELETE_SPELL                0x91cb

/* town_click_handlers */
#define H_TOWN_SELECT_PORTRAIT_FIRST             0x9614
#define H_TOWN_SELECT_PORTRAIT_SECOND            0x9618
#define H_TOWN_SELECT_PORTRAIT_THIRD             0x961c
#define H_TOWN_SPLIT_GOLD                        0x964f
#define H_TOWN_OPEN_INVENTORY                    0x96c5
#define H_TOWN_POOL_GOLD                         0x9697
#define H_TOWN_CLICK_LEAVE                       0x95f9
#define H_TOWN_CLICK_INVENTORY_SLOT              0x96fc
#define H_TOWN_CLICK_CANCEL                      0x9736
#define H_TOWN_CLICK_PAGE_UP                     0x973a
#define H_TOWN_CLICK_PAGE_DOWN                   0x973e
#define H_TOWN_CLICK_MENU_LINE                   0x9742
#define H_TOWN_CLICK_MIX                         0x9732

/* trigger_type_table */
#define H_TRIGGER_UNLOCK_DOOR                    0x3b4a
#define H_TRIGGER_LOCK_DOOR                      0x3ba5
#define H_TRIGGER_REMOVE_FIXTURE                 0x3c17
#define H_TRIGGER_PLACE_FIXTURE                  0x3c5d
#define H_TRIGGER_FLIP_FIXTURE                   0x3ce5
#define H_TRIGGER_SET_TILE                       0x3d13
#define H_TRIGGER_SET_TILE_PAIR                  0x3d81
#define H_TRIGGER_MOVE_PLATFORM                  0x3da4
#define H_TRIGGER_CHANGE_DIRECTION_VAR           0x3e83
#define H_TRIGGER_TELEPORT_CELL                  0x3ebd
#define H_TRIGGER_TELEPORT_STEPPER               0x3f43
#define H_TRIGGER_OPEN_MAP_SQUARE                0x3f70
#define H_TRIGGER_BLOCK_MAP_SQUARE               0x3f92
#define H_TRIGGER_SET_FIXED_ROOM                 0x3fe6
#define H_TRIGGER_CLEAR_FIXED_ROOM               0x3fff
#define H_TRIGGER_ROTATE_ROOM                    0x4049
#define H_TRIGGER_ADVANCE_STORY                  0x4087
#define H_TRIGGER_CAST_SPELL                     0x409a
#define H_TRIGGER_SET_TRIGGER_TYPE               0x4108
#define H_TRIGGER_WIN_GAME                       0x411a
#define H_TRIGGER_REQUEST_BOSS                   0x4153
#define H_TRIGGER_TOGGLE_VOID_CELLS              0x4159
#define H_TRIGGER_FIXTURE_MISSILE                0x41e4
#define H_TRIGGER_RELAY_SPELL                    0x41ed
#define H_TRIGGER_ARMED_FIXTURE_MISSILE          0x4253
#define H_TRIGGER_ENABLE_REINFORCEMENTS          0x425f

/* spell_effect_handlers */
#define H_EFFECT_DAMAGE                          0x7e90
#define H_EFFECT_HEALING                         0x7f01
#define H_EFFECT_DISPELL                         0x7f35
#define H_EFFECT_SPEED                           0x8024
#define H_EFFECT_PARALYZE                        0x803d
#define H_EFFECT_ANTIMAGE                        0x8087
#define H_EFFECT_THRALL                          0x8095
#define H_EFFECT_MAKE_WEAPON                     0x80d8
#define H_EFFECT_TELEPORT                        0x8184
#define H_EFFECT_REGENERATION                    0x8197
#define H_EFFECT_DISRUPT                         0x81ad
#define H_EFFECT_VIVIFY                          0x81f9

/* town_menu_handlers */
#define H_TOWN_PAGE_KING                         0x9af2
#define H_TOWN_PAGE_ANCIENT                      0x9f1b
#define H_TOWN_PAGE_FAGRANC                      0x9d16
#define H_TOWN_PAGE_DARK_TOWER                   0x9ce7
#define H_TOWN_PAGE_MOONHENGE                    0x9c64
#define H_TOWN_PAGE_UNSHRINE                     0x9ba8
#define H_TOWN_PAGE_CASTLE                       0x9d72
#define H_TOWN_PAGE_CITY                         0x979b
#define H_TOWN_PAGE_GUILD                        0xa119
#define H_TOWN_PAGE_BLACKSMITH                   0xa524
#define H_TOWN_PAGE_APOTHECARY                   0xa993
#define H_TOWN_PAGE_TEMPLE                       0xaa54
#define H_TOWN_PAGE_TAVERN                       0xab8c
#define H_TOWN_PAGE_ARTIFICER                    0xa58d
#define H_TOWN_PAGE_ENEMY_BANNER                 0x9a03

/* town_intro_handlers */
#define H_SCENE_TEXT_KING                        0xb1cd
#define H_SCENE_TEXT_ANCIENT                     0xb22b
#define H_SCENE_TEXT_FAGRANC_GATE                0xb275
#define H_SCENE_TEXT_DARK_TOWER                  0xb292
#define H_SCENE_TEXT_MOONHENGE                   0xb298
#define H_SCENE_TEXT_UNSHRINE                    0xb29e
#define H_SCENE_TEXT_KEEP                        0xb2a4

#endif
