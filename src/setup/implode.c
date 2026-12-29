/* Packs a file with the PKWARE Data Compression Library. SETUP does not use it: the library came with it. The output is the same as that of
   the original (scripts/setup_check.py) */
#include "setup.h"
#include "pkware.h"
#include <mem.h>

#define INPUT_BLOCK 0x1000
#define OUTPUT_BLOCK 0x800
#define PAIR_HASHES 0x900
#define HASH(p) ((p)[0] * 8 + (p)[1])
#define LENGTH_2_MAX_DISTANCE 0x100
#define LONG_MATCH 14                   /* from here on the search uses the method of Knuth, Morris and Pratt */
#define GOOD_MATCH 8                    /* from here on without a look at the next letter */
#define KEEP_DISTANCE 0x80

struct implode_work {                   /* 89b8h bytes */
    uint16_t distance;                  /* of the last match, - 1 */
    uint16_t output_bytes, output_bits;
    uint16_t distance_low_bits, distance_low_mask;
    uint16_t mode;
    uint16_t dictionary_size;
    uint8_t distance_bits[DISTANCE_CODES], distance_codes[DISTANCE_CODES];
    uint8_t symbol_bits[CODE_ERROR];
    uint16_t symbol_codes[CODE_ERROR];
    read_callback read_data;
    write_callback write_data;
    uint16_t first_position[PAIR_HASHES + 1];           /* by HASH: index of positions */
    uint8_t output[OUTPUT_BLOCK + 2];
    uint8_t input[2 * INPUT_BLOCK + MAX_REPEAT];        /* dictionary, 516 bytes of the last block, new block */
    uint16_t positions[2 * INPUT_BLOCK + MAX_REPEAT];   /* of all pairs of letters in input, sorted by hash and position */
};

static struct implode_work far *work;
static int16_t prefix_table[MAX_REPEAT + 1];

static void flush_output(void)
{
    uint16_t size = OUTPUT_BLOCK;
    uint8_t next, partial;

    work->write_data((char far *)work->output, &size);
    partial = work->output[work->output_bytes];
    next = work->output[OUTPUT_BLOCK];
    work->output_bytes -= OUTPUT_BLOCK;
    for (size = 0; size < sizeof(work->output); size++) work->output[size] = 0;
    if (work->output_bytes != 0) work->output[0] = next;
    if (work->output_bits != 0) work->output[work->output_bytes] = partial;
}

static void put_bits(uint16_t count, uint16_t bits)
{
    uint16_t old_bits;

    if (count > 8) {
        put_bits(8, bits);
        bits >>= 8;
        count -= 8;
    }
    old_bits = work->output_bits;
    work->output[work->output_bytes] |= bits << old_bits;
    work->output_bits += count;
    if (work->output_bits > 8) work->output[++work->output_bytes] = bits >> (8 - old_bits);
    else if (work->output_bits == 8) work->output_bytes++;
    work->output_bits &= 7;
    if (work->output_bytes >= OUTPUT_BLOCK) flush_output();
}

#define PUT_SYMBOL(symbol) put_bits(work->symbol_bits[symbol], work->symbol_codes[symbol])

/* Fills first_position and positions for the input from start up to, but not including, end */
static void sort_pairs(uint16_t start, uint16_t end)
{
    uint16_t i, sum;

    for (i = 0; i < PAIR_HASHES; i++) work->first_position[i] = 0;
    for (i = start; i != end; i++) work->first_position[HASH(&work->input[i])]++;
    for (i = sum = 0; i < PAIR_HASHES; i++) work->first_position[i] = sum += work->first_position[i];
    while (end-- != start) work->positions[--work->first_position[HASH(&work->input[end])]] = end;
}

/* Number of equal bytes from the offset matched on, at most MAX_REPEAT */
static uint16_t compare(uint8_t far *a, uint8_t far *b, uint16_t matched)
{
    while (matched < MAX_REPEAT && a[matched] == b[matched]) matched++;
    return matched;
}

