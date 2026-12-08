/*
 * $01FF0C sor2_kind32_thrown_landing_state: the enemy in A2, from the
 * enemy dispatcher ($00DDE6, table $01F626 state $24), which reads no
 * register it leaves; work RAM is compared.
 *
 * No recorded route runs state $24 (M2.2c-coverage). Its writer is kind
 * $32's fall ($01FFE2 in $01FF3C) on landing from a throw with +$48 bit
 * 6, which the throw release sets ($00D3D4, $00EDC8) when the thrower's
 * kind has a nonzero Z speed in its table; reachability is unproven (no
 * route threw a kind $32 that way). The captures are kind $32's walk
 * ($01F800, the same dispatcher and A2) replayed from $01FF0C
 * (@capture-at), the same captures as 01F800.c. Every sweep sets state
 * $24. The sweeps: +$D0 at 1 (it stands, +$CE cleared), 2 (counts) and 0
 * (wraps to $FFFF).
 *
 * @capture-at 01F800
 * @from 124800
 * @every 1
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 24 --set8 D0 00 --set8 D1 01 --set8 CE 00 --set8 CF 03 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 24 --set8 D0 00 --set8 D1 02 --max 64
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 24 --set8 D0 00 --set8 D1 00 --max 64
 * @mutant s/if (left != 0u) return;/if (left > 1u) return;/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);//
 * @mutant s/OBJ_ANIM) \& 0x01u)/OBJ_ANIM) \& 0xFFFFu)/
 * @mutant s/(sor2_r16(self + OBJ_MOVE_D0) - 1u)/(sor2_r16(self + OBJ_MOVE_D0) - 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_thrown_landing_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01FF0Cu, call, "sor2_kind32_thrown_landing_state", 2u)
