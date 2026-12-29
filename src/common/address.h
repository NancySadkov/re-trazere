/* Types for addresses, for Borland C++ 2.0. An address in the data of the game keeps the size it has in the original (2 or 4 bytes);
   variables and arguments are ordinary pointers. The Windows build has its own version of this file: port/include/address.h. */
#ifndef ADDRESS_H
#define ADDRESS_H

#include <dos.h>
#include <mem.h>
#include <stdint.h>

typedef uint16_t Offset;                                    /* place in a segment, or in a table or buffer of one; see port/tools/offsets.py */
typedef uint8_t _seg *Segment;                              /* start of a segment; 2 bytes */
#define SEGMENT(paragraph)   ((Segment)(uint16_t)(paragraph))
#define PARAGRAPH(segment)   ((uint16_t)(segment))
#define PARAGRAPH_ADD(segment, paragraphs) (*(uint16_t *)&(segment) += (paragraphs))  /* a segment further up */
#define SEGMENT_OF(object)   ((Segment)FP_SEG((void far *)&(object)))   /* segment of a variable of the program */

/* Pointers that are part of the data: globals and fields */
#define NEAR_PTR(type)       type *                         /* 2 bytes: offset in the data segment */
#define FAR_PTR(type)        type far *                     /* 4 bytes: offset and segment */

#define FARPTR(type, segment, offset) ((type far *)MK_FP((segment), (offset)))
#define DATA_PTR(type, offset) ((type *)(uint16_t)(offset)) /* address with this offset in the data segment */
#define DATA_OFFSET(pointer) ((uint16_t)(pointer))          /* offset of an address in the data segment */
#define OFFSET_IN(segment, pointer) FP_OFF(pointer)         /* offset of an address in the segment it belongs to */

#define POINTER_SEGMENT(pointer) SEGMENT(FP_SEG(pointer))    /* segment and offset of a far pointer */
#define POINTER_OFFSET(pointer)  FP_OFF(pointer)

/* The same address with an offset below 16 */
#define NORMAL_SEGMENT(pointer) SEGMENT(FP_SEG(pointer) + (FP_OFF(pointer) >> 4))
#define NORMAL_OFFSET(pointer)  (FP_OFF(pointer) & 0xf)

/* Forward copy, words first. The library function movedata */
#define copy_bytes(to, from, bytes)  movedata(FP_SEG(from), FP_OFF(from), FP_SEG(to), FP_OFF(to), (bytes))
#define copy_to_vga(to, from, bytes) copy_bytes(to, from, bytes)
#define copy_from_vga(to, from, bytes) copy_bytes(to, from, bytes)

#define LOW_MEMORY(type, address) (*(type far *)(uint32_t)(address))      /* interrupt vectors and BIOS variables */

/* Pictures are drawn with two segments that change for every word: the target is addressed through ES, which is loaded once per word */
#define ES_PTR(type)         type _es *
#define ES_PTR_AT(type, offset) ((type _es *)(offset))
#define ADVANCE(type, pointer, bytes) ((pointer) = (type)((uint16_t)(pointer) + (bytes)))
#define LOAD_ES(segment)     (_ES = (uint16_t)(segment))

/* Video memory of EGA and VGA: every access goes through the registers of the controller. The pointer may also point to other memory */
#define VGA_PTR(type)        type far *
#define VGA_PTR_AT(type, segment, offset) FARPTR(type, segment, offset)

#define RETURN_DX_AX                                            /* a long result that is in DX:AX already */

#endif