#define LAST_TWO(p) (*(uint16_t far *)&(p)[best - 2])

/* The longest repetition of the input at a position, its length and work->distance; of several the nearest. 0: none.
   Two letters are always equal when hash and first letter agree */
static uint16_t find_repetition(uint16_t at)
{
    uint8_t far *input = work->input;
    uint8_t far *here = &input[at];
    uint16_t far *position = &work->positions[work->first_position[HASH(here)]];
    uint16_t limit = at - 1;
    uint16_t best = 1, matched, known, end, start;
    int16_t prefix;
    uint16_t length;

    if (*position < at + 1 - work->dictionary_size) {                           /* forget what is too far away */
        do position++; while (*position < at + 1 - work->dictionary_size);
        work->first_position[HASH(here)] = position - work->positions;
    }
    if (*position >= limit) return 0;
    do {
        start = *position;
        if (input[start + best - 1] == here[best - 1] && input[start] == here[0]
            && (matched = compare(&input[start], here, 2)) >= best) {
            work->distance = at - start - 1;
            best = matched;
            if (best >= LONG_MATCH) {
                if (best == MAX_REPEAT || position[1] >= limit) return best;
                if (position[2] < limit) goto long_match;
            }
        }
    } while (*++position < limit);
    return best < 2 ? 0 : best;

long_match:
    prefix_table[0] = -1;                               /* how many letters fit again when the match ends after n letters */
    prefix_table[1] = 0;
    prefix = 0;
    length = 1;
    for (;;) {
        do
            if (here[length] == here[prefix] || (prefix = prefix_table[prefix]) < 0) prefix_table[++length] = ++prefix;
        while (length < best);
        do {
            end = start + matched;                      /* up to here the letters are known */
            known = prefix_table[matched] < 0 ? 0 : prefix_table[matched];
            do
                if ((start = *++position) >= limit) return best;
            while (start + known < end);
            if (LAST_TWO(&input[start]) == LAST_TWO(here)) {
                if (start + known != end) known = 0;
            } else {
                do
                    if ((start = *++position) >= limit) return best;
                while (LAST_TWO(&input[start]) != LAST_TWO(here) || input[start] != here[0]);
                known = 2;
            }
            matched = compare(&input[start], here, known);
            if (matched >= best) work->distance = at - start - 1;
        } while (matched <= best);
        best = matched;
        if (best == MAX_REPEAT) return best;
    }
}

static void put_repetition(uint16_t length)
{
    uint16_t low_bits = length == 2 ? 2 : work->distance_low_bits;
    uint16_t code = work->distance >> low_bits;

    PUT_SYMBOL(length + LENGTH_BIAS);
    put_bits(work->distance_bits[code], work->distance_codes[code]);
    put_bits(low_bits, work->distance & (length == 2 ? 3 : work->distance_low_mask));
}

#define TOO_FAR(length) ((length) == 2 && work->distance >= LENGTH_2_MAX_DISTANCE)

/* Packs input[at] and returns the next position */
static uint16_t pack_next(uint16_t at, uint16_t end, int16_t input_ended)
{
    uint16_t length, next_length, distance;

    length = find_repetition(at);
    while (length != 0 && !TOO_FAR(length)) {
        if (input_ended && at + length > end) {
            length = end - at;
            if (length < 2 || TOO_FAR(length)) break;
        } else if (length < GOOD_MATCH && at + 1 < end) {               /* better with the next letter? */
            distance = work->distance;
            next_length = find_repetition(at + 1);
            if (next_length > length + 1 || (next_length > length && distance > KEEP_DISTANCE)) {
                PUT_SYMBOL(work->input[at]);
                at++;
                length = next_length;
                continue;
            }
            work->distance = distance;
        }
        put_repetition(length);
        return at + length;
    }
    PUT_SYMBOL(work->input[at]);
    return at + 1;
}

