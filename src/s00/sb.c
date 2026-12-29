/* Samples on the Sound Blaster, by DMA in blocks that do not cross a 64 KB boundary. */
#include "s00.h"

/* 27f2 FAILED = the card stays busy */
bool8 sb_write_dsp(uint8_t value)
{
    uint16_t flags = _FLAGS;
    register uint16_t polls;

    disable();
    for (polls = SB_DSP_POLLS; polls != 0; polls--)
        if (!(inportb(SB_PORT_WRITE) & SB_BUSY_BIT)) {
            outportb(SB_PORT_WRITE, value);
            _FLAGS = flags;
            return OK;
        }
    _FLAGS = flags;
    return FAILED;
}

/* 265c */
static bool8 sb_reset_dsp(void)
{
    register uint16_t i;

    outportb(SB_PORT_RESET, 1);
    for (i = 3; i != 0; i--) inportb(SB_PORT_READ);
    outportb(SB_PORT_RESET, 0);
    for (i = SB_RESET_POLLS; i != 0; i--)
        if (inportb(SB_PORT_READ_STATUS) & SB_DATA_READY_BIT && inportb(SB_PORT_READ) == SB_DSP_READY) return OK;
    return FAILED;
}

/* 27da The card takes 256 - 1000000 / rate */
static bool8 set_rate(uint16_t rate)
{
    return sb_write_dsp(DSP_SET_TIME_CONSTANT) || sb_write_dsp(-divide_long(USEC_PER_SEC, rate));
}

void sb_set_sample_rate(uint16_t rate)
{
    set_rate(rate);
}

/* 293d Original bug: 0 goes to port C0h (DMA channel 4 of an AT) instead of 0Ch, which would clear the byte pointer for the next bytes */
static void dma_program_channel1(Offset offset, uint8_t page)
{
    outportb(PORT_DMA_MASK, DMA_MASK_CH1);
    outportb(PORT_DMA_C0, 0);
    outportb(PORT_DMA_MODE, DMA_MODE_CH1_SINGLE_READ);
    outportb(PORT_DMA_CH1_ADDRESS, offset);
    outportb(PORT_DMA_CH1_ADDRESS, offset >> 8);
    outportb(PORT_DMA_CH1_PAGE, page);
    outportb(PORT_DMA_CH1_COUNT, dma_block_length);
    outportb(PORT_DMA_CH1_COUNT, dma_block_length >> 8);
    outportb(PORT_DMA_MASK, DMA_UNMASK_CH1);
}

/* In 268d and 285e: the DMA controller for the next block, up to the 64 KB boundary */
static void next_block(void)
{
    Offset start = (PARAGRAPH(sample_segment) << 4) + sample_offset;
    uint8_t page = PARAGRAPH(sample_segment) + (sample_offset >> 4) >> PAGE_SHIFT;
    uint16_t length = -start;

    if (HIGH_WORD(sample_remaining) == 0 && (length == 0 || length > LOW_WORD(sample_remaining))) length = LOW_WORD(sample_remaining);
    if (length == 0) HIGH_WORD(sample_remaining)--;
    else sample_remaining -= length;
    sample_offset += length;
    if (length == 0 || sample_offset < length) sample_segment = SEGMENT(PARAGRAPH(sample_segment) + SEGMENT_64K);
    dma_block_length = length - 1;
    dma_program_channel1(start, page);
}

static bool8 start_block(void)
{
    return sb_write_dsp(DSP_DMA_OUTPUT_8BIT) || sb_write_dsp(dma_block_length) || sb_write_dsp(dma_block_length >> 8);
}

/* 2634 */
void sb_stop_sample(void)
{
    if (!sb_sample_active) return;
    sb_write_dsp(DSP_HALT_DMA);
    sb_sample_active = 0;
}

/* entry = offset of the entry in the list of samples: offset, segment, length */
static bool8 start_sample(uint16_t rate, Offset entry)
{
    uint16_t length = FARWORD(sample_bank_segment, entry + 4);

    if (rate == 0) return FAILED;
    sample_rate = rate;
    if (length == 0) return FAILED;
    sample_segment = SEGMENT(PARAGRAPH(sample_bank_segment) + FARWORD(sample_bank_segment, entry + 2));
    sample_offset = sample_bank_offset + FARWORD(sample_bank_segment, entry);
    LOW_WORD(sample_remaining) = length;
    HIGH_WORD(sample_remaining) = 0;
    if (set_rate(rate)) return FAILED;
    next_block();
    outportb(PORT_PIC_MASK, inportb(PORT_PIC_MASK) & ~PIC_IRQ7_BIT);
    return start_block();
}

/* 268d The bank has the offset of the list of samples behind the number of effects.
   Original bug: this offset is used without the offset of the bank */
bool8 sb_play_sample(uint8_t sample_number, uint16_t rate)
{
    register Offset entry = FARWORD(sample_bank_segment, sample_bank_offset + 2) + (sample_number & SAMPLE_NUMBER_MASK) * SAMPLE_ENTRY_SIZE;

    rate = scale_8_8(rate, voice_pitch_scale[0] + effect_pitch_offset);
    if (sb_sample_active) {
        sb_sample_active = 0;
        if (sb_write_dsp(DSP_HALT_DMA)) return FAILED;
    }
    sb_sample_active = ACTIVE;
    if (start_sample(rate, entry)) {
        sb_sample_active = 0;
        return FAILED;
    }
    return OK;
}

/* 25ea, 282c */
bool8 sb_init(uint8_t bank_only, Offset offset, Segment segment)
{
    sample_bank_offset = offset & PARAGRAPH_MASK;
    sample_bank_segment = SEGMENT(PARAGRAPH(segment) + (offset >> 4));
    sb_stop_sample();
    if (bank_only) return OK;
    if (sb_reset_dsp() || sb_write_dsp(DSP_SPEAKER_ON)) return FAILED;
    if (IS_NO_VECTOR(old_irq7_vector)) {
        GET_VECTOR(SB_IRQ_VECTOR, old_irq7_vector);
        SET_VECTOR(SB_IRQ_VECTOR, sb_irq_entry);
    }
    return OK;
}

/* 261d, 292a Original bug: old_irq7_vector stays, so that a second sb_init does not install the handler again */
void sb_shutdown(void)
{
    sb_stop_sample();
    if (IS_NO_VECTOR(old_irq7_vector)) return;
    RESTORE_VECTOR(SB_IRQ_VECTOR, old_irq7_vector);
}

/* 285e The end of a DMA block. Runs on the stack of the interrupted program: no pointers to local variables */
void sb_irq(void)
{
    inportb(SB_PORT_READ_STATUS);
    if (sb_sample_active && sample_remaining != 0) {
        next_block();
        start_block();
        outportb(PORT_PIC_COMMAND, PIC_EOI);
        return;
    }
    outportb(PORT_PIC_COMMAND, PIC_EOI);
    outportb(PORT_PIC_MASK, inportb(PORT_PIC_MASK) | PIC_IRQ7_BIT);
    sb_sample_active = 0;
}
