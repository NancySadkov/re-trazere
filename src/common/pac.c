/* Unpacks .PAC data (byte pair encoding). The tables are variables of the program, as in the original. LEGPIC and SELECT */
#include "program.h"

/* Writes a symbol: a plain byte, or the two symbols of a pair with a number up to pair_limit,
   whose parts may only use pairs with lower numbers. Returns the next address. */
static uint8_t far *near expand_symbol(uint8_t symbol, int16_t pair_limit, uint8_t far *dest)
{
    uint8_t entry;

    while (pair_limit >= 0) {
        entry = pac_code_lookup[symbol];
        if (entry == 0) break;                                  /* no code of a pair */
        if (entry != PAC_LOOKUP_SEARCH) {
            entry &= ~PAC_LOOKUP_PAIR;                          /* code of just one pair */
            if (entry > pair_limit) break;
            pair_limit = entry;
        }
        else {
            while (pair_limit >= 0 && pac_pair_codes[pair_limit] != symbol) pair_limit--;
            if (pair_limit < 0) break;
        }
        dest = expand_symbol(pac_pair_first[pair_limit], pair_limit - 1, dest);
        symbol = pac_pair_second[pair_limit];
        pair_limit--;
    }
    *dest++ = symbol;
    return dest;
}

/* LEGPIC 06cb, SELECT 11df. Unpacks blocks of substituted byte pairs. Big-endian words: last pair number (bit 15 = another block
   follows) and data length - 1; then the codes, second and first bytes of the pairs, then the data */
void depack_pac(uint8_t far *packed, uint8_t far *dest)
{
    uint16_t header, bytes_left, last_pair, i;
    uint8_t symbol;

    do {
        header = WORD(packed[0], packed[1]);
        bytes_left = WORD(packed[2], packed[3]) + 1;
        packed += 4;
        last_pair = header & PAC_PAIR_COUNT_MASK;
        depack_build_lookup(packed, last_pair);
        for (i = 0; i <= last_pair; i++) pac_pair_codes[i] = *packed++;
        for (i = 0; i <= last_pair; i++) pac_pair_second[i] = *packed++;
        for (i = 0; i <= last_pair; i++) pac_pair_first[i] = *packed++;
        do {
            symbol = *packed++;
            if (pac_code_lookup[symbol] == 0) *dest++ = symbol;
            else dest = expand_symbol(symbol, last_pair, dest);
        } while (--bytes_left != 0);
    } while (header & PAC_MORE_BLOCKS);
}

/* LEGPIC 0713, SELECT 1227. Expands one byte of the packed data; returns the next address */
uint8_t far *depack_expand_byte(uint16_t symbol, uint16_t last_pair, uint8_t far *dest)
{
    return expand_symbol(LOW(symbol), last_pair, dest);
}

/* LEGPIC 0736, SELECT 124a. Expands a part of the pair number pair_limit; returns the next address */
uint8_t far *depack_expand_next(uint16_t symbol, uint16_t pair_limit, uint8_t far *dest)
{
    return expand_symbol(LOW(symbol), pair_limit - 1, dest);
}

/* LEGPIC 0748, SELECT 125c. Table for quick decisions: 0 plain byte, 80h + n code of pair n only, ff search (used twice, or pair
   number above 7fh) */
void depack_build_lookup(uint8_t far *codes, uint16_t last_pair)
{
    int16_t i;
    uint8_t code;

    for (i = 0; i < 2 * PAC_LOOKUP_WORDS; i++) pac_code_lookup[i] = 0;
    for (i = last_pair; i >= 0; i--) {
        code = codes[i];
        if (pac_code_lookup[code] == 0 && !(i & PAC_LOOKUP_PAIR))
            pac_code_lookup[code] = PAC_LOOKUP_PAIR | i;
        else
            pac_code_lookup[code] = PAC_LOOKUP_SEARCH;
    }
}
