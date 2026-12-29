/* 1fb6-1fcb: the pitch of the voices, set by function 7 of the driver. */
#include "s00.h"

uint16_t voice_pitch_scale[RHYTHM_VOICE_COUNT] = {  /* 1fb6 entry 0 is also the scale of the samples */
    SCALE_ONE, SCALE_ONE, SCALE_ONE, SCALE_ONE, SCALE_ONE, SCALE_ONE, SCALE_ONE, SCALE_ONE, SCALE_ONE, SCALE_ONE, SCALE_ONE
};
