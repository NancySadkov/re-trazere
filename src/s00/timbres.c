/* 14c2-1531: the timbres that the voices of the AdLib card have at the start. Only data. */
#include "s00.h"

/* ksl, multiple, feedback, attack, sustain level, sustain type, decay, release, level, am, vibrato, ksr, fm, waveform */
OplSlotParams default_modulator_params = {1, 1, 3, 15, 5, 0, 1, 3, 15, 0, 0, 0, 1, 0};  /* 14c2 */
OplSlotParams default_carrier_params = {0, 1, 1, 15, 7, 0, 2, 4, 0, 0, 0, 1, 0, 0};  /* 14d0 */
OplSlotParams default_bass_modulator_params = {0, 0, 0, 10, 4, 0, 8, 12, 11, 0, 0, 0, 1, 0};  /* 14de */
OplSlotParams default_bass_carrier_params = {0, 0, 0, 13, 4, 0, 6, 15, 0, 0, 0, 0, 1, 0};  /* 14ec */
OplSlotParams default_snare_params = {0, 12, 0, 15, 11, 0, 8, 5, 0, 0, 0, 0, 0, 0};  /* 14fa */
OplSlotParams default_tom_params = {0, 4, 0, 15, 11, 0, 7, 5, 0, 0, 0, 0, 0, 0};  /* 1508 */
OplSlotParams default_cymbal_params = {0, 1, 0, 15, 11, 0, 5, 5, 0, 0, 0, 0, 0, 0};  /* 1516 */
OplSlotParams default_hihat_params = {0, 1, 0, 15, 11, 0, 7, 5, 0, 0, 0, 0, 0, 0};  /* 1524 */
