/*
 * $0134CC sor2_kind26_charge_state: the enemy in A2, the dispatcher's
 * D3.B. The dispatcher reads no register it leaves; work RAM and the
 * stage 6 sounds are compared. The sweeps take each step with the count
 * run out, step 1 with the count equal to its step (+$FC / $14), a hit
 * with and without a wait, and the step 1 end.
 * A hit's reaction makes a sound request that reads the Z80 bus in the
 * driver; those captures replay and are compared since 2026-12-07
 * (nothing follows the reaction here).
 *
 * @from 60700
 * @every 1
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --or8 0F 01
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 01
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 02 --set8 FC 28
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 40 --or8 49 02 --set8 4A 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 40 --or8 49 02 --set8 4A 03 --or8 1E 01
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 02 --set8 4A 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 02 --set8 4A 02
 * @mutant s/uint32_t speed = (s << 12) + (s << 11);/uint32_t speed = (s << 12) + (s << 10);/
 * @mutant s/if ((t.dirs \& 0x01u) == 0u) {/if ((t.dirs \& 0x02u) == 0u) {/
 * @mutant s/sor2_w16(self + OBJ_COUNT_D0, t.dx);/sor2_w16(self + OBJ_COUNT_D0, t.dy);/
 * @mutant s/\/ 0x14u);/\/ 0x10u);/
 * @mutant s/if (was <= q) {/if (was < q) {/
 * @mutant s/| 0x003Cu));/| 0x003Au));/
 * @mutant s/if (sor2_r8(self + OBJ_WAIT_4A) == 0u) {/if (sor2_r8(self + OBJ_WAIT_4A) == 1u) {/
 * @mutant s/sor2_w16(self + OBJ_STEP, 2u);/sor2_w16(self + OBJ_STEP, 0u);/
 * @mutant s/sor2_w8(self + OBJ_WAIT_CB, 0xB4u);/sor2_w8(self + OBJ_WAIT_CB, 0xB5u);/
 * @mutant s/if ((n \& 0x8000u) == 0u) return;/if (n != 0u) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind26_charge_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0134CCu, call, "sor2_kind26_charge_state", 2u)
