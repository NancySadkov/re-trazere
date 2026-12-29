/* LEGGO data: buffers for doors and fixtures, screen borders, inventory and portraits; loaded from PAC files.
   The order and sizes give every variable its original offset. */
#include "leg.h"

ObjectFrame far object_frames[124] = {0};  /* 0000 door and fixture pictures of the dungeon (F?.PAC) */
uint8_t far object_cycle_frames[88] = {0};  /* 01f0 8 frames per animation id */
uint8_t far object_image_dims[508] = {0};  /* 0248 4 bytes: words-1, rows-1, BE offset*4 upward */
uint8_t far object_image_offsets[254] = {0};  /* 0444 big endian, relative to 0542 */
uint8_t far object_image_data[0x8b46] = {0};  /* 0542 4-plane words */
uint8_t far border_gfx[480] = {0};  /* 9088 ABORDPC.PAC: location frame border tiles */
uint8_t far border_gfx_overlay[816] = {0};  /* 9268 second layer of the location frame border */
ColourMap far border_colour_maps[9] = {0};  /* 9598 colour maps of the scene frames and the re-clothe panel (number 4) */
SceneBorderColours far border_colour_index[17] = {0};  /* 95ce colour map numbers per SceneId, SCENE_KING_AUDIENCE included; hero_clothes_maps follows */
ColourMap far hero_clothes_maps[64] = {0};  /* 95f0 8 colour maps for each of 4 heroes, then the same for the alternate pictures */
uint8_t far gap_29f4_9770[232] = {0};  /* 9770  */
uint8_t far uinv_gfx[384] = {0};  /* 9858 UINV.PAC: command icons, frame corner, portraits */
uint8_t far border_corner_gfx[256] = {0};  /* 99d8 16x32 picture drawn at the right border of the scene frame, row 30h */
uint8_t far portrait_gfx[4568] = {0};  /* 9ad8 8 portraits of 110h bytes (4 characters, +4 alternative when char.+4c bit4) */
