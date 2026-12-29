/* The sound: runs the native drivers when the programs call the loaded S00.BIN or R42.BIN, and emulates what they talk to: an AdLib card, the speaker
   and the MIDI interface of a Roland MT-32 (Munt with the ROMs of the user, or a real one on a MIDI output of Windows). */
#include <cmath>
#include "machine.h"
#include "../third_party/nukedopl.h"
#include "../third_party/mt32emu/mt32emu.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#endif

namespace s00 {
bool enter(pc::Registers *r);                               /* port/generated/s00_entry.cpp */
}
namespace r42 {
uint8_t player_init(void);
void player_tick(void);
}

namespace pc {

HalfRegister register_a, register_b, register_c, register_d;
uint16_t register_si, register_ds, register_flags;
void generated_interrupt(int number) { (void)number; stop_machine("a Sound Blaster is not supported"); }

/* ------------------------------------------------------------------ the drivers
   The variables of the native code are at a fixed place, so the loaded driver is copied there for the time of the call */
constexpr uint32_t S00_COPY = 0x100, S00_BYTES = 0x2f80, R42_COPY = 0x4100, R42_BYTES = 0x18d0;

void call_routine(void *routine, Registers *r)
{
    uint8_t *place = (uint8_t *)routine;
    uint16_t old_es = es;

    r->flags = 0;
#ifdef HARNESS
    if (harness::active) {
        harness::driver_call(routine, r);
    }
#endif
    if (place < memory || place >= memory + 0x100000 || place[0] == 0xcb) return;       /* LBOOT writes far returns over the driver: no sound */
    register_a.word = r->ax;
    register_b.word = r->bx;
    register_c.word = r->cx;
    register_d.word = r->dx;
    es = r->es;
    register_ds = address_of(place).segment;
    if (place[0] == 0xe8 || place[-4] == 0xe8) {            /* R42: near calls at 0 and 4 */
        bool start = place[0] == 0xe8 && place[4] != 0xe8;
        uint8_t *driver = start ? place - 4 : place;

        memcpy(storage + R42_COPY, driver, R42_BYTES);
        if (start) r->ax = (uint16_t)((r->ax & 0xff00) | r42::player_init());
        else r42::player_tick();
        memcpy(driver, storage + R42_COPY, R42_BYTES);
    } else if (place[0] == 0x1e || place[0] == 0xeb || place[0] == 0xe9 || place[0] == 0xcc) {       /* S00 */
        memcpy(storage + S00_COPY, place, S00_BYTES);
        if (s00::enter(r)) r->flags = 1;
        memcpy(place, storage + S00_COPY, S00_BYTES);           /* CCh: break point of a test */
    }
    es = old_es;
}

/* ------------------------------------------------------------------ AdLib */
static opl3_chip opl;
static uint8_t opl_index, opl_timers;
static int opl_timer_reads = -1;                            /* reads since timer 1 was started */

/* ------------------------------------------------------------------ MPU-401 */
static uint8_t mpu_answers[8], midi_message[3];
static int mpu_answer_count, midi_bytes;
static uint8_t sysex[1024];
static int sysex_bytes;
static MT32Emu::Synth *synth;
static MT32Emu::SampleRateConverter *synth_output;
constexpr int RATE = 48000;
#ifdef _WIN32
static HMIDIOUT midi_out;
#endif

static bool midi_open()
{
#ifdef HARNESS
    if (harness::active) return harness::sound_card(1);
#endif
#ifdef _WIN32
    if (midi_out) return true;
#endif
    return synth != nullptr;
}

/* The two ROMs, of the MT-32 or else of the CM-32L, which has the same sounds and more */
static bool open_synth(const char *folder)
{
    static const char *const names[2] = {"MT32", "CM32L"};
    char path[1200];

    for (const char *name : names) {
        auto *control = new MT32Emu::FileStream, *pcm = new MT32Emu::FileStream;     /* the synthesizer keeps using them */

        snprintf(path, sizeof(path), "%s/%s_CONTROL.ROM", folder, name);
        if (!control->open(path)) continue;
        snprintf(path, sizeof(path), "%s/%s_PCM.ROM", folder, name);
        if (!pcm->open(path)) continue;
        const MT32Emu::ROMImage *control_rom = MT32Emu::ROMImage::makeROMImage(control), *pcm_rom = MT32Emu::ROMImage::makeROMImage(pcm);
        if (!control_rom->getROMInfo() || !pcm_rom->getROMInfo()) continue;         /* not known: a damaged or another file */
        synth = new MT32Emu::Synth;
        if (synth->open(*control_rom, *pcm_rom, MT32Emu::SampleRateConverter::getBestAnalogOutputMode(RATE))) {
            synth_output = new MT32Emu::SampleRateConverter(*synth, RATE, MT32Emu::SamplerateConversionQuality_GOOD);
            return true;
        }
        delete synth;
        synth = nullptr;
    }
    return false;
}

bool mt32_ready(const char *folder)
{
    if (open_synth(folder)) return true;
#ifdef _WIN32
    MIDIOUTCAPSA caps;

    for (UINT i = 0; i < midiOutGetNumDevs(); i++)          /* not the General MIDI synthesizer of Windows: it has other instruments */
        if (midiOutGetDevCapsA(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR && !strstr(caps.szPname, "Microsoft GS")
            && midiOutOpen(&midi_out, i, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) return true;
    midi_out = nullptr;
#endif
    return false;
}

static void midi_send_sysex()
{
    if (synth) {
        synth->playSysexNow(sysex, sysex_bytes);
        sysex_bytes = 0;
        return;
    }
#ifdef _WIN32
    MIDIHDR header = {};

    header.lpData = (char *)sysex;
    header.dwBufferLength = header.dwBytesRecorded = (DWORD)sysex_bytes;
    if (midiOutPrepareHeader(midi_out, &header, sizeof(header)) == MMSYSERR_NOERROR) {
        midiOutLongMsg(midi_out, &header, sizeof(header));
        while (midiOutUnprepareHeader(midi_out, &header, sizeof(header)) == MIDIERR_STILLPLAYING) Sleep(1);
    }
#endif
    sysex_bytes = 0;
}

static void midi_byte(uint8_t value)
{
    int length;

    if (value == 0xf0 || (sysex_bytes != 0 && (!(value & 0x80) || value == 0xf7))) {
        if (value == 0xf0) sysex_bytes = 0;
        if (sysex_bytes < (int)sizeof(sysex)) sysex[sysex_bytes++] = value;
        if (value == 0xf7) midi_send_sysex();
        return;
    }
    if (value & 0x80) midi_bytes = 0;
    else if (midi_bytes == 0) midi_bytes = 1;               /* running status */
    midi_message[midi_bytes++] = value;
    length = (midi_message[0] & 0xe0) == 0xc0 ? 2 : 3;
    if (midi_bytes < length) return;
    if (synth) synth->playMsgNow(midi_message[0] | midi_message[1] << 8 | (length == 3 ? midi_message[2] << 16 : 0));
#ifdef _WIN32
    if (midi_out) midiOutShortMsg(midi_out, midi_message[0] | midi_message[1] << 8 | (length == 3 ? midi_message[2] << 16 : 0));
#endif
    midi_bytes = 0;
}

/* ------------------------------------------------------------------ ports */
static uint8_t speaker_gate;
static uint16_t speaker_divisor;
static bool speaker_high_next;

void sound_out(uint16_t port, uint8_t value)
{
    switch (port) {
    case 0x388: opl_index = value; break;
    case 0x389:
        if (opl_index == 4) {
            if (value & 0x80) opl_timers = 0;
            else if ((value & 0x41) == 1) opl_timer_reads = 0;
            else opl_timer_reads = -1;
        }
        OPL3_WriteReg(&opl, opl_index, value);
        break;
    case 0x42:
        speaker_divisor = speaker_high_next ? (uint16_t)((speaker_divisor & 0xff) | value << 8) : (uint16_t)((speaker_divisor & 0xff00) | value);
        speaker_high_next = !speaker_high_next;
        break;
    case 0x43: if (value >> 6 == 2) speaker_high_next = false; break;
    case 0x61: speaker_gate = value & 3; break;
    case 0x330: midi_byte(value); break;
    case 0x331: if (mpu_answer_count < 8) mpu_answers[mpu_answer_count++] = 0xfe; break;
    }
}

uint8_t sound_in(uint16_t port)
{
    uint8_t value;

    switch (port) {
    case 0x388:
#ifdef HARNESS
        if (harness::active && !harness::sound_card(0)) return 0xff;
#endif
        if (opl_timer_reads >= 0 && ++opl_timer_reads > 60) opl_timers = 0xc0;
        return opl_timers | 6;
    case 0x331: return midi_open() ? (mpu_answer_count ? 0 : 0x80) : 0xff;
    case 0x330:
        if (mpu_answer_count == 0) return 0xff;
        value = mpu_answers[0];
        memmove(mpu_answers, mpu_answers + 1, --mpu_answer_count);
        return value;
    }
    return 0xff;
}

/* ------------------------------------------------------------------ samples */
/* The part of a sample in which the square wave is high; this keeps high notes clean */
static double square_area(double from, double to)
{
    auto high = [](double x) { double whole = floor(x), part = x - whole; return whole * 0.5 + (part < 0.5 ? part : 0.5); };
    return (high(to) - high(from)) / (to - from);
}

void sound_reset()
{
    OPL3_Reset(&opl, RATE);
    opl_timers = 0;
    opl_timer_reads = -1;
    speaker_gate = 0;
}

void sound_tick()
{
    static int16_t samples[RATE / 10 * 2];
    static double left_over, phase;
    double exact = left_over + (double)RATE * timer_divisor() / 1193182.0, step;
    int count = (int)exact, i, side, mono, sum;
    int16_t pair[2];

    left_over = exact - count;
    step = speaker_divisor > 20 ? 1193182.0 / speaker_divisor / RATE : 0;
    if (synth_output) synth_output->getOutputSamples(samples, count);
    else memset(samples, 0, count * 4);
    for (i = 0; i < count; i++) {
        OPL3_GenerateResampled(&opl, pair);
        mono = pair[0] * 5;
        if (speaker_gate == 3 && step != 0) mono += (int)((square_area(phase, phase + step) - 0.5) * 9000);
        phase += step;
        if (phase >= 1) phase -= floor(phase);
        for (side = 0; side < 2; side++) {
            sum = samples[i * 2 + side] + mono;
            samples[i * 2 + side] = (int16_t)(sum > 32767 ? 32767 : sum < -32768 ? -32768 : sum);
        }
    }
    host_audio(samples, count);
}

}
