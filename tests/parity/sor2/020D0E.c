/*
 * $020D0E sor2_build_sprites: $020D0E: the object in A5; its callers
 * reuse only A5 and D6, which the routine leaves alone (callers at
 * $020C08-$020CCA, $022F6E).
 *
 * @every 750
 * @sweep 2 -160 160
 * @sweep 6 -160 160
 * @sweep E 0 1
 * @sweep 1E 0 65280 --step 256
 * @mutant s/0x80u + sor2_r16(obj + OBJ_Y)/0x81u + sor2_r16(obj + OBJ_Y)/
 * @mutant s/y >= 0x170u/y >= 0x16Fu/
 * @mutant s/x >= 0x1C0u/x > 0x1C0u/
 * @mutant s/x < 0x60u/x <= 0x60u/
 * @mutant s/y < 0x60u/y <= 0x60u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_build_sprites(in->a[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x020D0Eu, call, "sor2_build_sprites", 5u)
