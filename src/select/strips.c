/* SELECT data: strip with the old and the new portrait for scrolling.
   The order and sizes give every variable its original offset. */
#include "program.h"

uint8_t far portrait_scroll_strips[16384] = {0};  /* 0000 256x128 strip with the old and the new portrait: 4 planes x 128 rows of 32 bytes */
