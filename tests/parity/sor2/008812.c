/*
 * $008812 sor2_screen_fade_out: the caller's D6, D7 and A6, kept in work RAM.
 * A replay ends at the first frame wait.
 *
 * Not checked: everything after the first frame wait (the levels, the
 * palettes, the duel and area tables); no capture starts there.
 *
 * @every 1
 * @mutant s/sor2_w8(FADING, 0xFFu);/sor2_w8(FADING, 0x7Fu);/
 * @mutant s/sor2_w16(FADE_LEVEL, 0u);/sor2_w16(FADE_LEVEL, 1u);/
 * @mutant s/sor2_w16(FADE_SAVE_D6, d6);/sor2_w16(FADE_SAVE_D6, d7);/
 * @mutant s/sor2_w16(FADE_SAVE_D7, d7);/sor2_w16(FADE_SAVE_D7, d6);/
 * @mutant s/sor2_w32(FADE_SAVE_A6, a6);/sor2_w32(FADE_SAVE_A6, a6 + 2u);/
 * @mutant s/sor2_w16(FADE_WAIT, 4u);/sor2_w16(FADE_WAIT, 3u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)sor2_screen_fade_out((uint16_t)in->d[6], (uint16_t)in->d[7], in->a[6], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x008812u, call, "sor2_screen_fade_out", 0u)
