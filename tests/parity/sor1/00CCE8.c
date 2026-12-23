/*
 * $00CCE8 sor1_words_rise: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 00 --set8 FFD901 F0 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 02 --setreg A0 FFFFD900
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/x30u) == 0u) {/x30u) != 0u) {/
 * @mutant s/00Eu, 1u);/00Eu, 2u);/
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/u) == 0u) {/u) == 1u) {/
 * @mutant s/        flags_on(object, 1u);/        flags_on(object, 2u);/
 * @mutant s/     sor1_w16(object + 0x54u, 4u);/     sor1_w16(object + 0x54u, 5u);/
 * @mutant s/        set_state(object, 1u);/        set_state(object, 2u);/
 * @mutant s/    sor1_w16(object + 0x54u, 4u);/    sor1_w16(object + 0x54u, 5u);/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/^        sor1_w16(object + 0x54u, 4u);$//
 * @mutant s/rd(0xFFE00Eu, 1/rd(0xFFE010u, 1/
 * @mutant s/ + 0x66u)) / + 0x68u)) /
 * @mutant s/ + 0x30u) =/ + 0x32u) =/
 * @mutant s/      sor1_w16(object + 0x54u, 4u);/      sor1_w16(object + 0x56u, 4u);/
 * @mutant s/ed(object + 0x54u)) return fa/ed(object + 0x56u)) return fa/
 * @mutant s/    sor1_w16(object + 0x54u, 4u);/    sor1_w16(object + 0x56u, 4u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_words_rise(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00CCE8u, call, "sor1_words_rise", 0u)
