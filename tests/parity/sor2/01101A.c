/*
 * $01101A sor2_place_linked: $01101A: the object in A5 and the caller's
 * D2; its one caller, $020BDC, passes on the D2 it leaves (all 32 bits
 * compared with the reference's at the return), and reads no other
 * register it leaves.
 *
 * @every 216
 * @sweep 18 0 0 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00
 * @sweep 18 -3 3 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00
 * @sweep 18 -3 3 --or8 0F 01 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00
 * @sweep 0E 0 8 --step 2 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00
 * @sweep 18 6 6 --set8 0C 00 --set8 0D 00 --set8 0E 00 --set8 0F 04 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00 --setreg D2 5A5AA5A5
 * @mutant s/x = 0u - x;/x = 1u - x;/
 * @mutant s/- 0x10000u);/- 0x8000u);/
 * @mutant s/+ 8u) \& 0x0Fu) ^ 0x01u)/+ 8u) \& 0x0Fu))/
 * @mutant s/4u \* sor2_r16(obj + OBJ_FRAME)/2u * sor2_r16(obj + OBJ_FRAME)/
 * @mutant s/| 0x10u));/| 0x30u));/
 * @mutant s/if (at == 0u) {/if (0) {/
 * @mutant s/^        return d2;/        return 0u;/
 * @mutant s/        return d2 \& 0xFFFF0000u;/        return d2;/
 * @mutant s/return (d2 \& 0xFFFF0000u) | at;/return d2 \& 0xFFFF0000u;/
 * @mutant s/^    return d2;$/    return d2 ^ 0x10000u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_place_linked(in->a[5], in->d[2]) == ref->end.d[2];
}

SOR2_PARITY_ENTRY(0x01101Au, call, "sor2_place_linked", 5u)
