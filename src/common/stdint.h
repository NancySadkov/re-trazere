/* Integer types with a fixed size, for Borland C++ 2.0, which has no <stdint.h>. The Windows build uses the one of its compiler. */
#ifndef STDINT_H
#define STDINT_H

typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef int int16_t;
typedef unsigned int uint16_t;
typedef long int32_t;
typedef unsigned long uint32_t;

#endif
