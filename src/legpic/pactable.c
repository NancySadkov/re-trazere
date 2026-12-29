/* LEGPIC data: tables of the PAC decompressor.
   The order and sizes give every variable its original offset. */
#include "program.h"

uint8_t far pac_pair_codes[256] = {0};  /* 0000 Current block: codes that stand for a pair. */
uint8_t far pac_pair_second[256] = {0};  /* 0100 Second byte of each pair. */
uint8_t far pac_pair_first[256] = {0};  /* 0200 First byte of each pair. */
uint8_t far pac_code_lookup[256] = {0};  /* 0300 0 literal, 80h+n pair n, FFh duplicated code/needs search. */
uint8_t far gap_109b_0400[512] = {0};  /* 0400  */
