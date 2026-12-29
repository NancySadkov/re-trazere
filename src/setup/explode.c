/* Unpacks a file of the PKWARE Data Compression Library; archive.c gives the callbacks */
#include "setup.h"
#include "pkware.h"
#include <mem.h>

#define INPUT_SIZE 0x800
#define OUTPUT_BLOCK 0x1000
#define TABLE_MASK (LETTERS - 1)        /* the bits that are an index of the decode tables */
#define LETTERS_AFTER_6 128             /* entries of letter_table_6: the longest codes have 13 bits */
#define LONG_CODE_BITS 0x3f             /* 0 in these bits: the letter is in letter_table_6, not in letter_table_4 */
#define WORD_BITS 16
#define MARK_LONG 0xff                  /* letter_table: the code is longer than 8 bits */

struct explode_work {                   /* EXPLODE_WORKSPACE_SIZE of archive.c */
    uint16_t unused;
    uint16_t mode;
    uint16_t output_position;
    uint16_t distance_low_bits;         /* 4..6 */
    uint16_t distance_low_mask;
    uint16_t bits;                      /* bit buffer */
    uint16_t extra_bits;                /* valid bits of it above the low byte */
    uint16_t input_position, input_bytes;
    read_callback read_data;
    write_callback write_data;
    uint8_t output[2 * OUTPUT_BLOCK + MAX_REPEAT];      /* the first half: the last 4 KB, for repetitions */
    uint8_t input[INPUT_SIZE];
    uint8_t distance_table[LETTERS];    /* number of the code by the next 8 bits */
    uint8_t length_table[LETTERS];
    uint8_t letter_table[LETTERS];
    uint8_t letter_table_4[LETTERS];    /* long codes, after 4 bits */
    uint8_t letter_table_6[LETTERS_AFTER_6];
    uint8_t letter_table_8[LETTERS];
    uint8_t letter_bits[LETTERS];
    uint8_t distance_bits[DISTANCE_CODES];
    uint8_t length_bits[LENGTH_CODES];
    uint8_t length_extra_bits[LENGTH_CODES];
    uint16_t length_base[LENGTH_CODES];
};

static struct explode_work far *work;

static void make_decode_table(int16_t count, uint8_t *bits, uint8_t *codes, uint8_t far *table)
{
    uint16_t code;

    while (--count >= 0)
        for (code = codes[count]; code < LETTERS; code += 1 << bits[count]) table[code] = count;
}

static void make_letter_tables(void)
{
    int16_t letter;
    uint16_t code, size;
    uint8_t bits, skipped;
    uint8_t far *table;

    for (letter = LETTERS - 1; letter >= 0; letter--) {
        code = pkware_letter_codes[letter];
        bits = pkware_letter_bits[letter];
        table = work->letter_table;
        size = LETTERS;
        skipped = 0;
        if (bits > 8)
            if ((code & TABLE_MASK) == 0) {
                table = work->letter_table_8;
                skipped = 8;
            } else {
                work->letter_table[code & TABLE_MASK] = MARK_LONG;
                if (code & LONG_CODE_BITS) {
                    table = work->letter_table_4;
                    skipped = 4;
                } else {
                    table = work->letter_table_6;
                    size = LETTERS_AFTER_6;
                    skipped = 6;
                }
            }
        bits -= skipped;
        work->letter_bits[letter] = bits;
        for (code >>= skipped; code < size; code += 1 << bits) table[code] = letter;
    }
}

/* Drops bits and refills the buffer. 1: no more input */
static int16_t waste_bits(uint8_t count)
{
    if (count <= work->extra_bits) {
        work->bits >>= count;
        work->extra_bits -= count;
        return 0;
    }
    work->bits >>= work->extra_bits;
    if (work->input_position >= work->input_bytes) {
        work->input_position = INPUT_SIZE;
        if ((work->input_bytes = work->read_data((char far *)work->input, &work->input_position)) == 0) return 1;
        work->input_position = 0;
    }
    work->bits |= (uint16_t)work->input[work->input_position++] << 8;
    count -= work->extra_bits;
    work->bits >>= count;
    work->extra_bits = 8 - count;
    return 0;
}

