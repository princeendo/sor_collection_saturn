/*
 * $02207A sor2_ending_picture2: no inputs; its caller reads no register
 * it leaves. Work RAM is compared.
 *
 * @from 133450
 * @every 1
 * @mutant s/0x02AA04u, 0x02F222u/0x02AA05u, 0x02F222u/
 * @mutant s/0x02F222u, 0x02F8C8u/0x02F222u, 0x02F8C9u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_picture2();
    return true;
}

SOR2_PARITY_ENTRY(0x02207Au, call, "sor2_ending_picture2", 0u)
