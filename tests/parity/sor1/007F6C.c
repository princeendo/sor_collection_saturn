/*
 * $007F6C sor1_vdp_registers: no arguments; no caller reads a result.
 *
 * @sweep FFFF44 0 0 --set8 FFFF44 E0
 * @sweep FFFF44 0 0 --set8 FFFF44 BF
 * @mutant s/reg < 19u; reg++/reg < 18u; reg++/
 * @mutant s/(reg << 8) + values/(reg << 8) + 1u + values/
 * @mutant s/\& 0x40u) != 0u ? 4u/\& 0x80u) != 0u ? 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor1_vdp_registers();
    return true;
}

SOR1_PARITY_ENTRY(0x007F6Cu, call, "sor1_vdp_registers", 0u)
