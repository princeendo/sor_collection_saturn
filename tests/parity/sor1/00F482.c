/*
 * $00F482 sor1_near_state_7: the object A0; D7 below 0 when near.
 *
 * @sweep FFFF00 0 0 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFC010 01 --set8 FFC011 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD930 01 --set8 FFD931 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFC010 01 --set8 FFC011 00 --set8 FFD910 01 --set8 FFD911 3F --set8 FFD930 01 --set8 FFD931 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFC010 01 --set8 FFC011 00 --set8 FFD910 01 --set8 FFD911 40 --set8 FFD930 01 --set8 FFD931 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFC010 01 --set8 FFC011 00 --set8 FFD910 00 --set8 FFD911 C1 --set8 FFD930 01 --set8 FFD931 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFC010 01 --set8 FFC011 00 --set8 FFD910 00 --set8 FFD911 C0 --set8 FFD930 01 --set8 FFD931 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFC010 01 --set8 FFC011 00 --set8 FFD910 81 --set8 FFD911 00 --set8 FFD930 01 --set8 FFD931 01 --setreg A0 FFD900
 * @mutant s/>= 0x40u) return/> 0x40u) return/
 * @mutant s/>= 0x40u) return/>= 0x3Fu) return/
 * @mutant s/0x30u, 0x0700u/0x30u, 0x0701u/
 * @mutant s/? (uint16_t)-d : d/? d : d/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_near_state_7(in->a[0]) == ((ref->end.d[7] & 0x80000000u) != 0u);
}

SOR1_PARITY_ENTRY(0x00F482u, call, "sor1_near_state_7", 0u)
