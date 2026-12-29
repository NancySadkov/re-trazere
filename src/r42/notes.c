/* 0877-097e: arpeggios and divisors of the notes. Only data. */
#include "r42.h"

extern uint8_t arpeggio_0[], arpeggio_1[], arpeggio_2[], arpeggio_3[], arpeggio_4[], arpeggio_5[], arpeggio_6[], arpeggio_7[], arpeggio_8[], arpeggio_9[];

/* Opcodes A0h to A9h: semitones added in turn, one each tick */
NEAR_PTR(uint8_t) arpeggio_ptrs[] = {arpeggio_0, arpeggio_1, arpeggio_2, arpeggio_3, arpeggio_4, arpeggio_5, arpeggio_6, arpeggio_7, arpeggio_8, arpeggio_9}; /* 0877 */
uint8_t arpeggio_0[] = {0, 12, 1, 13, 2, 14, 1, 13, 0, ARPEGGIO_LAST + 12}; /* 088b */
uint8_t arpeggio_1[] = {12, 15, 20, 0, 15, ARPEGGIO_LAST + 8}; /* 0895 */
uint8_t arpeggio_2[] = {12, 16, 19, 0, 4, ARPEGGIO_LAST + 7}; /* 089b */
uint8_t arpeggio_3[] = {0, ARPEGGIO_LAST + 4}; /* 08a1 */
uint8_t arpeggio_4[] = {0, ARPEGGIO_LAST + 7}; /* 08a3 */
uint8_t arpeggio_5[] = {12, 15, 19, 0, 3, ARPEGGIO_LAST + 7}; /* 08a5 */
uint8_t arpeggio_6[] = {0, 0, 4, ARPEGGIO_LAST + 4}; /* 08ab */
uint8_t arpeggio_7[] = {0, ARPEGGIO_LAST + 5}; /* 08af */
uint8_t arpeggio_8[] = {16, 19, 24, 4, 7, ARPEGGIO_LAST + 12}; /* 08b1 */
uint8_t arpeggio_9[] = {12, 16, 31, 26, 0, 4, 19, ARPEGGIO_LAST + 14}; /* 08b7 */

uint16_t note_periods[] = {             /* 08bf divisors 1193182 Hz / frequency, an octave per line */
    36486u, 34438u, 32506, 30680, 28958, 27334, 25800, 24352, 22984, 21694, 20478, 19328,
    18243, 17219, 16253, 15340, 14479, 13667, 12900, 12176, 11492, 10847, 10239, 9664,
    9122, 8610, 8126, 7670, 7240, 6833, 6450, 6088, 5746, 5424, 5119, 4832,
    4561, 4305, 4063, 3835, 3620, 3417, 3225, 3044, 2873, 2712, 2560, 2416,
    2280, 2152, 2032, 1917, 1809, 1707, 1611, 1521, 1436, 1355, 1279, 1207,
    1140, 1076, 1016, 958, 904, 853, 805, 760, 717, 677, 639, 603,
    570, 538, 508, 479, 452, 427, 403, 380, 359, 339, 320, 302,
    285, 269, 259, 239, 226, 213, 201, 190, 179, 169, 160, 151,
};
