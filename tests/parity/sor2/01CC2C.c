/*
 * $01CC2C sor2_kind14_wait_turn: the enemy in A2, the dispatcher's D3.B.
 * The dispatcher reads A2 after it (the $01D1F8 ending can leave another
 * object there), so the returned A2 is compared; work RAM and the sound
 * requests are too. No capture turns at the right edge (screen X $190 or
 * more): that bound is unchecked. The split ($01CD36, sound $0214)
 * reads the Z80 bus; such captures replay since 2026-12-07, but none of
 * this entry's captures reaches the split (the area move never clamps
 * here), so its mutants are not rejected and are left out: it is still
 * unchecked. The D3.B that $00F234 leaves for
 * the attack only matters for a frame with no attack box, which no
 * capture has.
 *
 * @every 1
 * @from 16120
 * @mutant s/v < limit ? v : limit/v/
 * @mutant s/if (x >= -0x50) {/if (x >= -0x40) {/
 * @mutant s/uint16_t left = 1u;/uint16_t left = 0u;/
 * @mutant s/set_anim(self, 0x0030u);/set_anim(self, 0x0032u);/
 * @mutant s/if (t.found) sor2_w32/if (!t.found) sor2_w32/
 * @mutant s/(uint16_t)(wait - 1u)/(uint16_t)(wait - 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind14_wait_turn(in->a[2], (uint8_t)in->d[3]) == ref->end.a[2];
}

SOR2_PARITY_ENTRY(0x01CC2Cu, call, "sor2_kind14_wait_turn", 2u)
