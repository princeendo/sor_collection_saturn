/*
 * $022072 sor2_ending_picture0: no inputs; its caller reads no register
 * it leaves. Work RAM is compared.
 *
 * @from 131170
 * @every 1
 * @mutant s/set_picture(0x028F56u, 0x02EEC6u/set_picture(0x028F57u, 0x02EEC6u/
 * @mutant s/PIC_FRAMES = 0x0168u/PIC_FRAMES = 0x0169u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_picture0();
    return true;
}

SOR2_PARITY_ENTRY(0x022072u, call, "sor2_ending_picture0", 0u)
