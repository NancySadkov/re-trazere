/* The Windows version of src/common/platform.h */
#ifndef PLATFORM_H
#define PLATFORM_H

#define POLLED(type)              pc::Polled<type>
#define ON_STACK(segment)         true                      /* interrupts come only while the program runs */
#define CALL_INTERRUPT_ROUTINE(address) pc::run_interrupt_routine(address)
#define SHOWING_FRAME()           pc::showing_frame(__func__)

#endif
