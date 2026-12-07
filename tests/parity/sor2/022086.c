/*
 * $022086 sor2_ending_picture5: no inputs; its caller reads no register
 * it leaves. Work RAM and the port writes are compared. The sweeps set
 * stage 8 (the credits page it then draws, page 2: page 6 at $0221D8
 * is outside the slice) and stage 7.
 *
 * @from 137530
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFFC6A 00 --set8 FFFC6B 08 --set8 FF914E 00 --set8 FF914F 02
 * @sweep FFFC22 0 0 --set8 FFFC6A 00 --set8 FFFC6B 07
 * @mutant s/sor2_w16(TIME, 0x04B0u);/sor2_w16(TIME, 0x04B1u);/
 * @mutant s/sor2_r16(STAGE_NUMBER) == 8u/sor2_r16(STAGE_NUMBER) == 7u/
 * @mutant s/sor2_w8(LAST_PICTURE, 0xFFu);/sor2_w8(LAST_PICTURE, 0x01u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_picture5();
    return true;
}

SOR2_PARITY_ENTRY(0x022086u, call, "sor2_ending_picture5", 0u)
