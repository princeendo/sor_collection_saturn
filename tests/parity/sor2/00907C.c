/*
 * $00907C sor2_stage_title: no registers. A replay ends at the first
 * frame wait ($008D9A's), after the VDP write and the work RAM it sets
 * first.
 *
 * Not checked: everything after the first frame wait (the letters and
 * their glide); no capture starts there.
 *
 * @through-waits
 * @every 1
 * @mutant s/| 0x40u/| 0x20u/
 * @mutant s/sor2_vdp_ctrl(sor2_r16(VDP_REG_01));/sor2_vdp_ctrl((uint16_t)(sor2_r16(VDP_REG_01) + 1u));/
 * @mutant s/sor2_w8(TITLE_DONE, 0u);/sor2_w8(TITLE_DONE, 1u);/
 * @mutant s/sor2_w32(LETTER_TABLE, TITLE_TABLE);/sor2_w32(LETTER_TABLE, TITLE_TABLE + 6u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_stage_title();
    return true;
}

SOR2_PARITY_ENTRY(0x00907Cu, call, "sor2_stage_title", 0u)
