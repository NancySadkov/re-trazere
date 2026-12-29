/* The register variables of Borland C++ (_AX, _BX ...), in which the sound drivers pass some parameters. Included in the namespace of a driver;
   the flags only carry the interrupt bit there. */
#ifndef REGISTERS_H
#define REGISTERS_H
#define _AX pc::register_a.word
#define _AL pc::register_a.byte[0]
#define _AH pc::register_a.byte[1]
#define _BX pc::register_b.word
#define _BL pc::register_b.byte[0]
#define _BH pc::register_b.byte[1]
#define _CX pc::register_c.word
#define _CL pc::register_c.byte[0]
#define _CH pc::register_c.byte[1]
#define _DX pc::register_d.word
#define _DL pc::register_d.byte[0]
#define _DH pc::register_d.byte[1]
#define _SI pc::register_si
#define _ES pc::es
#define _DS pc::register_ds
#define _CS pc::register_ds
#define _FLAGS pc::register_flags
#define WITH_BX(value, call) ([&] { _BX = (uint16_t)(value); return call; }())      /* as a call it is one step */
#define geninterrupt(number) pc::generated_interrupt(number)
#endif
