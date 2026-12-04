/*
 * $011BA2 sor2_knock_off_linked: the object in A2. Its callers read no
 * register or flag it leaves (two drop their return address and return,
 * to dispatchers that read none either); only work RAM is compared.
 *
 * @every 3
 * @sweep 0E 0 1
 * @mutant s/if ((flags \& 0x01u) == 0u) {/if ((flags \& 0x01u) != 0u) {/
 * @mutant s/OBJ_STATE, 4u)/OBJ_STATE, 2u)/
 * @mutant s/0xFFFD0000u/0xFFFE0000u/
 * @mutant s/| 0x10u)/| 0x20u)/
 * @mutant s/0u - sor2_r32(other + OBJ_SPEED_X)/sor2_r32(other + OBJ_SPEED_X)/
 * @mutant s/(flags \& ~0x01u)/(flags)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_knock_off_linked(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x011BA2u, call, "sor2_knock_off_linked", 2u)
