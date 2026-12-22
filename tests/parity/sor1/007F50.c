/*
 * $007F50 sor1_ports_start: no argument, no result.
 *
 * @mutant s/0xA10009u, 0x40u/0xA10009u, 0x00u/
 * @mutant s/0xA1000Bu, 0x40u/0xA1000Bu, 0x00u/
 * @mutant s/0xA1000Du, 0x40u/0xA1000Du, 0x00u/
 * @mutant s/0xC0u, 1u/0x40u, 1u/
 * @mutant s/    sor1_vdp_registers();/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ports_start();
    return true;
}

SOR1_PARITY_ENTRY(0x007F50u, call, "sor1_ports_start", 0u)
