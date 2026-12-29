/* LBOOT.EXE: loads the sound driver, takes over the timer and starts the game programs one after the other.
   TRAZERE.BAT runs INTRO.EXE first; it leaves the configuration at 0000:04F0. */
#include "program.h"

/* Calls the sound driver. S00.BIN: function in AH; R42.BIN: the entry offset selects the function */
static void near call_sound_driver(uint16_t ax, uint16_t bx, Segment music)
{
    Registers r;

    r.ax = ax;
    r.bx = bx;
    r.cx = 0;
    r.dx = PARAGRAPH(music);
    r.si = r.di = r.bp = 0;
    r.ds = r.es = PARAGRAPH(SEG_DATA);
    call_with_registers(FAR_ADDRESS(sound_driver_entry), &r);
}

/* 54.6 or 18.2 interrupts per second */
static void near set_timer_divisor(uint8_t divisor_byte)
{
    outportb(PORT_PIT_CONTROL, PIT_MODE3_CH0);
    outportb(PORT_PIT_CH0, divisor_byte);
    outportb(PORT_PIT_CH0, divisor_byte);
}

static void near silence_speaker_driver(void)
{
    sound_driver_entry.offset = R42_ENTRY_SILENCE;
    call_sound_driver(0, 0, SEGMENT(0));
}

static void near start_music(void)
{
    if (sound_type >= SOUND_SPEAKER_FALLBACK) {
        silence_speaker_driver();
        sound_driver_entry.offset = 0;
        *FARPTR(uint8_t, sound_driver_entry.segment, R42_SONG_REQUEST_OFFSET) = R42_SONG_REQUEST;
    }
    else {
        call_sound_driver(sound_type == SOUND_ADLIB ? S00_INIT_ADLIB : S00_INIT_ROLAND, sound_type, music_bank_segment);
        call_sound_driver(S00_PLAY_SONG0_LOOPED, 0, SEGMENT(0));
    }
}

/* PACS\S00.BIN plus the music for the sound card, or R42.BIN alone, which is driver and music for the speaker */
static void near load_sound_files(void)
{
    uint8_t bank = MUSIC_BANK_SPEAKER;
    uint16_t i;

    if (sound_type < SOUND_SPEAKER_FALLBACK) bank = sound_type == SOUND_ROLAND ? MUSIC_BANK_ROLAND : MUSIC_BANK_ADLIB;
    fname_music_bank[MUSIC_BANK_DIGIT] = bank;
    if (sound_type < SOUND_SPEAKER_FALLBACK) {
        load_file(fname_sound_driver, sound_driver_segment);
        load_file(fname_music_bank, music_bank_segment);
    }
    else
        load_file(fname_music_bank, sound_driver_segment);
    if (sound_type >= SOUND_NONE)                               /* no sound: the driver consists of returns only */
        for (i = 0; i < DRIVER_STUB_WORDS; i++)
            FARPTR(uint16_t, sound_driver_entry.segment, sound_driver_entry.offset)[i] = RETF_RETF;
}

/* 0000 The whole program. LEGPIC shows the title and the menu; it returns with a loaded game in the save block, or without:
   then SELECT creates the characters and LEGPIC tells the story. LEGGO is the game; its exit code becomes that of LBOOT. */
void lboot_main(Segment psp_segment)
{
    DosResult block;
    void far *old_handler;
    uint8_t exit_code;

    dos_resize(psp_segment, PROGRAM_PARAGRAPHS(psp_segment));
    if (bios_comm.video_type & SIGN_BIT) dos_exit(LOW(DOS_EXIT_AX));                /* INTRO found a different machine */
    block = dos_allocate(SOUND_DRIVER_PARAS);
    if (block.failed) dos_exit(LOW(block.value));
    sound_driver_segment = SEGMENT(block.value);
    block = dos_allocate(MUSIC_BANK_PARAS);
    if (block.failed) dos_exit(LOW(block.value));
    music_bank_segment = SEGMENT(block.value);
    sound_type = bios_comm.sound_type;
    load_sound_files();
    start_music();

    old_handler = dos_get_vector(INT8_VECTOR);
    old_int8_vector.offset = POINTER_OFFSET(old_handler);
    old_int8_vector.segment = POINTER_SEGMENT(old_handler);
    dos_set_vector(INT8_VECTOR, (void far *)timer_isr);
    disable();
    set_timer_divisor(PIT_TICK_DIVISOR_BYTE);
    enable();

    save_block_segment = SEGMENT(dos_allocate(SAVE_BLOCK_PARAS).value);                  /* original bug: the result is not checked */
    bios_comm.save_segment = save_block_segment;
    *FARPTR(uint16_t, save_block_segment, 0) = SAVE_BLOCK_NEW;
    exec_program(fname_legpic);
    if (*FARPTR(uint16_t, save_block_segment, 0) != SAVE_MAGIC_LOW || *FARPTR(uint16_t, save_block_segment, 2) != SAVE_MAGIC_HIGH) {
        exec_program(fname_select);
        exec_program(fname_legpic);
    }

    disable();
    if (sound_type >= SOUND_SPEAKER_FALLBACK) silence_speaker_driver();
    else call_sound_driver(WORD(S00_FN_SHUTDOWN, 0), 0, SEGMENT(0));
    dos_set_vector(INT8_VECTOR, FAR_ADDRESS(old_int8_vector));
    set_timer_divisor(PIT_BIOS_DIVISOR_BYTE);
    enable();
    dos_free(sound_driver_segment);
    dos_free(music_bank_segment);
    exit_code = LOW(exec_program(fname_leggo));                                 /* AL after EXEC, not the exit code of LEGGO */
    dos_exit(exit_code);
}

/* 01c3 Reads a file to the start of a segment. Original bug: a missing file is not noticed */
void load_file(char *file_name, Segment dest_segment)
{
    uint16_t handle = dos_open_read(file_name).value;

    dos_read(handle, DOS_READ_MAX, FARPTR(uint8_t, dest_segment, 0));
    dos_close(handle);
}

/* 01e6 INT 8, 54.6 times per second. The BIOS gets every third interrupt */
void interrupt far timer_isr(void)
{
    if (--bios_tick_divider == 0) {
        bios_tick_divider = TICKS_PER_BIOS_TICK;
        CALL_VECTOR(old_int8_vector);
        disable();
    }
    else
        outportb(PORT_PIC_COMMAND, PIC_EOI);
    timer_tick();
}

/* 0216 The countdown the other programs wait for, and the music */
void timer_tick(void)
{
    if (bios_comm.tick_countdown != 0) bios_comm.tick_countdown--;
    call_sound_driver(WORD(S00_FN_TICK, 0), 0, SEGMENT(0));
}
