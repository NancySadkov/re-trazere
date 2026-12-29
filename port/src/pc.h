/* The PC that the game programs see: memory with segments, the timer, keyboard, mouse, video card and DOS. Used by all sources of the port;
   port/include/address.h gives the game sources the names they know from src/common/address.h. */
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <type_traits>

namespace pc {

/* ------------------------------------------------------------------ memory
   One megabyte with room on both sides. The data of each program lies at a fixed place in it (LOAD of the program), so its variables
   are plain references. A test may ask for another load segment: then the numbers of all segments shift, not the data. */
constexpr uint32_t MARGIN = 0x2000 * 16;
extern uint8_t storage[2 * MARGIN + 0x110000];
extern uint8_t *memory;                                     /* address 0000:0000 */

constexpr uint16_t FOREIGN_SEGMENT = 0xe000;                /* E000-EFFF: numbers for native addresses outside of the memory */
void *foreign_address(uint16_t segment, uint16_t offset);

inline uint8_t *at(uint16_t segment, uint32_t offset)
{
    if ((segment & 0xf000) == FOREIGN_SEGMENT) return (uint8_t *)foreign_address(segment, (uint16_t)offset);
    return memory + segment * 16u + (uint16_t)offset;
}

struct Address { uint16_t offset, segment; };
Address address_of(const volatile void *pointer);           /* the segment of the program or memory block the pointer belongs to */

/* start of a segment; 2 bytes */
struct Segment { uint16_t paragraph; };
inline bool operator==(Segment a, Segment b) { return a.paragraph == b.paragraph; }
inline bool operator!=(Segment a, Segment b) { return a.paragraph != b.paragraph; }
template<class N> inline Segment make_segment(N paragraph) { return Segment{(uint16_t)paragraph}; }
inline uint8_t *at(Segment segment, uint32_t offset) { return at(segment.paragraph, offset); }

/* Pointers inside of the data: 2 bytes, offset in the data segment, or 4 bytes, offset and segment */
/* A record at FFFF goes on at the start of the data segment, as addresses have 16 bits. The game does that with the pointer FFFF (none) in
   places where it has forgotten to test it */
inline uint8_t *near_at(uint32_t data, uint16_t offset) { return storage + data + (offset == 0xffff ? -1 : (int)offset); }

template<class T, uint32_t DATA> struct NearPointer {
    uint16_t offset;
    NearPointer() = default;
    NearPointer(T *p) : offset((uint16_t)((uint8_t *)p - (storage + DATA))) {}
    operator T *() const { return (T *)near_at(DATA, offset); }
    template<class U> explicit operator U *() const { return (U *)near_at(DATA, offset); }
    T *operator->() const { return *this; }
    NearPointer &operator++() { offset += sizeof(T); return *this; }
    NearPointer operator++(int) { NearPointer old = *this; offset += sizeof(T); return old; }
    NearPointer &operator--() { offset -= sizeof(T); return *this; }
    NearPointer operator--(int) { NearPointer old = *this; offset -= sizeof(T); return old; }
    NearPointer &operator+=(int n) { offset += (uint16_t)(n * (int)sizeof(T)); return *this; }
    NearPointer &operator-=(int n) { offset -= (uint16_t)(n * (int)sizeof(T)); return *this; }
};

template<class T> struct FarPointer {
    uint16_t offset, segment;
    FarPointer() = default;
    FarPointer(T *p) { Address a = address_of(p); offset = a.offset; segment = a.segment; }
    operator T *() const { return (T *)at(segment, offset); }
    template<class U> explicit operator U *() const { return (U *)at(segment, offset); }
    T *operator->() const { return *this; }
    FarPointer operator++(int) { FarPointer old = *this; offset += sizeof(T); return old; }
};

/* ------------------------------------------------------------------ a pointer that uses the segment register ES at the time of the access */
extern uint16_t es;
template<class T> struct EsPointer {
    uint16_t offset;
    EsPointer() = default;
    explicit EsPointer(uint16_t o) : offset(o) {}
    template<class U> explicit EsPointer(EsPointer<U> p) : offset(p.offset) {}
    explicit operator uint16_t() const { return offset; }
    T &operator*() const { return *(T *)at(es, offset); }
    T *operator->() const { return (T *)at(es, offset); }
    T &operator[](int i) const { return *(T *)at(es, (uint16_t)(offset + i * (int)sizeof(T))); }
    EsPointer &operator++() { offset += sizeof(T); return *this; }
    EsPointer operator++(int) { EsPointer old = *this; offset += sizeof(T); return old; }
    EsPointer &operator--() { offset -= sizeof(T); return *this; }
    EsPointer operator--(int) { EsPointer old = *this; offset -= sizeof(T); return old; }
    EsPointer &operator+=(int n) { offset += (uint16_t)(n * (int)sizeof(T)); return *this; }
    EsPointer &operator-=(int n) { offset -= (uint16_t)(n * (int)sizeof(T)); return *this; }
    EsPointer operator+(int n) const { EsPointer p = *this; return p += n; }
    EsPointer operator-(int n) const { EsPointer p = *this; return p -= n; }
};
template<class T> inline void advance(EsPointer<T> &p, int bytes) { p.offset += (uint16_t)bytes; }
template<class T> inline void advance(T *&p, int bytes) { p = (T *)((uint8_t *)p + (int16_t)bytes); }

/* ------------------------------------------------------------------ video memory of EGA and VGA */
extern bool planar;                                         /* the video mode has four planes at A0000 */
uint8_t vga_read(uint16_t offset);
void vga_write(uint16_t offset, uint8_t value);
inline bool is_planar(const uint8_t *p) { return planar && (size_t)(p - (memory + 0xa0000)) < 0x10000; }
inline uint8_t video_read(const uint8_t *p) { return is_planar(p) ? vga_read((uint16_t)(p - (memory + 0xa0000))) : *p; }
inline void video_write(uint8_t *p, uint8_t v) { if (is_planar(p)) vga_write((uint16_t)(p - (memory + 0xa0000)), v); else *p = v; }

template<class T> struct VideoCell {                        /* bytes in rising order, as the processor does it */
    uint8_t *p;
    operator T() const { T v; for (size_t i = 0; i < sizeof(T); i++) ((uint8_t *)&v)[i] = video_read(p + i); return v; }
    T operator=(T v) const { for (size_t i = 0; i < sizeof(T); i++) video_write(p + i, ((uint8_t *)&v)[i]); return v; }
    T operator=(const VideoCell &c) const { return *this = (T)c; }
    T operator&=(T v) const { return *this = (T)((T)*this & v); }
    T operator|=(T v) const { return *this = (T)((T)*this | v); }
    T operator^=(T v) const { return *this = (T)((T)*this ^ v); }
};
template<class T> struct VideoPointer {
    uint8_t *p;
    VideoPointer() = default;
    explicit VideoPointer(uint8_t *q) : p(q) {}
    template<class U> explicit VideoPointer(VideoPointer<U> q) : p(q.p) {}
    VideoCell<T> operator*() const { return VideoCell<T>{p}; }
    VideoCell<T> operator[](int i) const { return VideoCell<T>{p + i * (int)sizeof(T)}; }
    VideoPointer &operator++() { p += sizeof(T); return *this; }
    VideoPointer operator++(int) { VideoPointer old = *this; p += sizeof(T); return old; }
    VideoPointer &operator+=(int n) { p += n * (int)sizeof(T); return *this; }
    VideoPointer &operator-=(int n) { p -= n * (int)sizeof(T); return *this; }
    VideoPointer operator+(int n) const { VideoPointer q = *this; return q += n; }
    VideoPointer operator-(int n) const { VideoPointer q = *this; return q -= n; }
};

/* Forward copy, words first, as the library function movedata */
void copy_forward(void *to, const void *from, uint16_t bytes);
template<class T> inline uint8_t *raw(T *p) { return (uint8_t *)p; }
template<class T> inline uint8_t *raw(VideoPointer<T> p) { return p.p; }
void copy_video(uint8_t *to, const uint8_t *from, uint16_t bytes);

/* ------------------------------------------------------------------ time
   A variable that an interrupt changes while the program waits for it. The interrupts run when it is read (clock.cpp). */
void look_at(const void *variable);
void showing_frame(const char *function);
#ifdef HARNESS
namespace harness { extern bool direct; }
#define CHANGE(result) { if (harness::direct) look_at(this); return result; }      /* scripts/check_port.py: these count as reads */
#else
#define CHANGE(result) { return result; }
#endif
template<class T> struct Polled {
    T value;
    Polled() = default;
    Polled(T v) : value(v) {}
    operator T() const { look_at(this); return value; }
    T operator=(T v) { return value = v; }
    T operator&=(int v) CHANGE(value = (T)(value & v))
    T operator|=(int v) CHANGE(value = (T)(value | v))
    T operator^=(int v) CHANGE(value = (T)(value ^ v))
    T operator+=(int v) CHANGE(value = (T)(value + v))
    T operator-=(int v) CHANGE(value = (T)(value - v))
    T operator++() CHANGE(++value)
    T operator++(int) CHANGE(value++)
    T operator--() CHANGE(--value)
    T operator--(int) CHANGE(value--)
};

[[noreturn]] void stop_machine(const char *format, ...);    /* an error of the port itself */

/* ------------------------------------------------------------------ interrupts, ports */
struct Registers { uint16_t ax, bx, cx, dx, si, di, bp, ds, es, flags; };
void software_interrupt(int number, Registers *r);                 /* 10h, 13h, 15h, 21h, 33h */
void call_routine(void *routine, Registers *r);             /* the sound driver */
void run_interrupt_routine(void *routine);                  /* an interrupt handler: of a program or the one of the BIOS */
uint8_t in_byte(uint16_t port);
void out_byte(uint16_t port, uint8_t value);
void out_word(uint16_t port, uint16_t value);

/* The registers as variables, for the sound drivers (port/include/registers.h) */
union HalfRegister { uint16_t word; uint8_t byte[2]; };
extern HalfRegister register_a, register_b, register_c, register_d;
extern uint16_t register_si, register_ds, register_flags;
void generated_interrupt(int number);

struct ProgramEnd { uint8_t code; };                        /* thrown by the DOS function 4Ch */
struct Restart { int place; };                              /* thrown by restart_at of LEGGO */

/* ------------------------------------------------------------------ the programs */
struct Watch {                                              /* a variable that the program polls */
    const void *variable;                                   /* 0: the countdown of LBOOT in the low memory */
    char kind;                                              /* 't' a read is a tick, 'i' 16 reads are a tick, 0 end of the table */
    const void *place() const { return variable ? variable : memory + 0x4f6; }
};
struct Function { const char *name; void (*call)(const uint16_t *stack, struct Result *r); void *address; };
struct Program {
    const char *name;
    uint32_t base;                                          /* offset of its first byte in storage */
    const uint8_t *data;                                    /* its data segment */
    const uint8_t *image;                                   /* packed initial data: see port/tools/gen.py */
    uint32_t image_size;
    const uint16_t *segments;                               /* relative to the load segment, rising; ends with FFFF */
    uint16_t paragraphs;
    void (*run)(Segment psp);
    uint8_t (*critical_error)();                            /* INT 24h, or null */
    const Watch *watches;
    const Function *functions;                              /* for tests; ends with a null name */
};
extern const Program *program;                              /* the running one */
constexpr uint32_t base_of(uint16_t load_segment) { return MARGIN + load_segment * 16u; }

}
