/* 2964-29b7: Sound Blaster samples and effect scripts. */
#include "s00.h"

FarVector old_irq7_vector = NO_VECTOR;  /* 2964 */
uint8_t sb_sample_active = 0;           /* 2968 FFh while a sample plays */
uint8_t unused_2969 = NOP_FILLER;
Segment sample_segment = SEGMENT(0);    /* 296a */
Offset sample_offset = 0;             /* 296c */
uint32_t sample_remaining = 0;          /* 296e bytes after the current DMA block */
uint16_t sample_rate = 0;               /* 2972 */
uint16_t dma_block_length = 0;          /* 2974 less 1 */
int8_t effect_pitch_offset = 0;         /* 2976 */
uint8_t unused_2977 = NOP_FILLER;
uint16_t speaker_divisor = 0;           /* 2978 */
uint16_t random_state_lo = RANDOM_SEED_LO;      /* 297a */
uint16_t random_state_hi = RANDOM_SEED_HI;      /* 297c */
Offset effect_script_offset = 0;      /* 297e offset in the sample bank */
uint16_t effect_note_rate = 0;          /* 2980 */
uint16_t effect_slide_rate = 0;         /* 2982 */
uint16_t speaker_clock_scale = SCALE_ONE; /* 2984 pitch */
uint16_t effect_glide_value = 0;        /* 2986 */
uint16_t effect_glide_step = 0;         /* 2988 */
uint8_t effect_unit_ticks = 0;          /* 298a */
uint8_t effect_unit_counter = 0;        /* 298b */
uint8_t effect_note_length = 0;         /* 298c */
uint8_t effect_length_counter = 0;      /* 298d */
uint8_t effect_random_base = 0;         /* 298e */
uint8_t effect_slide_count = 0;         /* 298f */
int8_t effect_slide_step = 0;           /* 2990 */
uint8_t effect_mode = 0;                /* 2991 script command that is going on */
uint8_t effect_active = 0;              /* 2992 FFh while a script runs */
uint8_t effect_sample = 0;              /* 2993 */
uint8_t effect_number = 0;              /* 2994 */
uint8_t unused_2995 = NOP_FILLER;
Offset effect_call_stack[SCRIPT_STACK_WORDS] = {0};   /* 2996 starts and return offsets of the scripts */
NEAR_PTR(Offset) effect_call_stack_ptr = effect_call_stack;    /* 29b6 */
