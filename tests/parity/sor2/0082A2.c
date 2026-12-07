/*
 * $0082A2 sor2_end_initials_start: the player in A2. Its callers read no
 * register it leaves; work RAM and the port writes, in order, are
 * compared.
 *
 * @from 129300
 * @every 1
 * @sweep FFFC22 0 0 --set8 01 3C
 * @sweep FFFC22 0 0 --set8 01 34
 * @sweep FFFC22 0 0 --set8 96 99 --set8 97 99 --set8 98 99 --set8 01 02
 * @sweep FFFC22 0 0 --set8 96 00 --set8 97 00 --set8 98 00 --set8 01 02
 * @mutant s/if (state == STATE_INITIALS) return;//
 * @mutant s/STATE_IN_PLAY_LIMIT = 0x32u/STATE_IN_PLAY_LIMIT = 0x34u/
 * @mutant s/TEXT_AT = 0x00FA0000u/TEXT_AT = 0x00FC0000u/
 * @mutant s/TEXT_ROW2 = 0x00BA92u/TEXT_ROW2 = 0x00BA93u/
 * @sweep FFFC22 0 0 --set8 96 99 --set8 97 99 --set8 98 99 --set8 01 02 --set8 73 05 --set8 3B 05
 * @mutant s/sor2_w16(self + OBJ_72, 0u);//
 * @mutant s/sor2_w16(self + OBJ_3A, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_end_initials_start(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0082A2u, call, "sor2_end_initials_start", 2u)
