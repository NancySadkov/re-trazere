/* Random numbers: dice rolls on the running generator, and the room generator that repeats its numbers for the same place.
   Both are 8 bit shift registers: bit 0 xor bit 3 comes in at the top. */
#include "leg.h"

/* 2418 3 to 18 */
uint16_t roll_three_d6(void)
{
    return roll_n_plus_one_d6(2);
}

/* 241b Sum of dice_minus_1 + 1 six-sided dice */
uint16_t roll_n_plus_one_d6(uint16_t dice_minus_1)
{
    uint16_t dice = dice_minus_1 + 1, total = dice;

    do total += random_below_six(); while (--dice);
    return total;
}

/* 2430 Sum of dice_minus_1 + 1 eight-sided dice */
uint16_t roll_n_plus_one_d8(uint16_t dice_minus_1)
{
    uint16_t dice = dice_minus_1 + 1, total = dice;

    do total += random_byte() & D8_MASK; while (--dice);
    return total;
}

/* 2447 0 to 99 */
uint16_t random_percent(void)
{
    return random_below(PERCENT);
}

/* 244b 0 to 5 */
uint16_t random_below_six(void)
{
    return random_below(SIX_SIDES);
}

/* 244d 0 to limit - 1 */
uint16_t random_below(uint8_t limit)
{
    return (uint16_t)random_byte() * limit >> 8;
}

/* 2457 Next state of the running generator; state 0 would stay 0 */
uint8_t random_byte(void)
{
    uint8_t feedback = (rng_state >> 3 ^ rng_state) & 1;

    return rng_state = (uint8_t)(rng_state >> 1 | feedback << 7);
}

/* 2474 Seeds the room generator from the place of the room (outdoors also from the map square); returns the seed with the rest of the hash */
uint16_t seed_room_random(void)
{
    uint16_t hash = 0;
    uint8_t low;

    if (field_battle_flag & FIELD_POPULATED) hash = (uint8_t)(party_mob.grid.each.x << 4 | party_mob.grid.each.y);
    hash += room_map_x;
    hash ^= hash << 2;
    low = LOW(hash);
    hash = WORD(HIGH(hash), low << 4 | low >> 4) | room_map_y;
    low = LOW(hash);
    hash = (WORD(HIGH(hash), low >> 2 | low << 6) ^ room_map_y) + dungeon_level;
    low = LOW(dungeon_index);
    hash ^= (uint8_t)(low >> 3 | low << 5);
    if (LOW(hash) == 0) hash = RNG_ZERO_SUBSTITUTE;
    room_rng_state = LOW(hash);
    return hash;
}

/* 24cd Next state of the room generator; state 0 continues as 7fh or ffh would */
uint8_t seeded_random_byte(void)
{
    uint8_t old_state = room_rng_state, feedback;

    if (old_state == 0) room_rng_state = RNG_ZERO_SUBSTITUTE;
    feedback = (old_state >> 3 ^ room_rng_state) & 1;
    return room_rng_state = (uint8_t)(room_rng_state >> 1 | feedback << 7);
}