static void pack(void)
{
    uint16_t dictionary = work->dictionary_size;
    uint16_t at = dictionary + MAX_REPEAT, from, wanted, loaded, count, end;
    int16_t input_ended = 0;
    int16_t blocks = 0;                 /* 0, 1, 2 or more: how much of the dictionary is filled */

    work->output[0] = work->mode;
    work->output[1] = work->distance_low_bits;
    work->output_bytes = 2;
    for (count = 2; count < OUTPUT_BLOCK + 2; count++) work->output[count] = 0;
    work->output_bits = 0;
    while (!input_ended) {
        wanted = INPUT_BLOCK;
        loaded = 0;
        do {
            if ((count = work->read_data((char far *)&work->input[dictionary + MAX_REPEAT + loaded], &wanted)) == 0) {
                input_ended = 1;
                break;
            }
            loaded += count;
            wanted -= count;
        } while (wanted != 0);
        if (loaded == 0 && blocks == 0) break;
        end = dictionary + loaded;                      /* 516 bytes stay for the next time, a repetition could go on */
        if (input_ended) end += MAX_REPEAT;
        from = blocks == 0 ? at : blocks == 1 ? at - dictionary + MAX_REPEAT : at - dictionary;
        if (blocks == 0 && dictionary != INPUT_BLOCK) blocks++;
        blocks = blocks < 2 ? blocks + 1 : 2;
        sort_pairs(from, end + 1);
        while (at < end) at = pack_next(at, end, input_ended);
        if (!input_ended) {
            movedata(FP_SEG(work), FP_OFF(&work->input[INPUT_BLOCK]), FP_SEG(work), FP_OFF(work->input), dictionary + MAX_REPEAT);
            at -= INPUT_BLOCK;
        }
    }
    PUT_SYMBOL(CODE_END);
    if (work->output_bits != 0) work->output_bytes++;
    work->write_data((char far *)work->output, &work->output_bytes);
}

/* mode: PKWARE_BINARY or PKWARE_ASCII; dictionary_size: DICTIONARY_ */
uint16_t far pascal implode(read_callback read_data, write_callback write_data, char far *workspace, uint16_t far *mode, uint16_t far *dictionary_size)
{
    int16_t i;
    uint16_t symbol, extra;

    work = (struct implode_work far *)workspace;
    work->read_data = read_data;
    work->write_data = write_data;
    work->dictionary_size = *dictionary_size;
    work->mode = *mode;
    work->distance_low_bits = 4;
    switch (work->dictionary_size) {
    case DICTIONARY_LARGE: work->distance_low_bits++;
    case DICTIONARY_MEDIUM: work->distance_low_bits++;
    case DICTIONARY_SMALL: break;
    default: return PKWARE_BAD_DICTIONARY;
    }
    work->distance_low_mask = (1 << work->distance_low_bits) - 1;
    switch (work->mode) {
    case PKWARE_BINARY:
        for (i = 0; i < LETTERS; i++) {
            work->symbol_bits[i] = 9;
            work->symbol_codes[i] = i << 1;
        }
        break;
    case PKWARE_ASCII:
        for (i = 0; i < LETTERS; i++) {
            work->symbol_bits[i] = pkware_letter_bits[i] + 1;
            work->symbol_codes[i] = pkware_letter_codes[i] << 1;
        }
        break;
    default: return PKWARE_BAD_MODE;
    }
    symbol = CODE_LENGTH;
    for (i = 0; i < LENGTH_CODES; i++)
        for (extra = 0; extra < (uint16_t)1 << pkware_length_extra_bits[i]; extra++) {
            work->symbol_bits[symbol] = pkware_length_bits[i] + pkware_length_extra_bits[i] + 1;
            work->symbol_codes[symbol++] = (((extra << pkware_length_bits[i]) | pkware_length_codes[i]) << 1) | 1;
        }
    for (i = 0; i < DISTANCE_CODES; i++) {
        work->distance_bits[i] = pkware_distance_bits[i];
        work->distance_codes[i] = pkware_distance_codes[i];
    }
    pack();
    return PKWARE_OK;
}
