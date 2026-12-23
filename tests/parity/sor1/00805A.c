/*
 * $00805A sor1_palettes_clear: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFE000 11 --set8 FFE1FF 22 --set8 FFE200 33 --set8 FFF400 11 --set8 FFF4FF 22 --set8 FFF500 33 --set8 FFDA00 44 --setreg A0 FFFFD900
 * @mutant s/at < 0xFFF500u/at < 0xFFF480u/
 * @mutant s/at < 0xFFF500u/at < 0xFFF580u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_palettes_clear();
    return true;
}

SOR1_PARITY_ENTRY(0x00805Au, call, "sor1_palettes_clear", 0u)
