/*
 * $01E864 sor2_kind30_setup: kind $30 in A2 and the item object its
 * caller took in A3, from $01E762, which reads no register it leaves;
 * work RAM is compared. The route calls it once; the sweep gives every
 * item object's shadow Y (+$24) a nonzero byte first, so that clearing
 * the part's is seen.
 *
 * @every 1
 * @from 123700
 * @sweep FFFC22 0 0 --set8 FFF725 12 --set8 FFF7A5 12 --set8 FFF825 12 --set8 FFF8A5 12 --set8 FFF925 12 --set8 FFF9A5 12
 * @mutant s/uint8_t link = 3u;/uint8_t link = 2u;/
 * @mutant s/i < 12u/i < 11u/
 * @mutant s/OBJ_LINK, 0xFFu/OBJ_LINK, 0xFEu/
 * @mutant s/OBJ_STATE, 0x2Au/OBJ_STATE, 0x2Cu/
 * @mutant s/sor2_w32(part + OBJ_SHADOW_Y, 0u);//
 * @mutant s/sor2_w16(self + OBJ_TAG_COPY, sor2_r16(self + OBJ_TAG));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_setup(in->a[2], in->a[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E864u, call, "sor2_kind30_setup", 2u)
