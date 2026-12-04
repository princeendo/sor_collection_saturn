/*
 * $01101A sor2_place_linked: $01101A: the object in A5; its one caller,
 * $020BDC, reads no register it leaves.
 *
 * @every 216
 * @sweep 18 0 0 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00
 * @sweep 18 -3 3 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00
 * @sweep 18 -3 3 --or8 0F 01 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00
 * @sweep 0E 0 8 --step 2 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00
 * @mutant s/x = 0u - x;/x = 1u - x;/
 * @mutant s/- 0x10000u);/- 0x8000u);/
 * @mutant s/+ 8u) \& 0x0Fu) ^ 0x01u)/+ 8u) \& 0x0Fu))/
 * @mutant s/4u \* sor2_r16(obj + OBJ_FRAME)/2u * sor2_r16(obj + OBJ_FRAME)/
 * @mutant s/| 0x10u));/| 0x30u));/
 * @mutant s/if (at == 0u) {/if (0) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_place_linked(in->a[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x01101Au, call, "sor2_place_linked", 5u)
