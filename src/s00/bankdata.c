/* 29fa-2a02: where the samples are, and the start of the messages to the Roland. */
#include "s00.h"

Offset sample_bank_offset = 0;        /* 29fa */
Segment sample_bank_segment = SEGMENT(0); /* 29fc */
uint8_t roland_sysex_header[5] = {MIDI_SYSEX, ROLAND_MANUFACTURER_ID, ROLAND_DEVICE_ID, ROLAND_MODEL_MT32, ROLAND_DATA_SET}; /* 29fe */
