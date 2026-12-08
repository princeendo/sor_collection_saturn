/*
 * $011C62 sor2_kind46_fuse_light_state: the item in A2. Its caller
 * $010AF0 reads no register it leaves; work RAM is compared.
 *
 * No recorded route runs kind $46's state $10 (M2.2c-coverage).
 * Reachability is unproven: no write of state $10 into a kind $46 object
 * was found (no MOVE.W #$10 to an object's state outside A2 self-writes
 * of other kinds), nor ruled out (a write through a register or table).
 * The captures are kind $46's bounce ($011CF8, the same caller and A2)
 * replayed from $011C62 (@capture-at), the same captures as 011CF8.c.
 * The fuse it lights is never below $3C, so it then only moves ($011C7A
 * is checked by 011C7A.c). The sweep sets state $10.
 *
 * @capture-at 011CF8
 * @from 20100
 * @every 1
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 10 --max 64
 * @mutant s/FUSE_BASE = 0x003Cu,/FUSE_BASE = 0x003Du,/
 * @mutant s/FUSE_RANGE = 0x00C8u,/FUSE_RANGE = 0x0064u,/
 * @mutant s/STATE_COUNT = 0x0008u,/STATE_COUNT = 0x000Au,/
 * @mutant s/    sor2_kind46_fuse_count_state(self);$/    (void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind46_fuse_light_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x011C62u, call, "sor2_kind46_fuse_light_state", 2u)
