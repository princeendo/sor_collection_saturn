/*
 * $022076 sor2_ending_picture1: no inputs; its caller reads no register
 * it leaves. Work RAM is compared.
 *
 * @from 132300
 * @every 1
 * @mutant s/0x029FAAu, 0x02F07Cu, 0x02F8A6u/0x029FAAu, 0x02F07Du, 0x02F8A6u/
 * @mutant s/0x029FAAu, 0x02F07Cu, 0x02F8A6u/0x029FAAu, 0x02F07Cu, 0x02F8A7u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_picture1();
    return true;
}

SOR2_PARITY_ENTRY(0x022076u, call, "sor2_ending_picture1", 0u)
