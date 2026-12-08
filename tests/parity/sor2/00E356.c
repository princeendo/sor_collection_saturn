/*
 * $00E356 sor2_take_effect_slot: no input. Its callers read C and A0 (some
 * use A0 without testing C), both compared; it restores D2.
 *
 * No route capture takes the thirteenth slot or finds none free; two
 * sweeps make the first twelve, then all thirteen, busy (the none-free
 * ending leaves A0 = $FFFC00).
 *
 * @every 1
 * @sweep FFFA60 0 0 --or8 FFFA60 01 --or8 FFFA80 01 --or8 FFFAA0 01 --or8 FFFAC0 01 --or8 FFFAE0 01 --or8 FFFB00 01 --or8 FFFB20 01
 * @sweep FFFA60 0 0 --or8 FFFA60 01 --or8 FFFA80 01 --or8 FFFAA0 01 --or8 FFFAC0 01 --or8 FFFAE0 01 --or8 FFFB00 01 --or8 FFFB20 01 --or8 FFFB40 01 --or8 FFFB60 01 --or8 FFFB80 01 --or8 FFFBA0 01 --or8 FFFBC0 01
 * @sweep FFFA60 0 0 --or8 FFFA60 01 --or8 FFFA80 01 --or8 FFFAA0 01 --or8 FFFAC0 01 --or8 FFFAE0 01 --or8 FFFB00 01 --or8 FFFB20 01 --or8 FFFB40 01 --or8 FFFB60 01 --or8 FFFB80 01 --or8 FFFBA0 01 --or8 FFFBC0 01 --or8 FFFBE0 01
 * @mutant s/EFFECT_STRIDE = 0x20u/EFFECT_STRIDE = 0x10u/
 * @mutant s/sor2_w8(obj + 0x1Fu, 0u);/sor2_w8(obj + 0x1Fu, 1u);/
 * @mutant s/return (sor2_slot_t){true, obj};$/return (sor2_slot_t){true, obj + EFFECT_STRIDE};/
 * @mutant s/EFFECT_COUNT = 13u/EFFECT_COUNT = 12u/
 * @mutant s/return (sor2_slot_t){false, obj};/return (sor2_slot_t){false, obj - EFFECT_STRIDE};/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    const sor2_slot_t r = sor2_take_effect_slot();
    return r.found == ((ref->end.sr & 1u) == 0u) && r.obj == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x00E356u, call, "sor2_take_effect_slot", 0u)
