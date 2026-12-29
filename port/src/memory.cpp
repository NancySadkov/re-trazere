/* The memory: segments, addresses of native objects, the DOS memory blocks */
#include "pc.h"
#include "machine.h"

namespace pc {

alignas(16) uint8_t storage[2 * MARGIN + 0x110000];
uint8_t *memory = storage + MARGIN;
uint16_t es;
const Program *program;

/* ---- native addresses with a segment number: routines keep it for ever, variables on the stack until 64 others came */
static void *permanent[64], *passing[64];
static int permanent_count = 1, passing_next;               /* number 0 is never used */

void *foreign_address(uint16_t segment, uint16_t offset)
{
    int i = segment & 0xfff;

    return (uint8_t *)(i < 0x100 ? permanent[i & 63] : passing[i & 63]) + offset;
}

static Address foreign_segment(void *p)
{
    char here;
    int i;

    if (p == nullptr) return {0, 0};
    if ((size_t)llabs(&here - (char *)p) < 0x400000) {      /* on the stack */
        for (i = 0; i < 64; i++) if (passing[i] == p) return {0, (uint16_t)(FOREIGN_SEGMENT + 0x100 + i)};
        passing_next = (passing_next + 1) & 63;
        passing[passing_next] = p;
        return {0, (uint16_t)(FOREIGN_SEGMENT + 0x100 + passing_next)};
    }
    for (i = 1; i < permanent_count; i++) if (permanent[i] == p) return {0, (uint16_t)(FOREIGN_SEGMENT + i)};
    if (permanent_count == 64) stop_machine("too many native addresses");
    permanent[permanent_count++] = p;
    return {0, (uint16_t)(FOREIGN_SEGMENT + permanent_count - 1)};
}

/* ---- memory blocks of DOS, taken from the top of the free memory */
struct Block { uint16_t segment, paragraphs; const Program *owner; };
static Block blocks[32];                                    /* falling segments */
static int block_count;
uint16_t free_bottom, free_top;                             /* the free memory without the blocks; one paragraph per block is lost, as under DOS */

static void insert_block(int i, uint16_t segment, uint16_t paragraphs)
{
    memmove(blocks + i + 1, blocks + i, (block_count - i) * sizeof(Block));
    blocks[i] = {segment, paragraphs, program};
    block_count++;
}

bool allocate_block(uint16_t paragraphs, uint16_t *segment, uint16_t *largest)
{
    int top = free_top, bottom, i;

    *largest = 0;
    for (i = 0; i <= block_count && block_count < 32; i++) {
        bottom = i < block_count ? blocks[i].segment + blocks[i].paragraphs + 1 : free_bottom;
        if (top - bottom >= paragraphs) {
            *segment = (uint16_t)(top - paragraphs);
            insert_block(i, *segment, paragraphs);
            return true;
        }
        if (top - bottom > *largest) *largest = (uint16_t)(top - bottom);
        if (i < block_count) top = blocks[i].segment - 1;
    }
    return false;
}

bool free_block(uint16_t segment)
{
    for (int i = 0; i < block_count; i++)
        if (blocks[i].segment == segment) {
            memmove(blocks + i, blocks + i + 1, (block_count - i - 1) * sizeof(Block));
            block_count--;
            return true;
        }
    return false;
}

void note_block(uint16_t segment, uint16_t paragraphs)
{
    int i = 0;

    while (i < block_count && blocks[i].segment > segment) i++;
    if (i < block_count && blocks[i].segment == segment) blocks[i].paragraphs = paragraphs;
    else if (block_count < 32) insert_block(i, segment, paragraphs);
}

/* A program has ended: DOS frees its blocks */
void forget_blocks(const Program *owner)
{
    for (int i = block_count - 1; i >= 0; i--) if (blocks[i].owner == owner) free_block(blocks[i].segment);
}

/* ---- segment and offset of an address */
Address address_of(const volatile void *pointer)
{
    ptrdiff_t place = (const uint8_t *)pointer - memory, best = 0, base;
    ptrdiff_t load;
    int i;

    if (place < 0 || place >= 0x110000) return foreign_segment((void *)pointer);
    if (place >= 0xa0000) best = place >= 0xf0000 ? 0xf0000 : place >= 0xb8000 ? 0xb8000 : 0xa0000;
    else {
        if (program) {
            load = storage + program->base - memory;
            for (i = 0; program->segments[i] != 0xffff && (base = load + program->segments[i] * 16) <= place; i++) best = base;
            if (place >= load + program->paragraphs * 16) best = 0;
        }
        for (i = 0; i < block_count; i++)
            if (blocks[i].segment * 16 <= place) {
                if (place < (blocks[i].segment + blocks[i].paragraphs) * 16) best = blocks[i].segment * 16;
                break;
            }
    }
    if (place - best > 0xffff) best = place & ~0xf;
    return {(uint16_t)(place - best), (uint16_t)(best >> 4)};
}

uint16_t near_offset(const void *p)
{
    return (uint16_t)((const uint8_t *)p - program->data);
}

/* ---- the program */
void load_program(const Program *p)
{
    uint32_t count, i, at;
    const uint8_t *image = p->image + 4;
    uint8_t *to = storage + p->base;
    uint16_t load = (uint16_t)((to - memory) >> 4), value;

    memcpy(&count, p->image, 4);
    memcpy(to, image + count * 4, p->image_size - 4 - count * 4);
    for (i = 0; i < count; i++) {
        memcpy(&at, image + i * 4, 4);
        memcpy(&value, to + at, 2);
        value += load;
        memcpy(to + at, &value, 2);
    }
    program = p;
}

void copy_forward(void *to, const void *from, uint16_t bytes)
{
    const uint8_t *s = (const uint8_t *)from;
    uint8_t *d = (uint8_t *)to;
    uint16_t v;

    if (d + bytes <= s || s + bytes <= d) {
        memcpy(d, s, bytes);
        return;
    }
    for (; bytes >= 2; bytes -= 2, s += 2, d += 2) {
        memcpy(&v, s, 2);
        memcpy(d, &v, 2);
    }
    if (bytes) *d = *s;
}

}
