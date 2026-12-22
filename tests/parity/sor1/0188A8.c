/*
 * $0188A8 sor1_digits_send: the address of the byte A6, the cell of 0 D6 (A1 is $C00000). No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 97 --setreg A6 FFD900
 * @sweep FFFF00 0 0 --set8 FFD900 08 --setreg A6 FFD900 --setreg D6 7DB
 * @mutant s/VDP_DATA, (uint16_t)((digits >> 4)/VDP_DATA, (uint16_t)((digits >> 3)/
 * @mutant s/VDP_DATA, (uint16_t)((digits \& 0x0Fu)/VDP_DATA, (uint16_t)((digits \& 7u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_digits_send(sor1_r8(in->a[6]), (uint16_t)in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x0188A8u, call, "sor1_digits_send", 0u)
