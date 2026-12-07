/*
 * $0105DE sor2_duel_marks: no inputs; its callers read no register it leaves. The VDP port
 * writes are compared.
 *
 * @route duel
 * @every 1
 * @from 2000
 * @sweep FFFC22 0 0 --set8 FFEF56 00 --set8 FFEF57 01 --set8 FFF056 00 --set8 FFF057 02 --max 16
 * @sweep FFFC22 0 0 --set8 FFEF56 00 --set8 FFEF57 02 --set8 FFF056 00 --set8 FFF057 01 --max 16
 * @mutant s/if (p1 != 1u)/if (p1 != 2u)/
 * @mutant s/if (p2 != 1u)/if (p2 != 2u)/
 * @mutant s/0x519E0003u/0x519A0003u/
 * @mutant s/0x51C60003u/0x51C40003u/
 * @mutant s/if (p2 != 0u) {/if (p2 == 0u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_duel_marks();
    return true;
}

SOR2_PARITY_ENTRY(0x0105DEu, call, "sor2_duel_marks", 0u)
