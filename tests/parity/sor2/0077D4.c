/*
 * $0077D4 sor2_life_step: the player in A2, the caller's D3. Its callers
 * pass D3.B on to the next state dispatcher, so the D3.B it leaves is
 * compared; work RAM and the port writes (from $001D3E) too.
 *
 * @every 470
 * @sweep A8 -4 4
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 36
 * @mutant s/>= 0x36u) return d3/>= 0x37u) return d3/
 * @mutant s/(uint16_t)(shown - 1u)/(uint16_t)(shown - 2u)/
 * @mutant s/(uint16_t)(shown + 2u)/(uint16_t)(shown + 1u)/
 * @mutant s/(int16_t)life < (int16_t)shown/(int16_t)life > (int16_t)shown/
 * @mutant s/return (uint8_t)PLAYER_BAR_TILES;/return d3;/
 * @mutant s/sor2_draw_bar(self, PLAYER_BAR_TILES)/sor2_draw_bar(self, 0x87D187DAu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_life_step(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x0077D4u, call, "sor2_life_step", 2u)
