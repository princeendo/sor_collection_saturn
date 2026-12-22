/*
 * $004462 sor1_frame1_sound: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB851 00 --set8 FFB80A 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB851 00 --set8 FFB80A 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB851 00 --set8 FFB80A 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB851 01 --set8 FFB80A 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB851 01 --set8 FFB80A 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB851 01 --set8 FFB80A 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @mutant s/0x51u) != 0u \&\& /0x51u) != 0u || /
 * @mutant s/0x0Au) == 1u/0x0Au) != 0u/
 * @mutant s/0xA6u/0xA7u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_frame1_sound(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x004462u, call, "sor1_frame1_sound", 0u)
