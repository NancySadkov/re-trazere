/* Types for addresses, for the Windows build: the twin of src/common/address.h with the same names. It is included inside the namespace
   of a program, whose constant DATA_SEGMENT_BASE is the place of its data segment in pc::storage. */
#ifndef ADDRESS_H
#define ADDRESS_H

#define far
#define near
#define interrupt
#define volatile                                            /* see POLLED */

typedef uint16_t Offset;                                    /* place in a segment, or in a table or buffer of one; see port/tools/offsets.py */
typedef pc::Segment Segment;
#define SEGMENT(paragraph)   (pc::make_segment(paragraph))
#define PARAGRAPH(segment)   ((segment).paragraph)
#define PARAGRAPH_ADD(segment, paragraphs) ((segment).paragraph += (paragraphs))
#define SEGMENT_OF(object)   (pc::make_segment(pc::address_of(&(object)).segment))

#define NEAR_PTR(type)       pc::NearPointer<type, DATA_SEGMENT_BASE>
#define FAR_PTR(type)        pc::FarPointer<type>

#define FARPTR(type, segment, offset) ((type *)pc::at((segment), (offset)))
#define MK_FP(segment, offset) ((void *)pc::at((segment), (offset)))
#define FP_SEG(pointer)      (pc::address_of(pointer).segment)
#define FP_OFF(pointer)      (pc::address_of(pointer).offset)
#define DATA_PTR(type, offset) ((type *)pc::near_at(DATA_SEGMENT_BASE, (uint16_t)(offset)))
#define DATA_OFFSET(pointer) ((uint16_t)((uint8_t *)(pointer) - (pc::storage + DATA_SEGMENT_BASE)))
#define OFFSET_IN(segment, pointer) ((uint16_t)((uint8_t *)(pointer) - pc::at((segment), 0)))

#define POINTER_SEGMENT(pointer) SEGMENT(FP_SEG(pointer))
#define POINTER_OFFSET(pointer)  FP_OFF(pointer)
#define NORMAL_SEGMENT(pointer) SEGMENT(FP_SEG(pointer) + (FP_OFF(pointer) >> 4))
#define NORMAL_OFFSET(pointer)  (FP_OFF(pointer) & 0xf)

#define copy_bytes(to, from, bytes)    pc::copy_forward((to), (from), (bytes))
#define copy_to_vga(to, from, bytes)   pc::copy_video(pc::raw(to), pc::raw(from), (bytes))
#define copy_from_vga(to, from, bytes) pc::copy_video(pc::raw(to), pc::raw(from), (bytes))

#define LOW_MEMORY(type, address) (*(type *)(pc::memory + (address)))

#define ES_PTR(type)         pc::EsPointer<type>
#define ES_PTR_AT(type, offset) (pc::EsPointer<type>((uint16_t)(offset)))
#define ADVANCE(type, pointer, bytes) pc::advance((pointer), (bytes))
#define LOAD_ES(segment)     (pc::es = PARAGRAPH(segment))

#define VGA_PTR(type)        pc::VideoPointer<type>
#define VGA_PTR_AT(type, segment, offset) (pc::VideoPointer<type>(pc::at((segment), (offset))))

/* <dos.h> of Borland C++ */
#define inportb(port)        pc::in_byte(port)
#define outportb(port, value) pc::out_byte((port), (uint8_t)(value))
#define outport(port, value) pc::out_word((port), (uint16_t)(value))
#define disable()            ((void)0)                      /* interrupts come only when a polled variable is read */
#define enable()             ((void)0)

#define RETURN_DX_AX         return (uint32_t)pc::register_d.word << 16 | pc::register_a.word;

#endif
