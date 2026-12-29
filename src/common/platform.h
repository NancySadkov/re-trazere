/* What the DOS build and the Windows build do in different ways, besides addresses (address.h). For Borland C++ 2.0; the Windows build has
   port/include/platform.h with the same names. */
#ifndef PLATFORM_H
#define PLATFORM_H

/* A variable that an interrupt changes while the program waits for it. Under Windows time passes when it is read */
#define POLLED(type)              volatile type

#define ON_STACK(segment)         (_SS == PARAGRAPH(segment))   /* does the program run on this stack, and not DOS, the BIOS or a driver? */
#define CALL_INTERRUPT_ROUTINE(address) ((*(void interrupt (far *)(void))(address))())
#define SHOWING_FRAME()                                         /* a new picture is about to be shown */

#endif
