/*
 * Four chain slots spread across from an object (M2.2c, Stage 7).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

/*
 * @routine $01E196
 *
 * Spread the slot `part` (A0) of `self` (A2) and the next three slots of
 * its chain across from self: with d = $50 - `d1` (D1.W) - $0A, `part`
 * at d ($01E1CA), then the next slots ($01E1BA) at d / 4, 2 * (d / 4)
 * and 3 * (d / 4) (words; d / 4 a logical shift). Its callers ($01E15C,
 * $01E186) restore D1 and A0 and read no other register it leaves.
 */
void sor2_chain_spread_x(uint32_t self, uint32_t part, uint16_t d1) {
    const uint16_t d = (uint16_t)(0x50u - d1 - 0x0Au);
    sor2_chain_place_x(self, part, d);
    const uint16_t q = (uint16_t)(d >> 2);
    part = sor2_chain_next_x(self, part, q);
    part = sor2_chain_next_x(self, part, (uint16_t)(q + q));
    (void)sor2_chain_next_x(self, part, (uint16_t)(q + q + q));
}
