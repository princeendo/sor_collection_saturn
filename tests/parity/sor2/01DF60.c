/*
 * $01DF60 sor2_kind44_throw: enemy kind $2C in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @route 2p-ms-air
 * @every 1
 * @from 110800
 * @sweep FFFC22 0 0 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 09 --max 32
 * @sweep 0E 0 1 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 09 --max 32
 * @sweep FFFC22 0 0 --or8 1E 01 --max 32
 * @sweep FFFC22 0 0 --or8 0A 60 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 09 --max 32
 * @mutant s/OBJ_FRAME) == 9u/OBJ_FRAME) == 8u/
 * @mutant s/0x9FFFu/0xBFFFu/
 * @mutant s/0xFFEB0000u/0xFFEC0000u/
 * @mutant s/0xFFF00000u/0xFFE00000u/
 * @mutant s/OBJ_TIMER_52, 0x3Cu/OBJ_TIMER_52, 0x3Du/
 * @mutant s/OBJ_ATTACK_Z, 0x14u/OBJ_ATTACK_Z, 0x15u/
 * @mutant s/sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_X) + dx);//
 * @mutant s/OBJ_FRAME_END, 0x1Cu/OBJ_FRAME_END, 0x1Du/
 * @mutant s/OBJ_FACING) \& 1u) != 0u/OBJ_FACING) \& 1u) == 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind44_throw(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01DF60u, call, "sor2_kind44_throw", 2u)
