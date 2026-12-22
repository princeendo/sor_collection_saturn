/*
 * $0129DE sor1_wait_state_a: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD95B 11 --set8 FFD930 05 --set8 FFD931 05 --set8 FFFB22 00 --set8 FFFB23 03 --set8 FFFB28 D9 --set8 FFFB29 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD95B 11 --set8 FFD930 05 --set8 FFD931 05 --set8 FFFB22 00 --set8 FFFB23 03 --set8 FFFB28 D9 --set8 FFFB29 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 01 --set8 FFD955 01 --set8 FFD95B 11 --set8 FFD930 05 --set8 FFD931 05 --set8 FFFB22 00 --set8 FFFB23 03 --set8 FFFB28 D9 --set8 FFFB29 00 --setreg A0 FFFFD900
 * @mutant s/left != 0u) return/(left \& 0xFFu) != 0u) return/
 * @mutant s/sor1_list_leave(object);/(void)0;/
 * @mutant s/0x5Bu, 0u/0x5Bu, 1u/
 * @mutant s/0x30u, 0x0Au/0x30u, 0x0Bu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_wait_state_a(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0129DEu, call, "sor1_wait_state_a", 0u)
