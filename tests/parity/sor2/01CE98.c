/*
 * $01CE98 sor2_kind14_leave: the enemy in A2, the dispatcher's D3.B. The
 * dispatcher reads A2 after it (the $01D1F8 ending can leave another
 * object there), so the returned A2 is compared; work RAM is too.
 *
 * @every 1
 * @from 20180
 * @mutant s/x < -0x30 || x > 0x0170/x < -0x20 || x > 0x0170/
 * @mutant s/x < -0x30 || x > 0x0170/x < -0x30 || x > 0x0160/
 * @mutant s/return sor2_twin_remove(twin, self);/return self;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind14_leave(in->a[2], (uint8_t)in->d[3]) == ref->end.a[2];
}

SOR2_PARITY_ENTRY(0x01CE98u, call, "sor2_kind14_leave", 2u)
