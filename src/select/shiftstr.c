/* SELECT data: the scroll strip shifted by 4, 8 and 12 pixels.
   The order and sizes give every variable its original offset. */
#include "program.h"

uint8_t far shifted_scroll_strips[0xc000] = {0};  /* 0000 the strip shifted by 4, 8 and 12 pixels, 4000h bytes each */