/* The next letter, repetition or CODE_END; CODE_ERROR: no more input */
static uint16_t decode_symbol(void)
{
    uint16_t symbol;
    uint8_t extra;

    if (work->bits & 1) {
        if (waste_bits(1)) return CODE_ERROR;
        symbol = work->length_table[work->bits & TABLE_MASK];
        if (waste_bits(work->length_bits[symbol])) return CODE_ERROR;
        if ((extra = work->length_extra_bits[symbol]) != 0) {
            symbol = work->length_base[symbol] + (work->bits & ((1 << extra) - 1));
            if (waste_bits(extra)) return CODE_ERROR;
        }
        return CODE_LENGTH + symbol;
    }
    if (waste_bits(1)) return CODE_ERROR;
    symbol = work->bits & TABLE_MASK;
    if (work->mode == PKWARE_BINARY) return waste_bits(8) ? CODE_ERROR : symbol;
    if (symbol == 0) {
        if (waste_bits(8)) return CODE_ERROR;
        symbol = work->letter_table_8[work->bits & TABLE_MASK];
    } else if ((symbol = work->letter_table[symbol]) == MARK_LONG)
        if (work->bits & LONG_CODE_BITS) {
            if (waste_bits(4)) return CODE_ERROR;
            symbol = work->letter_table_4[work->bits & TABLE_MASK];
        } else {
            if (waste_bits(6)) return CODE_ERROR;
            symbol = work->letter_table_6[work->bits & (LETTERS_AFTER_6 - 1)];
        }
    return waste_bits(work->letter_bits[symbol]) ? CODE_ERROR : symbol;
}

/* From 1; 0: no more input */
static uint16_t decode_distance(uint16_t length)
{
    uint16_t distance;
    uint8_t low_bits;

    distance = work->distance_table[work->bits & TABLE_MASK];
    if (waste_bits(work->distance_bits[distance])) return 0;
    if (length == 2) {
        distance = (distance << 2) | (work->bits & 3);
        low_bits = 2;
    } else {
        low_bits = work->distance_low_bits;
        distance = (distance << low_bits) | (work->bits & work->distance_low_mask);
    }
    return waste_bits(low_bits) ? 0 : distance + 1;
}

/* Original bug: when the input ends inside a distance, that is an error, but not when it ends inside a letter or a length */
static uint16_t expand(void)
{
    uint16_t symbol, distance, count;
    uint16_t result = PKWARE_OK;
    uint8_t far *out, far *from;

    work->output_position = OUTPUT_BLOCK;
    while ((symbol = decode_symbol()) < CODE_END) {
        if (symbol < CODE_LENGTH) work->output[work->output_position++] = symbol;
        else {
            symbol -= LENGTH_BIAS;
            if ((distance = decode_distance(symbol)) == 0) {
                result = PKWARE_ABORT;
                break;
            }
            out = &work->output[work->output_position];
            from = out - distance;
            work->output_position += symbol;
            while (symbol-- != 0) *out++ = *from++;
        }
        if (work->output_position >= 2 * OUTPUT_BLOCK) {
            count = OUTPUT_BLOCK;
            work->write_data((char far *)&work->output[OUTPUT_BLOCK], &count);
            work->output_position -= OUTPUT_BLOCK;
            movedata(FP_SEG(work), FP_OFF(&work->output[OUTPUT_BLOCK]), FP_SEG(work), FP_OFF(work->output), work->output_position);
        }
    }
    count = work->output_position - OUTPUT_BLOCK;
    work->write_data((char far *)&work->output[OUTPUT_BLOCK], &count);
    return result;
}

/* PKWARE_OK or the error */
uint16_t far pascal explode(read_callback read_data, write_callback write_data, char far *workspace)
{
    int16_t i;

    work = (struct explode_work far *)workspace;
    work->read_data = read_data;
    work->write_data = write_data;
    work->input_position = INPUT_SIZE;
    work->input_bytes = read_data((char far *)work->input, &work->input_position);
    if (work->input_bytes <= 4) return PKWARE_BAD_DATA;
    work->mode = work->input[0];
    work->distance_low_bits = work->input[1];
    work->bits = work->input[2];
    work->extra_bits = 0;
    work->input_position = 3;
    if (work->distance_low_bits < 4 || work->distance_low_bits > 6) return PKWARE_BAD_DICTIONARY;
    work->distance_low_mask = ~0u >> (WORD_BITS - work->distance_low_bits);
    if (work->mode != PKWARE_BINARY) {
        if (work->mode != PKWARE_ASCII) return PKWARE_BAD_MODE;
        make_letter_tables();
    }
    for (i = 0; i < LENGTH_CODES; i++) {
        work->length_bits[i] = pkware_length_bits[i];
        work->length_extra_bits[i] = pkware_length_extra_bits[i];
        work->length_base[i] = pkware_length_base[i];
    }
    for (i = 0; i < DISTANCE_CODES; i++) work->distance_bits[i] = pkware_distance_bits[i];
    make_decode_table(LENGTH_CODES, pkware_length_bits, pkware_length_codes, work->length_table);
    make_decode_table(DISTANCE_CODES, pkware_distance_bits, pkware_distance_codes, work->distance_table);
    return expand();
}
