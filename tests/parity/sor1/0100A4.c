/*
 * $0100A4 sor1_move_street: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 10 --set8 FFD912 F0 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD916 C0 --set8 FFD917 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 20 --set8 FFD91F 00 --set8 FFD920 FF --set8 FFD921 FF --set8 FFD922 80 --set8 FFD923 00 --setreg A0 FFD900
 * @mutant s/object + 0x1Cu)/object + 0x24u)/
 * @mutant s/object + 0x20u)/object + 0x24u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_move_street(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0100A4u, call, "sor1_move_street", 0u)
