/* The test interface (Trazere.exe --test, scripts/lockstep.py --b port): does what scripts/scenarios/lsgate.asm does to the original program. Time is a number of ticks that pass
   when the program looks at the clock or the keyboard, everything is logged as events, and at chosen events the program stops and its complete data go to
   scripts/lockstep.py. The control block has the layout of the one in lsgate.asm.

   Protocol on standard input and output, binary:   w ADDRESS LENGTH\n bytes    write memory; addresses from CB_ADDRESS on mean the control block
                                                    c NAME N WORDS...\n         call a function of the program at the next event
                                                    g\n                         go on to the next stop; the answer is that of send_stop() */
#ifdef HARNESS
#include <fcntl.h>
#include <io.h>
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include <windows.h>
#include "machine.h"
#include "call.h"

namespace leggo { extern const pc::Program description; void int8_timer_handler(); }
namespace select { extern const pc::Program description; }
namespace legpic { extern const pc::Program description; }
namespace intro { extern const pc::Program description; }
namespace lboot { extern const pc::Program description; }

namespace pc {
namespace harness {

bool active;
constexpr uint32_t CB_ADDRESS = 0x1000000, CB_BYTES = 0x2910;
enum { EV_WAIT = 1, EV_IDLE, EV_PRES, EV_SITE, EV_SND, EV_DOS, EV_EXIT = 9, EV_CALL = 11, EV_VID, EV_EXEC };
enum { ABSOLUTE = 1, OWN_TICK = 2, DOS_MEMORY = 4 };

static uint8_t cb[CB_BYTES];
#define WORD_AT(offset) (*(uint16_t *)(cb + (offset)))
#define LONG_AT(offset) (*(uint32_t *)(cb + (offset)))
static uint16_t &stop_reason = WORD_AT(6), &stop_mask = WORD_AT(8), &stop_count = WORD_AT(0xa), &idle_limit = WORD_AT(0x14), &q_head = WORD_AT(0x22), &q_tail = WORD_AT(0x24),
    &q_wait = WORD_AT(0x26), &driver_seg = WORD_AT(0x8c), &allocs = WORD_AT(0x94), &arena_seg = WORD_AT(0x96), &exit_code = WORD_AT(0x98), &load_seg = WORD_AT(0x62),
    &arena_top = WORD_AT(0x66), &arena_end = WORD_AT(0x68);
static uint32_t &ticks = LONG_AT(0xc), &ev_total = LONG_AT(0x10);
static uint8_t &sound_type = cb[0x92];
constexpr int QUEUE = 0xb0, RING = 0x890, FAULTS = 0x2890;

static uint16_t idle_count, flags, main_load;
static bool in_tick, idle_fired, with_faults;
static uint8_t last_countdown, fault_mark;
static int wanted_bytes = -1;
static uint16_t written_file;
static uint32_t image_bytes, arena_bytes;
static const Program *main_program;
static bool trace;                                          /* HARNESS_TRACE=1: all events to standard error */
static char call_name[64];
static uint16_t call_words[16];

/* ------------------------------------------------------------------ harness.dll for scripts/check_port.py: calls of single functions */
struct Hooks {
    int (*in)(int port);
    void (*out)(int port, int value, int bytes);
    int (*poll)();                                          /* a polled variable is read: 1 the timer ticks, 2 end of the call */
    int (*present)();                                       /* present_screen begins: 1 end of the call */
    int (*interrupt)(int number, Registers *r);             /* 1 it is answered, 2 end of the program; number + 100h: called by an interrupt */
};
struct Halt { int reason; };
static Hooks hooks;
bool direct;

uint8_t port_in(uint16_t port) { return (uint8_t)hooks.in(port); }
void port_out(uint16_t port, uint16_t value, int bytes) { if (!in_interrupt) hooks.out(port, value, bytes); }
void halt(int reason) { throw Halt{reason}; }

bool interrupt(int number, Registers *r)
{
    int answer = hooks.interrupt(in_interrupt ? number | 0x100 : number, r);

    if (answer == 2) halt(3);
    return answer != 0;
}

static void poll()
{
    int answer = hooks.poll();

    if (answer == 2) halt(2);
    if (answer != 1) return;
    in_interrupt = true;
    leggo::int8_timer_handler();
    in_interrupt = false;
}

/* The game with the load segment; the result is the address 0000:0000 */
extern "C" __declspec(dllexport) uint8_t *check_start(uint16_t load, const Hooks *h)
{
    direct = active = true;
    hooks = *h;
    program = main_program = &leggo::description;
    memory = storage + program->base - load * 16;
    planar = false;
    return memory;
}

/* 0 returned, -1 no such function, otherwise reason | detail << 8: 1 restart_at, 2 polls, 3 end of the program, 4 present, 9 stop_machine */
extern "C" __declspec(dllexport) int check_call(const char *name, const uint16_t *stack, uint8_t *result)
{
    const Function *f;
    Result r = {};

    in_interrupt = false;
    for (f = program->functions; f->name && strcmp(f->name, name); f++) ;
    if (!f->name) return -1;
    try {
        f->call(stack, &r);
    } catch (const Restart &e) {
        return 1 | e.place << 8;
    } catch (const ProgramEnd &e) {
        return 3 | e.code << 8;
    } catch (const Halt &e) {
        return e.reason;
    }
    memcpy(result, r.bytes, sizeof(r.bytes));
    return 0;
}

extern "C" __declspec(dllexport) int check_driver(uint32_t place, Registers *r)
{
    try {
        call_routine(memory + place, r);
    } catch (const Halt &e) {
        return e.reason;
    }
    return 0;
}

/* ------------------------------------------------------------------ stops */
static void put(const void *data, uint32_t bytes) { fwrite(&bytes, 4, 1, stdout); fwrite(data, 1, bytes, stdout); }

static void send_stop()
{
    const uint8_t mode[4] = {(uint8_t)video_mode};
    uint8_t *low = cb + 0xa0;

    memcpy(low, memory + 0x4f0, 8);
    memcpy(low + 8, memory + 0x200, 4);
    memcpy(low + 12, memory + 0x463, 4);
    put(cb, 0x2890);
    put(memory + main_load * 16, image_bytes);
    put(memory + arena_seg * 16, arena_bytes);
    put(mode, 4);
    put(vga, sizeof(vga));
    put(memory + 0xa0000, 0x10000);
    put(memory + 0xb8000, 0x8000);
    put(dac, sizeof(dac));
    put(attribute, sizeof(attribute));
    fflush(stdout);
}

/* Commands until the next "go on" */
static void take_commands()
{
    char line[400];
    unsigned address, length;
    int used, i, n, count;
    uint8_t *to;

    while (fgets(line, sizeof(line), stdin)) {
        if (line[0] == 'g') return;
        if (line[0] == 'w' && sscanf(line + 1, "%x %x", &address, &length) == 2) {
            to = address >= CB_ADDRESS ? cb + (address - CB_ADDRESS) : memory + address;
            if (address >= CB_ADDRESS ? address - CB_ADDRESS + length > CB_BYTES : address + length > 0x110000) stop_machine("write to %x", address);
            if (fread(to, 1, length, stdin) != length) break;
        } else if (line[0] == 'c' && sscanf(line + 1, "%63s %d%n", call_name, &count, &used) == 2) {
            for (used++, i = 0; i < count && i < 16; i++, used += n) if (sscanf(line + used, "%hx%n", &call_words[i], &n) != 1) break;
        } else
            stop_machine("command %s", line);
    }
    if (feof(stdin) || ferror(stdin)) _exit(0);             /* lockstep.py has ended */
}

static void event(uint8_t type, uint8_t sub = 0, uint16_t a = 0, uint16_t b = 0, uint16_t c = 0, uint16_t d = 0)
{
    uint16_t record[8] = {(uint16_t)(type | sub << 8), a, b, c, d, 0, load_seg, (uint16_t)ticks};

    memcpy(cb + RING + (ev_total++ & 511) * 16, record, 16);
    if (trace) fprintf(stderr, "%s: event %d/%02x %04x %04x %04x %04x tick %u\n", program ? program->name : "", type, sub, a, b, c, d, ticks);
    if (!(stop_mask >> type & 1)) return;
    if (type == EV_IDLE) stop_count = 1;
    if (--stop_count != 0) return;
    stop_reason = type;
    send_stop();
    take_commands();
}

/* ------------------------------------------------------------------ time */
static void tick()
{
    const uint16_t *entry;
    uint16_t countdown;

    in_tick = true;
    if (q_wait != 0) q_wait--;
    else
        while (q_head != q_tail) {
            entry = &WORD_AT(QUEUE + q_head);
            q_head += 8;
            idle_count = 0;
            idle_fired = false;
            if (entry[0] == 1) key_code((uint8_t)entry[1]);
            else if (entry[0] == 2) {
                mouse_x = entry[1];
                mouse_y = entry[2];
                mouse_buttons = entry[3] & 0xff;
            } else if (entry[1] != 0) {
                q_wait = entry[1] - 1;
                break;
            }
        }
    ticks++;
    if (flags & OWN_TICK) {
        memcpy(&countdown, memory + 0x4f6, 2);
        if (countdown != 0) countdown--;
        memcpy(memory + 0x4f6, &countdown, 2);
    }
    timer_interrupt();
    in_tick = false;
}

static uint8_t countdown()
{
    const Watch *w;

    for (w = program->watches; w->kind; w++) if (w->kind == 't') return *(const uint8_t *)w->place();
    return memory[0x4f6];
}

static void do_call()
{
    char name[64];
    const Function *f;
    Result result = {};

    if (!call_name[0]) return;
    strcpy(name, call_name);
    call_name[0] = 0;
    for (f = program->functions; f->name && strcmp(f->name, name); f++) ;
    if (!f->name) stop_machine("no function %s", name);
    f->call(call_words, &result);
    event(EV_CALL);
}

static void reset_idle() { idle_count = 0; idle_fired = false; }

void look(const void *variable)
{
    const Watch *w;

    if (direct) {
        poll();
        return;
    }
    if (in_tick) return;
    for (w = program->watches; w->kind && w->place() != variable; w++) ;
    if (!w->kind) return;
    if (w->kind == 't') {
        if (countdown() > last_countdown) {
            last_countdown = countdown();
            event(EV_WAIT);
            do_call();
        }
        reset_idle();
        tick();
        last_countdown = countdown();
        return;
    }
    if ((++idle_count & 15) != 0) return;
    if (idle_count >= idle_limit && !idle_fired && q_head == q_tail && q_wait == 0) {
        idle_fired = true;
        event(EV_IDLE);
        do_call();
    }
    tick();
    last_countdown = countdown();
}

void frame(const char *function)
{
    if (direct) {
        if (!in_interrupt && !strcmp(function, "present_screen") && hooks.present()) halt(4);
        return;
    }
    if (in_tick) return;
    if (!strcmp(function, "present_screen")) {
        event(EV_PRES);
        return;
    }
    event(EV_WAIT);
    do_call();
    reset_idle();
    tick();
}

/* ------------------------------------------------------------------ functions chosen by the scenario: break points, as in the original */
struct Site { uint8_t *address, original; };
static Site sites[16];
static int site_count, step_over = -1;

static void put_code(uint8_t *address, uint8_t value)
{
    DWORD old;

    VirtualProtect(address, 1, PAGE_EXECUTE_READWRITE, &old);
    *address = value;
    VirtualProtect(address, 1, old, &old);
    FlushInstructionCache(GetCurrentProcess(), address, 1);
}

static LONG CALLBACK exception(EXCEPTION_POINTERS *e)
{
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_SINGLE_STEP && step_over >= 0) {
        put_code(sites[step_over].address, 0xcc);
        step_over = -1;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_BREAKPOINT)
        for (int i = 0; i < site_count; i++)
            if (e->ExceptionRecord->ExceptionAddress == sites[i].address) {
                if (!in_tick) event(EV_SITE, (uint8_t)(i + 1));
                put_code(sites[i].address, sites[i].original);
                e->ContextRecord->EFlags |= 0x100;
                step_over = i;
                return EXCEPTION_CONTINUE_EXECUTION;
            }
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
        fprintf(stderr, "access violation at Trazere.exe+%llx, address %llx, storage %llx\n", (unsigned long long)((uint8_t *)e->ExceptionRecord->ExceptionAddress - (uint8_t *)GetModuleHandleA(nullptr)),
            (unsigned long long)e->ExceptionRecord->ExceptionInformation[1], (unsigned long long)storage);
    return EXCEPTION_CONTINUE_SEARCH;
}

static void add_site(const char *name)
{
    const Function *f;

    for (f = main_program->functions; f->name && strcmp(f->name, name); f++) ;
    if (!f->name || site_count == 16) stop_machine("no function %s", name);
    sites[site_count++] = {(uint8_t *)f->address, *(uint8_t *)f->address};
    put_code((uint8_t *)f->address, 0xcc);
}

/* ------------------------------------------------------------------ DOS */
static uint8_t *find_fault(uint8_t function, const char *name)
{
    size_t length = name ? strlen(name) : 0;

    for (uint8_t *f = cb + FAULTS; with_faults && f < cb + FAULTS + 128; f += 16) {
        uint16_t &skip = *(uint16_t *)(f + 2), &times = *(uint16_t *)(f + 4);

        if (f[0] != function) continue;
        if (*(uint32_t *)(f + 8) != 0 && (length < 8 || memcmp(name + length - 8, f + 8, 4) != 0)) continue;
        if (skip != 0) { skip--; continue; }
        if (times == 0) continue;
        if (times != 0xffff) times--;
        return f;
    }
    return nullptr;
}

void dos_before(Registers *r, bool *handled)
{
    uint8_t function = (uint8_t)(r->ax >> 8), answer, *f = find_fault(function, function == 0x3c || function == 0x3d || function == 0x41 ? (char *)at(r->ds, r->dx) : nullptr);
    uint16_t value;

    if (f) {
        value = *(uint16_t *)(f + 6);
        fault_mark = 0x80;
        *handled = true;
        switch (f[1]) {
        case 1:                                             /* fewer bytes */
            wanted_bytes = r->cx;
            if (r->cx > value) r->cx = value;
            *handled = false;
            return;
        case 2:
            r->bx = value;
            r->ax = 1;
            r->cx = 512;
            r->dx = 2880;
            return;
        case 3:
            answer = program->critical_error ? program->critical_error() : 0;
            event(EV_DOS, 0xa4, answer);
            if (answer == 0) { fault_mark = 0; *handled = false; break; }
        default:
            r->ax = value;
            r->flags |= 1;
            if (function == 0x48 && allocs >= 1) { driver_seg = 0; sound_type = 2; }
            return;
        }
    }
    if (flags & DOS_MEMORY) {
        if (function == 0x4c && program != main_program) { event(EV_DOS, 0x4c, r->ax); throw ProgramEnd{(uint8_t)r->ax}; }
    } else if (function == 0x48) {
        *handled = true;
        if (arena_top + r->bx + 1 <= arena_end) {
            r->ax = arena_top;
            arena_top += r->bx + 1;
            note_block(r->ax, r->bx);
            if (++allocs == 2 && sound_type < 2) driver_seg = r->ax;
        } else {
            r->bx = arena_end - arena_top;
            r->ax = 8;
            r->flags |= 1;
        }
    } else if (function == 0x49)
        *handled = true;
    if (function == 0x4c) {
        exit_code = r->ax;
        stop_mask |= 1 << EV_EXIT;
        stop_count = 1;
        event(EV_EXIT, 0x4c);
        _exit(0);
    }
}

void dos_after(uint16_t ax, Registers *r)
{
    uint8_t function = (uint8_t)(ax >> 8);
    uint16_t c = 0, d = 0;

    if (wanted_bytes >= 0) r->cx = (uint16_t)wanted_bytes;
    wanted_bytes = -1;
    if (flags & DOS_MEMORY) {
        if (function == 0x49 && r->es == driver_seg) driver_seg = 0;
        if (function == 0x48 && !(r->flags & 1)) {
            if (program == main_program && r->bx == 0xf00) arena_seg = r->ax;
            if (r->bx == 0x2f8 && sound_type < 2) driver_seg = r->ax;
        }
    }
    reset_idle();
    if (function == 0x3c || function == 0x3d || function == 0x41) {
        const char *name = (const char *)at(r->ds, r->dx);
        size_t n = strlen(name);
        if (n >= 8) { memcpy(&c, name + n - 8, 2); memcpy(&d, name + n - 6, 2); }
    }
    if (function == 0x3c && !(r->flags & 1)) written_file = r->ax;
    if (function == 0x3e && r->bx == written_file && !fault_mark) {         /* DOSBox asks itself for date and time when such a file is closed */
        written_file = 0;
        event(EV_DOS, 0x2a);
        event(EV_DOS, 0x2c);
        function = 0x2c;
    }
    event(EV_DOS, function | fault_mark, r->ax, r->cx, c, d);
    fault_mark = 0;
    if (driver_seg != 0 && function == 0x3e) memory[driver_seg * 16] = 0xcc;        /* the original has a break point there */
}

void disk_call(Registers *r)
{
    uint8_t *f;
    uint16_t ax = r->ax;

    if (!with_faults) return;
    f = find_fault(0x13, nullptr);
    if (f) {
        r->flags |= 1;
        r->ax = (uint16_t)((ax & 0xff) | f[6] << 8);
    }
    event(EV_DOS, (uint8_t)(0x13 | (f ? 0x80 : 0)), ax, r->dx);
}

void video_call(const Registers *r)
{
    uint16_t d = r->dx;
    uint8_t function = (uint8_t)(r->ax >> 8), sub = (uint8_t)r->ax;
    const uint8_t *table;
    int n;

    if (main_program == &leggo::description) return;
    if (function == 0x10 && (sub == 2 || sub == 0x12)) {
        table = at(r->es, r->dx);
        for (d = 0, n = sub == 2 ? 17 : r->cx * 3; n > 0; n--) d = (uint16_t)((uint16_t)(d << 3 | d >> 13) + *table++);
    }
    event(EV_VID, function, r->ax, r->bx, r->cx, d);
}

void driver_call(const void *routine, const Registers *r)
{
    if (driver_seg != 0 && routine == memory + driver_seg * 16 && r->ax >> 8 != 2 && memory[driver_seg * 16] == 0xcc) event(EV_SND, 0, r->ax, r->bx, r->cx, r->dx);
}

void execute(const char *name, int stage)
{
    static uint16_t environment, largest;
    uint16_t c = 0, d = 0;
    size_t n = strlen(name);

    if (stage == 0) {
        memcpy(&c, name + n - 8, 2);
        memcpy(&d, name + n - 6, 2);
        event(EV_EXEC, 0x4b, 0, 0, c, d);
    } else if (stage == 1) {
        const Program *p = !strcmp(name, "LEGPIC.EXE") ? &legpic::description : !strcmp(name, "SELECT.EXE") ? &select::description : &leggo::description;
        load_seg = load_segment(p);
        last_countdown = 0;
        allocate_block(0x47, &environment, &largest);       /* the copy of the environment that DOS makes */
    } else {
        free_block(environment);
        load_seg = main_load;
        event(EV_EXEC, 0x4b, 1);
    }
}

/* ------------------------------------------------------------------ start */
static uint32_t read_file(const char *name, void *to, uint32_t most)
{
    char path[1100];
    FILE *f;
    uint32_t n;

    snprintf(path, sizeof(path), "%s/%s", game_directory, name);
    if (!(f = fopen(path, "rb"))) return 0;
    n = (uint32_t)fread(to, 1, most, f);
    fclose(f);
    return n;
}

bool sound_card(int type) { return sound_type == type; }

/* PROGRAM DIRECTORY LOAD ARENA IMAGE_BYTES ARENA_BYTES FAULTS LOW463 FREE_TOP FUNCTIONS... */
int main(int argc, char **argv)
{
    static const Program *const all[] = {&leggo::description, &select::description, &legpic::description, &intro::description, &lboot::description};
    uint16_t settings[4] = {0, 0x1e10, 0xff, 0};
    uint32_t low;
    int mode, video;

    _setmode(0, _O_BINARY);
    _setmode(1, _O_BINARY);
    if (argc < 9) return 2;
    trace = getenv("HARNESS_TRACE") != nullptr;
    for (auto p : all) if (!strcmp(p->name, argv[0])) main_program = p;
    if (!main_program) return 2;
    snprintf(game_directory, sizeof(game_directory), "%s", argv[1]);
    main_load = (uint16_t)strtoul(argv[2], nullptr, 16);
    memory = storage + main_program->base - main_load * 16;
    read_file("LSGATE.CFG", cb, 0x690);
    load_seg = main_load;
    arena_seg = (uint16_t)strtoul(argv[3], nullptr, 16);
    image_bytes = strtoul(argv[4], nullptr, 16);
    arena_bytes = strtoul(argv[5], nullptr, 16);
    with_faults = argv[6][0] == '1';
    low = strtoul(argv[7], nullptr, 16);
    read_file("LSGATE.MUL", settings, 8);
    flags = settings[0];
    active = true;
    memcpy(memory + 0x4f0, cb + 0x90, 4);
    if (flags & DOS_MEMORY) {
        free_top = (uint16_t)strtoul(argv[8], nullptr, 16);
        memcpy(memory + 0x4f4, &arena_seg, 2);
    } else {
        read_file("LSGATE.SAV", memory + arena_seg * 16, 0xf000);
        arena_top = arena_seg + 0xf00;
        arena_end = arena_seg + settings[1];
        note_block(arena_seg, 0xf00);
        memcpy(memory + 0x4f4, &arena_seg, 2);
    }
    mouse_x = WORD_AT(0x1e);
    mouse_y = WORD_AT(0x20);
    sound_reset();
    video = cb[0x90];
    mode = settings[2] & 0xff;
    set_video_mode(3);
    if (main_program == &leggo::description) mode = video >= 8 ? 0xff : video >= 4 ? 0xd : video == 0 ? 4 : 9;
    if (mode != 0xff) set_video_mode(mode);
    AddVectoredExceptionHandler(1, exception);
    for (int i = 9; i < argc; i++) add_site(argv[i]);
    prepare_memory();
    memcpy(memory + 0x463, &low, 4);
    take_commands();
    run_program(main_program);
    return 0;
}

}
}
#endif
