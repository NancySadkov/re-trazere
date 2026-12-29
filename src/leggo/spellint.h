/* Internal functions of the spell modules (runes, effects, missiles, casting, combat) that are not in protos.h.
   The functions with `segment` follow the ES register of the original: see effect_segment in runes.c */
Segment apply_effects_segment(uint8_t cell_x, uint8_t cell_y, Rune *runes_end, Segment segment);
StoredContinuous store_continuous_segment(Rune *runes, int16_t runes_minus_1, Segment segment);
void add_missile_segment(uint8_t cell_xy, uint8_t slot, uint8_t direction, Segment segment);
uint8_t add_continuous_segment(uint8_t cell_xy, uint8_t slot, uint8_t direction, Segment segment);
Segment apply_damage_segment(Segment segment);
bool8 status_icons_shown(void);

/* Second and third entry of cast_prepared_spell: without its own target, with given power */
void release_prepared_spell(HeroRecord *hero, uint8_t spell_slot, uint16_t target_cell);
void cast_with_given_power(HeroRecord *hero, uint8_t spell_slot, uint8_t power, uint16_t target_cell);
