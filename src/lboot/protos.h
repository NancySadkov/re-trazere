#ifndef PROTOS_H
#define PROTOS_H

#include "types.h"

void lboot_main(Segment psp_segment);                                  /* 0000 */
uint16_t exec_program(char *program_name);                              /* 019c */
void load_file(char *file_name, Segment dest_segment);                 /* 01c3 */
void interrupt far timer_isr(void);                                     /* 01e6 */
void timer_tick(void);                                                  /* 0216 */

#endif
