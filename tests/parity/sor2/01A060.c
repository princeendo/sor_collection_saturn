/*
 * $01A060 sor2_kind32_hover: the enemy in A2. Its callers ($019D8A,
 * $019E3A, $01A78A) read no register it leaves.
 *
 * @from 24900
 * @every 1
 * @sweep 5E -48 48 --step 3 --max 32
 * @sweep C0 -16 16 --set8 C2 00 --set8 C3 00 --max 32
 * @sweep C2 -1 1 --set8 C0 00 --set8 C1 00 --set8 C2 3E --set8 C3 85 --set8 FC 00 --set8 FD 00 --set8 FE 7F --set8 FF FF --max 8
 * @mutant s/lift -= LIFT_STEP;/lift -= 0x1F00u;/
 * @mutant s/lift += LIFT_STEP;/lift += 0x1F00u;/
 * @mutant s/LIFT_DAMP = 0x1E85u/LIFT_DAMP = 0x1E00u/
 * @mutant s/if (lift <= LIFT_STEP)/if (lift < LIFT_STEP)/
 * @mutant s/0u - (lift << 4)/0u - (lift << 3)/
 * @mutant s/if (h > low)/if (h >= low)/
 * @mutant s/} else if (h < high)/} else if (h <= high)/
 * @mutant s/? height : 0u/? height : 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_hover(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A060u, call, "sor2_kind32_hover", 2u)
