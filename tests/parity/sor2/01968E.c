/*
 * $01968E sor2_kind30_grab: enemy kind $1E in A2 and the dispatcher's
 * D3.B, from its state table (the pass reads nothing it leaves); work
 * RAM and the port writes are compared. In 7 of the 292 captures the
 * sound driver reads the Z80 bus; those replay and are compared since
 * 2026-12-07 (nothing follows the hit test's sound here). A sweep moves its shadow X (+$20) at the
 * animation's end so a player comes exactly $1E away; another makes
 * both players grabbable but holding (+$49 bits 7 and 5).
 *
 * @every 1
 * @from 68700
 * @sweep 18 -2 2 --max 32
 * @sweep 18 -2 2 --set8 16 00 --set8 17 01 --max 32
 * @sweep FFFC22 0 0 --or8 1E 01 --max 64
 * @sweep FFFC22 0 0 --set8 4A 02 --max 16
 * @sweep 20 -40 40 --or8 1E 01 --max 16
 * @sweep FFFC22 0 0 --or8 1E 01 --or8 FFEF49 A0 --or8 FFF049 A0 --max 64
 * @sweep 0E 0 1 --set8 18 00 --set8 19 04 --set8 16 00 --set8 17 01 --max 32
 * @mutant s/if (frame == 3u)/if (frame == 2u)/
 * @mutant s/frame == 4u)/frame == 5u)/
 * @mutant s/vz + 0x8000u/vz + 0x4000u/
 * @mutant s/0x00040000u/0x00050000u/
 * @mutant s/0xFFFA0000u/0xFFFB0000u/
 * @mutant s/0xFFFFE000u);/0xFFFFD000u);/
 * @mutant s/t.dist <= GRAB_REACH/t.dist < GRAB_REACH/
 * @mutant s/(wait - 1u)/(wait - 2u)/
 * @mutant s/OBJ_MOVE_D0, 0x0Fu/OBJ_MOVE_D0, 0x0Eu/
 * @mutant s/\& 1u) ^ 1u)/\& 1u) ^ 0u)/
 * @mutant s/0x30u) == 0u/0x10u) == 0u/
 * @mutant s/OBJ_FACING) \& 1u) == 0u) f/OBJ_FACING) \& 1u) != 0u) f/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_grab(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01968Eu, call, "sor2_kind30_grab", 2u)
