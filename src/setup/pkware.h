/* The PKWARE Data Compression Library 1.02 ("implode" and "explode"), as far as explode.c and implode.c share it. The original is a
   library in assembly. A packed file starts with the bytes mode and dictionary size (4..6 bits + 6); then follow codes with the lowest bit
   first: 0 + letter, or 1 + length + distance. */

#define PKWARE_BINARY 0                 /* mode: letters have 8 bits */
#define PKWARE_ASCII 1                  /* variable, for texts */

#define PKWARE_OK 0                     /* results */
#define PKWARE_BAD_DICTIONARY 1
#define PKWARE_BAD_MODE 2
#define PKWARE_BAD_DATA 3
#define PKWARE_ABORT 4

#define DICTIONARY_SMALL 0x400          /* the three sizes: 4, 5, 6 bits + 6 */
#define DICTIONARY_MEDIUM 0x800
#define DICTIONARY_LARGE 0x1000

#define CODE_LENGTH 0x100               /* symbols: below this a letter, from here on a repetition */
#define LENGTH_BIAS 0xfe                /* symbol - this = length, from 2 */
#define CODE_END 0x305
#define CODE_ERROR 0x306
#define LENGTH_CODES 16
#define DISTANCE_CODES 64
#define LETTERS 256
#define MAX_REPEAT 516

extern uint8_t pkware_distance_bits[DISTANCE_CODES], pkware_distance_codes[DISTANCE_CODES];
extern uint8_t pkware_length_extra_bits[LENGTH_CODES], pkware_length_bits[LENGTH_CODES], pkware_length_codes[LENGTH_CODES];
extern uint16_t pkware_length_base[LENGTH_CODES];
extern uint8_t pkware_letter_bits[LETTERS];
extern uint16_t pkware_letter_codes[LETTERS];
