/* LEGGO data: sprites of the four heroes.
   The order and sizes give every variable its original offset. */
#include "leg.h"

uint8_t far hero_sprites[0xf000] = {0};  /* 0000 4 banks of 3c00h bytes, 40 frames 32x32 3 planes */
uint8_t far portrait_x[4] = {0x42, 0x22, 2, 2};  /* f000  */
uint8_t far portrait_y[4] = {0x82, 0x72, 0x62, 0x82};  /* f004  */
uint8_t far gap_4a56_f008[8] = {0};  /* f008  */
