/*
 * $01F49C sor2_kind30_defeated: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01E674 state $08), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @from 128600
 * @every 1
 * @sweep FFFC22 0 0 --or8 1E 01 --max 32
 * @mutant s/sor2_w8(SHAKE, 0x0Fu);/sor2_w8(SHAKE, 0x0Eu);/
 * @mutant s/FALL_SOUND = 0x0426u/FALL_SOUND = 0x0427u/
 * @mutant s/OBJ_FRAME) == 3u/OBJ_FRAME) == 2u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0u);//
 * @mutant s/sor2_w16(part + OBJ_STATE, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_defeated(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F49Cu, call, "sor2_kind30_defeated", 2u)
