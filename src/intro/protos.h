#ifndef PROTOS_H
#define PROTOS_H

#include "types.h"

typedef struct ConfigValue { char far *text; bool8 not_found; } ConfigValue;

void intro_main(Segment psp_segment);                                  /* 0000 */
ConfigValue find_config_tag(char *tag);                                 /* 0196 */
bool8 load_file(char *file_name, Segment dest_segment);                /* 01cd */
void print_message(uint8_t *text);                                      /* 01ef */
uint8_t *print_message_char(uint8_t ch, uint8_t *text);                 /* 01f9 */
uint16_t machine_fingerprint_crc(void);                                 /* 104a:0000 */

#endif
