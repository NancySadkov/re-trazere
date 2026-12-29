/* DOS and the BIOS calls besides the video ones; the sequence of the programs */
#include "machine.h"
#include "call.h"
#include "assets.h"

namespace leggo { extern const pc::Program description; }
namespace select { extern const pc::Program description; }
namespace legpic { extern const pc::Program description; }
namespace intro { extern const pc::Program description; }
namespace lboot { extern const pc::Program description; }

namespace pc {

constexpr uint16_t CARRY = 1;
char game_directory[1024] = ".";

/* ------------------------------------------------------------------ files: those of the game directory, else the ones inside of the program */
struct File { bool open; FILE *f; const uint8_t *data; uint32_t size, position; };
constexpr int FIRST_HANDLE = 5;
static File files[20];

static void native_name(const char *name, char *path, size_t size)
{
    snprintf(path, size, "%s/%s", game_directory, name);
    for (char *p = path; *p; p++) if (*p == '\\') *p = '/';
}

bool file_exists(const char *name)
{
    char path[1200];
    FILE *f;

    native_name(name, path, sizeof(path));
    f = fopen(path, "rb");
    if (f) fclose(f);
    return f != nullptr;
}

void close_files()
{
    for (File &f : files) {
        if (f.open && f.f) fclose(f.f);
        f.open = false;
    }
}

static void fail(Registers *r, uint16_t error)
{
    r->ax = error;
    r->flags |= CARRY;
}

static void open_file(Registers *r, const char *name, const char *mode)
{
    char path[1200];
    int h = FIRST_HANDLE;
    File file = {true, nullptr, nullptr, 0, 0};

    native_name(name, path, sizeof(path));
    file.f = fopen(path, mode);
    bool inside = mode[0] == 'r' && (!file.f || _stricmp(name, "LEGEND.CFG") == 0);
#ifdef HARNESS
    if (harness::active) inside = false;                    /* tests use the files of the directory only */
#endif
    if (inside) inside = find_asset(name, &file.data, &file.size);

    if (inside && file.f) {
        fclose(file.f);
        file.f = nullptr;
    }
    if (!file.f && !inside) {
        fail(r, mode[0] == 'r' ? 2 : 5);
        return;
    }
    while (h < 20 && files[h].open) h++;
    if (h == 20) {
        if (file.f) fclose(file.f);
        fail(r, 4);
        return;
    }
    files[h] = file;
    r->ax = (uint16_t)h;
}

static File *file_of(Registers *r)
{
    if (r->bx < 20 && files[r->bx].open) return &files[r->bx];
    fail(r, 6);
    return nullptr;
}

/* The function in AH. The programs use only these */
static void dos_function(Registers *r)
{
    char path[1200];
    uint8_t *buffer = at(r->ds, r->dx);
    uint16_t largest;
    uint32_t n;
    File *f;

    switch (r->ax >> 8) {
    case 0x1c:                                              /* drive C, a hard disk; the numbers are part of the machine check */
        if (r->dx != 3) {
            r->ax |= 0xff;
            break;
        }
        r->ax = 0x20;
        r->cx = 512;
        r->dx = 0x7fff;
        r->ds = 0xf000;
        r->bx = 0xfff0;                                     /* a place with F8h */
        break;
    case 0x25:
        memcpy(memory + (r->ax & 0xff) * 4, &r->dx, 2);
        memcpy(memory + (r->ax & 0xff) * 4 + 2, &r->ds, 2);
        break;
    case 0x35:
        memcpy(&r->bx, memory + (r->ax & 0xff) * 4, 2);
        memcpy(&r->es, memory + (r->ax & 0xff) * 4 + 2, 2);
        break;
    case 0x36:
        r->ax = 0x20;
        r->bx = 0x7000;
        r->cx = 512;
        r->dx = 0x7fff;
        break;
    case 0x3c: open_file(r, (char *)buffer, "w+b"); break;
    case 0x3d: open_file(r, (char *)buffer, "rb"); break;
    case 0x3e:
        if (!(f = file_of(r))) break;
        if (f->f) fclose(f->f);
        f->open = false;
        break;
    case 0x3f:
        if (!(f = file_of(r))) break;
        if (f->f) r->ax = (uint16_t)fread(buffer, 1, r->cx, f->f);
        else {
            n = f->size - f->position < r->cx ? f->size - f->position : r->cx;
            memcpy(buffer, f->data + f->position, n);
            f->position += n;
            r->ax = (uint16_t)n;
        }
        break;
    case 0x40:
        if (!(f = file_of(r))) break;
        r->ax = f->f ? (uint16_t)fwrite(buffer, 1, r->cx, f->f) : 0;
        break;
    case 0x41:
        native_name((char *)buffer, path, sizeof(path));
        if (remove(path) != 0) fail(r, 2);
        break;
    case 0x44: r->ax = 1; break;                            /* 08h: not removable */
    case 0x48:
        if (!allocate_block(r->bx, &r->ax, &largest)) {
            r->bx = largest;
            fail(r, 8);
        }
        break;
    case 0x49: if (!free_block(r->es)) fail(r, 9); break;
    case 0x4a: break;                                       /* the program itself: run_program() knows its size */
    case 0x4c: throw ProgramEnd{(uint8_t)r->ax};
    case 0x51: case 0x62: r->bx = (uint16_t)(load_segment(program) - 0x10); break;
    default: stop_machine("DOS function %02X", r->ax >> 8);
    }
}

void dos_interrupt(Registers *r)
{
    uint16_t ax = r->ax;

    r->flags &= ~CARRY;
#ifdef HARNESS
    if (harness::active) {
        bool handled = false;

        harness::dos_before(r, &handled);
        if (!handled) dos_function(r);
        harness::dos_after(ax, r);
        return;
    }
#endif
    (void)ax;
    dos_function(r);
}

/* ------------------------------------------------------------------ the other interrupts */
static void mouse_interrupt(Registers *r)
{
    if (r->ax == 3) {
        r->bx = (uint16_t)mouse_buttons;
        r->cx = (uint16_t)(mouse_x * 2);
        r->dx = (uint16_t)mouse_y;
    } else if (r->ax == 0) {
        r->ax = 0xffff;
        r->bx = 2;
    }
}

void software_interrupt(int number, Registers *r)
{
#ifdef HARNESS
    if (harness::direct && harness::interrupt(number, r)) return;
#endif
    switch (number) {
    case 0x10:
#ifdef HARNESS
        if (harness::active) harness::video_call(r);
#endif
        video_interrupt(r);
        break;
    case 0x13:
        r->flags &= ~CARRY;
        r->ax &= 0xff;
#ifdef HARNESS
        if (harness::active) harness::disk_call(r);
#endif
        break;
    case 0x15:                                              /* C0h: table of the machine */
        r->flags &= ~CARRY;
        r->es = 0xf000;
        r->bx = 0xe6f5;
        break;
    case 0x21: dos_interrupt(r); break;
    case 0x33: mouse_interrupt(r); break;
    default: stop_machine("interrupt %02X", number);
    }
}

/* ------------------------------------------------------------------ programs */
/* ROM: machine type, date and the entries of the handlers that the interrupt vectors name */
void prepare_memory()
{
    static const uint8_t config[] = {8, 0, 0xfc, 0, 1, 0x70, 0, 0, 0, 0};
    static const struct { uint8_t number; uint16_t segment, offset; } vectors[] = {{8, 0xf000, 0xfea5}, {9, 0xf000, 0xe987}, {0x10, 0xf000, 0xf065}, {0x24, 0x72f, 0x110}};
    static bool done;
    uint8_t *rom = memory + 0xf0000;

    if (done) return;
    done = true;
    memcpy(rom + 0xe6f5, config, sizeof(config));
    memcpy(rom + 0xfff5, "01/01/92", 8);
    rom[0xfff0] = 0xf8;
    for (auto &v : vectors) {
        memcpy(memory + v.number * 4, &v.offset, 2);
        memcpy(memory + v.number * 4 + 2, &v.segment, 2);
    }
    memory[0x463] = 0xd4;                                   /* CRT controller */
    memory[0x464] = 3;
    memory[0x449] = 3;
}

int run_program(const Program *p)
{
    const Program *caller = program;
    static const char environment[] = "COMSPEC=Z:\\COMMAND.COM\0PATH=Z:\\\0\0\1\0C:\\MAIN.EXE";
    uint16_t load, block = 0x0a00;
    uint16_t bottom = free_bottom;
    int code = 0;

    prepare_memory();
    load_program(p);
    load = load_segment(p);
    memcpy(memory + block * 16, environment, sizeof(environment));
    memcpy(memory + (load - 0x10) * 16 + 0x2c, &block, 2);
    if (!free_top) free_top = 0x9fff;
    free_bottom = (uint16_t)(load + p->paragraphs);
    try {
        p->run(make_segment(load - 0x10));
    } catch (const ProgramEnd &end) {
        code = end.code;
    }
    forget_blocks(p);
    program = caller;
    free_bottom = bottom;
    return code;
}

/* EXEC of LBOOT. The original program looks only at what the called one left in the memory */
uint16_t execute(const char *name)
{
    const Program *p = !strcmp(name, "LEGPIC.EXE") ? &legpic::description : !strcmp(name, "SELECT.EXE") ? &select::description : &leggo::description;

#ifdef HARNESS
    if (harness::active) {
        harness::execute(name, 0);
        if (!file_exists(name)) return 2;
        harness::execute(name, 1);
        run_program(p);
        harness::execute(name, 2);
        return 0x4b12;
    }
#endif
    run_program(p);
    return 0;
}

int run_game()
{
    run_program(&intro::description);
    return run_program(&lboot::description);
}

}
