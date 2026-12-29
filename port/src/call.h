/* Used by the generated tables: arguments from the stack words of the DOS program, results in its layout, and EXEC */
#pragma once
#include "pc.h"

namespace pc {

struct Result { uint8_t bytes[32]; int size; };

template<class T> inline T argument(const uint16_t *s) { T v; memcpy(&v, s, sizeof(T)); return v; }
template<class T> inline void put_value(Result *r, const T &v) { memcpy(r->bytes + r->size, &v, sizeof(T)); r->size += sizeof(T); }
template<class T> inline void put_far(Result *r, T *p) { Address a = address_of(p); put_value(r, a); }
uint16_t near_offset(const void *p);                        /* in the data segment of the running program */
template<class T> inline void put_near(Result *r, T *p) { put_value(r, near_offset(p)); }

uint16_t execute(const char *name);                         /* DOS function 4B00h for one of the built-in programs; returns AX */

}
