/* Sound effects made of samples: scripts in the sample bank. The game has no such bank. */
#include "s00.h"

#define SCRIPT_BYTE FARBYTE(sample_bank_segment, script++)

static void restart_counters(void)
{
    effect_unit_counter = effect_unit_ticks;
    effect_length_counter = effect_note_length;
}

/* 231f driver_result: 0 = the effect has no song */
bool8 sb_start_effect(uint8_t effect)
{
    register Offset entry = sample_bank_offset;

    LOW_BYTE(driver_result) = 0;
    if (effect >= FARBYTE(sample_bank_segment, entry)) return FAILED;
    effect_number = effect;
    entry += (effect + 1) * 4;
    LOW_BYTE(driver_result) = FARBYTE(sample_bank_segment, entry + 2);
    effect_pitch_offset = FARBYTE(sample_bank_segment, entry + 3);
    effect_call_stack[0] = FARWORD(sample_bank_segment, entry);
    effect_script_offset = effect_call_stack[0];
    effect_call_stack_ptr = effect_call_stack + 1;
    effect_unit_ticks = effect_note_length = effect_mode = 0;
    restart_counters();
    effect_random_base = EFFECT_RANDOM_BASE;
    effect_active = ACTIVE;
    return OK;
}

/* 256b */
static void effect_play_note(uint8_t code)
{
    effect_note_rate = *(uint16_t *)((uint8_t *)note_sample_rates + code - SCRIPT_FIRST_NOTE);
    sb_play_sample(effect_sample, effect_note_rate);
    restart_counters();
}

/* 23e6 Executes commands up to one that takes time. (Commands from 9 on do not exist: the original jumps somewhere) */
static void run_script(void)
{
    register Offset script = effect_script_offset;    /* in the sample bank */
    uint8_t command;

    effect_mode = 0;
    for (;;) {
        command = SCRIPT_BYTE;
        if (command >= SCRIPT_FIRST_NOTE) {
            effect_script_offset = script;
            effect_play_note(command);
            return;
        }
        switch (command) {
        case SCRIPT_NOTE_LENGTH:
            effect_note_length = effect_length_counter = SCRIPT_BYTE;
            break;
        case SCRIPT_REST:
            effect_script_offset = script;
            restart_counters();
            return;
        case SCRIPT_TEMPO:
            effect_unit_ticks = effect_unit_counter = SCRIPT_BYTE;
            break;
        case SCRIPT_LOOP:
            script = effect_call_stack_ptr[-1];
            break;
        case SCRIPT_CALL:
            command = SCRIPT_BYTE;
            if (command >= FARBYTE(sample_bank_segment, sample_bank_offset)) break;
            *effect_call_stack_ptr++ = script;
            script = FARWORD(sample_bank_segment, sample_bank_offset + (command + 1) * 4);
            *effect_call_stack_ptr++ = script;
            break;
        case SCRIPT_RETURN:
            if (effect_call_stack_ptr <= effect_call_stack + 1) {
                effect_active = 0;
                return;
            }
            effect_call_stack_ptr -= 2;
            script = *effect_call_stack_ptr;
            break;
        case SCRIPT_SLIDE:
            effect_mode = SCRIPT_SLIDE;
            effect_slide_rate = FARWORD(sample_bank_segment, script);
            script += 2;
            effect_slide_count = SCRIPT_BYTE;
            effect_slide_step = SCRIPT_BYTE;
            effect_script_offset = script;
            sb_play_sample(effect_sample, effect_slide_rate);
            return;
        case SCRIPT_SELECT_SAMPLE:
            effect_sample = SCRIPT_BYTE;
            break;
        case SCRIPT_STOP_SAMPLE:
            sb_stop_sample();
            break;
        default:
            return;
        }
    }
}

/* 24d8 One tick of a slide: a new rate for the sample that plays */
static void slide_step(void)
{
    uint16_t flags;

    effect_slide_count--;
    flags = _FLAGS;
    disable();
    if (sb_sample_active) {
        sb_write_dsp(DSP_HALT_DMA);
        sb_set_sample_rate(effect_slide_rate);
        sb_write_dsp(DSP_CONTINUE_DMA);
    }
    _FLAGS = flags;
    effect_slide_rate += effect_slide_step;
}

/* 2384 */
void sb_sequencer_tick(void)
{
    if (!effect_active) return;
    if (effect_mode == SCRIPT_SLIDE) {
        if (effect_slide_count) {
            slide_step();
            return;
        }
    }
    else if (effect_unit_counter) {                             /* 23a0 */
        effect_unit_counter--;
        return;
    }
    else if (effect_length_counter) {
        effect_length_counter--;
        effect_unit_counter = effect_unit_ticks;
        return;
    }
    run_script();
}
