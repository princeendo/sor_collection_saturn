/*
 * $010A4E sor2_reset_objects: no input. Its caller reads none of the
 * registers it leaves; work RAM is compared.
 *
 * @every 1
 * @sweep FFEF00 0 0 --or8 FFEF32 03 --or8 FFF532 03
 * @mutant s/sor2_w8(obj + 0x32u, 0x80u);/sor2_w8(obj + 0x32u, 0x81u);/
 * @mutant s/\& 0xFEu)/\& 0xFDu)/
 * @mutant s/i < EFFECT_COUNT; i++, obj += EFFECT_STRIDE) {$/i < 12u; i++, obj += EFFECT_STRIDE) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_reset_objects();
    return true;
}

SOR2_PARITY_ENTRY(0x010A4Eu, call, "sor2_reset_objects", 0u)
