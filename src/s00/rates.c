/* 29b8-29f9: the pitches of the samples. Only data. */
#include "s00.h"

/* 29b8 sample rates of the note codes 20h and up. Original bug: the code is not doubled, so that only every second code gives an entry */
uint16_t note_sample_rates[] = {
    3951, 4186, 4435, 4699, 4978, 5274, 5588, 5920, 6272, 6645, 7040, 7459,
    7902, 8372, 8870, 9397, 9956, 10548, 11175, 11840, 12544, 13290, 14080, 14917,
    15804, 16744, 17740, 18795, 19912, 21096, 22351, 23680, 25088
};
