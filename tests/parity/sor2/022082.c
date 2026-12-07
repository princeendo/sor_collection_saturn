/*
 * $022082 sor2_ending_picture4: no inputs; its caller reads no register
 * it leaves. Work RAM is compared.
 *
 * @from 136390
 * @every 1
 * @mutant s/0x02CB40u, 0x02F524u/0x02CB41u, 0x02F524u/
 * @mutant s/0x02F524u, 0x02F90Cu/0x02F524u, 0x02F90Du/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_picture4();
    return true;
}

SOR2_PARITY_ENTRY(0x022082u, call, "sor2_ending_picture4", 0u)
