/* 0604-0caf: the songs being played, results, and the stack of the driver. */
#include "s00.h"

uint16_t current_slot_index = 1;        /* 0604 the voices that are changed are noted for this song */
NEAR_PTR(SongSlot) song_slot_ptrs[SONG_SLOT_COUNT] = {   /* 0606 */
    &song_slots[0], &song_slots[1], &song_slots[2], &song_slots[3], &song_slots[4], &song_slots[5], &song_slots[6], &song_slots[7], &song_slots[8]
};
SongSlot song_slots[SONG_SLOT_COUNT] = {{0}};   /* 0618 */
uint16_t midi_event_data_sizes[7] = {2, 2, 2, 2, 1, 1, 2}; /* 0b28 index MidiEventType */
TimbreParams timbre_event_words = {{0}};        /* 0b36 parameters of the last timbre event. It also serves as size of the 8th event type */
uint16_t voice_velocity[RHYTHM_VOICE_COUNT] = {0};  /* 0b6e */
Offset music_bank_offset = 0;         /* 0b84 */
Segment music_bank_segment = SEGMENT(0); /* 0b86 */
uint16_t driver_result = 0;             /* 0b88 returned in AX by every function */
FAR_PTR(uint8_t) sysex_data = 0L;           /* 0b8a the next data to send to the Roland. (Six scratch variables were here) */
uint8_t scratch_0b8e[8] = {0};
Segment caller_ss = 0;                  /* 0b96 */
Offset caller_sp = 0;                 /* 0b98 */
uint8_t roland_reverb_bytes[3] = {0};   /* 0b9a mode, time, level for the sysex message; overlaps the end of the stack */
uint8_t driver_stack[DRIVER_STACK_BYTES - 3] = {0};
uint16_t saved_flags = 0;               /* 0c9a the stack grows down from here */
uint8_t driver_busy = 0;                /* 0c9c FFh while a function runs */
uint8_t tick_pending = 0;               /* 0c9d a timer tick came while a function ran */
uint16_t voice_bit_masks[MELODIC_VOICE_COUNT] = {1 << 0, 1 << 1, 1 << 2, 1 << 3, 1 << 4, 1 << 5, 1 << 6, 1 << 7, 1 << 8};  /* 0c9e */
