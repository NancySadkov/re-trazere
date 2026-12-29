/* 0ab7-0b46: the instruments (opcodes C0h to DFh). Only data. */
#include "r42.h"

InstrumentDef instrument_table[] = {    /* 0ab7 */
    /* type, transpose, volume, attack, decay, speeds, release point, release; vibrato delay, depth, half period, growth; noise */
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0}},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0}},
    {0, 0, 0x0c, 0, 0x1f, 0x11, 1, 0x11, 0, 0, 0, 0, {0, 0, 0, 0}},
    {0, 0, 0x0c, 0, 0x28, 0x11, 1, 0x11, 0, 0, 0, 0, {0, 0, 0, 4}},
    {0, 0, 0x0c, 0, 0x1f, 0x12, 1, 0x11, 0, 0, 0, 0, {0, 0, 0, 4}},
    {0, 0xe8, 0x0b, 0, 0x14, 0x13, 1, 0x11, 0, 0, 0, 0, {0, 0, 0, 4}},
    {0, 0xf4, 0x0c, 0, 0x28, 0x11, 1, 0x11, 0, 0, 0, 0, {0, 0, 0, 4}},
    {0, 2, 0x0d, 0, 0x44, 0x11, 1, 0x1f, 0, 0xff, 9, 0, {0, 0, 0, 0}},
    {0, 0, 0x0b, 0, 0x1f, 0x14, 1, 0x11, 0, 0, 0, 0, {0, 0, 0, 4}},
};
