/*
 * $0238B0 sor2_story_fade_out_step: no register inputs; its caller
 * ($023564) reads no register. Work RAM is compared.
 *
 * @every 18
 * @sweep FF9106 1 64 --step 7 --set8 FF9108 00 --set8 FF9109 07 --set8 FF911A 00 --set8 FF911B 00 --set8 FF911C A5 --set8 FF911D E2 --set8 FF911E 00 --set8 FF911F 0E
 * @sweep FF9124 0 3 --set8 FF9124 00 --set8 FF9125 00 --set8 FF9106 00 --set8 FF9107 20 --set8 FF9108 00 --set8 FF9109 04 --set8 FF911A 00 --set8 FF911B 00 --set8 FF911C A5 --set8 FF911D E2 --set8 FF911E 00 --set8 FF911F 0E
 * @sweep FF9106 1 64 --step 7 --set8 FF9108 00 --set8 FF9109 06 --set8 FF911A 00 --set8 FF911B 00 --set8 FF911C A5 --set8 FF911D E2 --set8 FF911E 00 --set8 FF911F 0E
 * @mutant s/if (level == FADE_TOP) {/if (level == 6u) {/
 * @mutant s/sor2_w32(FADE_OUT_LEFT, step);/sor2_w32(FADE_OUT_LEFT, step + 1u);/
 * @mutant s/if ((int16_t)left > 0) return;/if (left > 0u) return;/
 * @mutant s/sor2_w16(FADE_OUT_LEVEL, (uint16_t)(level - 1u));//
 * @mutant s/sor2_r32(FADE_OUT_LEFT) + sor2_r32(FADE_OUT_STEP)/sor2_r32(FADE_OUT_STEP)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_fade_out_step();
    return true;
}

SOR2_PARITY_ENTRY(0x0238B0u, call, "sor2_story_fade_out_step", 0u)
