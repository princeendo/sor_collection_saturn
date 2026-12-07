/*
 * $023ABE sor2_attract_scroll_step: no register in; its callers ($023D76,
 * $023DBA) read no register it leaves. The version register read is a
 * device read; both runs get the same synthetic answers.
 *
 * @route continue-gameover
 * @from 23200
 * @every 1
 * @device-reads
 * @sweep FF9000 -8 8 --set8 FF9000 00 --set8 FF9001 07 --max 16
 * @sweep FF9016 -2 2 --set8 FF9000 00 --set8 FF9001 07 --set8 FF9016 00 --set8 FF9017 1F --max 16
 * @sweep FF9022 1 1 --max 16
 * @mutant s/STEP_EXPORT = 0x3D00u/STEP_EXPORT = 0x3E00u/
 * @mutant s/STEP_JAPAN = 0x4000u/STEP_JAPAN = 0x4100u/
 * @mutant s/< 8) return;/< 9) return;/
 * @mutant s/< 0x20) return;/< 0x21) return;/
 * @mutant s/sor2_w16(SAVED_B, sor2_r16(WORD_9022));//
 * @mutant s/sor2_w32(POS_900C, sor2_r32(POS_900C) + step);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_attract_scroll_step();
    return true;
}

SOR2_PARITY_ENTRY(0x023ABEu, call, "sor2_attract_scroll_step", 0u)
