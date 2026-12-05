/*
 * $023864 sor2_story_fade_in_step: no register inputs; its caller
 * ($023564) reads no register. Work RAM is compared.
 *
 * @every 18
 * @sweep FF9104 1 64 --step 7 --set8 FF910A 00 --set8 FF910B 00 --set8 FF911A 00 --set8 FF911B 00 --set8 FF911C A5 --set8 FF911D E2 --set8 FF911E 00 --set8 FF911F 0E
 * @sweep FF912C 0 3 --set8 FF912C 00 --set8 FF912D 00 --set8 FF9104 00 --set8 FF9105 20 --set8 FF910A 00 --set8 FF910B 03 --set8 FF911A 00 --set8 FF911B 00 --set8 FF911C A5 --set8 FF911D E2 --set8 FF911E 00 --set8 FF911F 0E
 * @sweep FF9104 1 64 --step 7 --set8 FF910A 00 --set8 FF910B 01 --set8 FF911A 00 --set8 FF911B 00 --set8 FF911C A5 --set8 FF911D E2 --set8 FF911E 00 --set8 FF911F 0E
 * @mutant s/if (level == 0u) {/if (level == 1u) {/
 * @mutant s/sor2_div_fixed(frames, FADE_LEVELS)/sor2_div_fixed(frames, 7u)/
 * @mutant s/if ((int16_t)left > 0) return;/if ((int16_t)left >= 0) return;/
 * @mutant s/sor2_w16(FADE_IN_LEVEL, (uint16_t)(level + 1u));//
 * @mutant s/sor2_story_fade(FADE_PALETTE, level);/sor2_story_fade(FADE_PALETTE, (uint16_t)(level + 1u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_fade_in_step();
    return true;
}

SOR2_PARITY_ENTRY(0x023864u, call, "sor2_story_fade_in_step", 0u)
