/* Time, keyboard and mouse. The game waits by reading a variable that an interrupt changes. Here the interrupts that are due run at exactly
   these reads (see POLLED in port/include/platform.h), so the program and its interrupts never run at the same time. */
#include <cstdarg>
#include "machine.h"

namespace pc {

constexpr uint64_t PIT_NANOSECONDS_65536 = 54925400;        /* 65536 / 1193182 s */
constexpr uint64_t FRAME_NANOSECONDS = 14268000;            /* 70 pictures a second */
constexpr uint64_t RETRACE_NANOSECONDS = 1000000;
constexpr int MOST_LATE_TICKS = 4;

bool in_interrupt;
int mouse_x = 160, mouse_y = 100, mouse_buttons;
static uint8_t keyboard_data, keyboard_control, timer_low, timer_high_next;
static uint32_t divisor = 0x10000;
static uint64_t next_tick;
static uint32_t reads, patience = 500;                      /* reads since the last tick; after so many the program is waiting */

uint32_t timer_divisor() { return divisor; }

void run_interrupt_routine(void *routine)
{
    if ((uint8_t *)routine >= memory + 0xf0000 && (uint8_t *)routine < memory + 0x100000) return;     /* of the BIOS */
    ((void (*)())routine)();
}

static void interrupt_number(int number)
{
    uint16_t offset, segment;

    memcpy(&offset, memory + number * 4, 2);
    memcpy(&segment, memory + number * 4 + 2, 2);
    in_interrupt = true;
    run_interrupt_routine(at(segment, offset));
    in_interrupt = false;
}

void key_code(uint8_t code)
{
    keyboard_data = code;
    interrupt_number(9);
}

void timer_interrupt() { interrupt_number(8); }

/* Runs what is due; true when the timer has ticked */
static bool run_ticks()
{
    uint64_t now = host_time(), length = PIT_NANOSECONDS_65536 * divisor / 65536;
    bool ticked = false;

    if (next_tick == 0 || now > next_tick + length * MOST_LATE_TICKS) next_tick = now;
    while (now >= next_tick) {
        next_tick += length;
        host_poll();
        timer_interrupt();
        sound_tick();
        ticked = true;
    }
    if (ticked) {
        reads = 0;
        patience = 300 + (uint32_t)(host_time() / 64 % 700);        /* LEGGO draws random numbers while it waits: their count must differ */
    }
    return ticked;
}

void look_at(const void *variable)
{
    const Watch *w;

    if (in_interrupt) return;
#ifdef HARNESS
    if (harness::active) {
        harness::look(variable);
        return;
    }
#endif
    for (w = program->watches; w->kind && w->place() != variable; w++) ;
    if (!w->kind || run_ticks() || ++reads < patience) return;
    host_sleep_until(next_tick);
    run_ticks();
}

void showing_frame(const char *function)
{
    if (in_interrupt) return;
#ifdef HARNESS
    if (harness::active) {
        harness::frame(function);
        return;
    }
#endif
    (void)function;
    run_ticks();
}

/* Input status of the video card: bit 3 is the vertical retrace. Who asks outside of it is waiting for the next one */
static uint8_t video_status()
{
    static bool toggle;
    uint64_t now, next;

#ifdef HARNESS
    if (harness::active) return (toggle = !toggle) ? 8 : 0;
#endif
    if (in_interrupt) return (toggle = !toggle) ? 8 : 0;
    run_ticks();
    now = host_time();
    if (now % FRAME_NANOSECONDS < RETRACE_NANOSECONDS) return 8;
    next = now - now % FRAME_NANOSECONDS + FRAME_NANOSECONDS;
    if (toggle) host_sleep_until(next_tick != 0 && next_tick < next ? next_tick : next);
    toggle = true;
    return 0;
}

uint8_t in_byte(uint16_t port)
{
#ifdef HARNESS
    if (harness::direct) return harness::port_in(port);
#endif
    if (port == 0x60) return keyboard_data;
    if (port == 0x61) return keyboard_control;
    if (port == 0x3da) return video_status();
    if (port >= 0x3c0 && port < 0x3e0) return video_in(port);
    return sound_in(port);
}

void out_word(uint16_t port, uint16_t value)
{
#ifdef HARNESS
    if (harness::direct) {
        harness::port_out(port, value, 2);
        return;
    }
#endif
    out_byte(port, (uint8_t)value);
    out_byte((uint16_t)(port + 1), (uint8_t)(value >> 8));
}

void out_byte(uint16_t port, uint8_t value)
{
#ifdef HARNESS
    if (harness::direct) {
        harness::port_out(port, value, 1);
        return;
    }
#endif
    switch (port) {
    case 0x20: return;                                      /* end of interrupt */
    case 0x43: if (value >> 6 == 0) { timer_high_next = 0; return; } break;
    case 0x40:
        if (!timer_high_next) timer_low = value;
        else divisor = (timer_low | value << 8) ? (uint32_t)(timer_low | value << 8) : 0x10000;
        timer_high_next = !timer_high_next;
        return;
    case 0x61: keyboard_control = value; break;
    }
    if (port >= 0x3c0 && port < 0x3e0) video_out(port, value);
    else sound_out(port, value);
}

void stop_machine(const char *format, ...)
{
#ifdef HARNESS
    if (harness::direct) harness::halt(9);
#endif
    char text[400];
    va_list a;

    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    fprintf(stderr, "%s\n", text);
    fflush(stderr);
    host_error(text);
    exit(3);
}

}
