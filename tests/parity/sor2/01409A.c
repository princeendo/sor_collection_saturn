/*
 * $01409A sor2_kind8_throw_state_d3: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $013A5A state $1C), which hands the D3.B it
 * leaves to the next handler when +$DE bit 4 is set; D3.B is compared.
 *
 * @every 1
 * @sweep 20 -400 400 --max 8
 * @sweep 20 -400 400 --step 3 --poke 24 100 --max 8
 * @mutant s/THROW_RANGE_X = 0x50u/THROW_RANGE_X = 0x4Fu/
 * @mutant s/t.dx > THROW_RANGE_X/t.dy > THROW_RANGE_X/
 * @mutant s/ || sor2_off_screen_x(self)//
 * @mutant s/0xFFFE0000u/0xFFFF0000u/
 * @mutant s/OBJ_STATE, 0x20u/OBJ_STATE, 0x22u/
 * @mutant s/OBJ_FLAGS_49) \& 0x7Fu/OBJ_FLAGS_49) \& 0xFFu/
 * @mutant s/const uint8_t d3 = sor2_target_d3(t);/const uint8_t d3 = 0u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind8_throw_state_d3(in->a[2]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x01409Au, call, "sor2_kind8_throw_state_d3", 2u)
