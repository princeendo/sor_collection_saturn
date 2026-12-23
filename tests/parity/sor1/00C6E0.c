/*
 * $00C6E0 sor1_title_6e: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 F5 --set8 FFD958 01 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 77 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 78 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 79 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 FF --set8 FFD911 F0 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @mutant s/    if (state == 0u) {/    if (state != 0u) {/
 * @mutant s/    } else if (state == 1u) {/    } else if (state != 1u) {/
 * @mutant s/x10u) < 0x78,/x10u) <= 0x78,/
 * @mutant s/x58u) == 0u) r/x58u) != 0u) r/
 * @mutant s/    if (state == 0u) {/    if (state == 1u) {/
 * @mutant s/t, 0x140u, 0/t, 0x141u, 0/
 * @mutant s/x90u, 2u, 0x42/x90u, 3u, 0x42/
 * @mutant s/0x422Fu, 0u);/0x422Fu, 1u);/
 * @mutant s/u, 0x2800u, 0/u, 0x2801u, 0/
 * @mutant s/800u, 0xA0u);/800u, 0xA1u);/
 * @mutant s/ < 0x78, 0/ < 0x79, 0/
 * @mutant s/== 0u) r/== 1u) r/
 * @mutant s/        set_state(object, 2u);/        set_state(object, 3u);/
 * @mutant s/t, 0x0Au);/t, 0xBu);/
 * @mutant s/Cu) + sor/Cu) - sor/
 * @mutant s/^    sor1_w32(object + 0x5Eu, gain);$//
 * @mutant s/^    sor1_w32(object + 0x1Cu, sor1_r32(object + 0x1Cu) + sor1_r32(object + 0x5Eu));$//
 * @mutant s/^    sor1_w16(object + 0x18u, y);$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ect + 0x1Cu, spee/ect + 0x1Eu, spee/
 * @mutant s/object + 0x58u) == 0u) /object + 0x5Au) == 0u) /
 * @mutant s/    sor1_w16(object + 0x10u, x);/    sor1_w16(object + 0x12u, x);/
 * @mutant s/ect + 0x1Cu, sor1/ect + 0x1Eu, sor1/
 * @mutant s/ + 0x5Eu));/ + 0x60u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_6e(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C6E0u, call, "sor1_title_6e", 0u)
