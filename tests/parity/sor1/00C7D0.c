/*
 * $00C7D0 sor1_title_75: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 F5 --set8 FFD958 01 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 57 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 58 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 59 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 FF --set8 FFD911 F0 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @mutant s/    if (state == 0u) {/    if (state != 0u) {/
 * @mutant s/    } else if (state == 1u) {/    } else if (state != 1u) {/
 * @mutant s/x58u) == 0u) r/x58u) != 0u) r/
 * @mutant s/x10u) > 0x58,/x10u) >= 0x58,/
 * @mutant s/    if (state == 0u) {/    if (state == 1u) {/
 * @mutant s/ject, 0u, 0x18/ject, 1u, 0x18/
 * @mutant s/x18u, 6u, 0x04/x18u, 7u, 0x04/
 * @mutant s/4E6u, 0u);/4E6u, 1u);/
 * @mutant s/        slide_start(object, 0x000A0000u, 0xFFFFD000u, 0x58u);/        slide_start(object, 0x000A0000u, 0xFFFFD001u, 0x58u);/
 * @mutant s/        slide_start(object, 0x000A0000u, 0xFFFFD000u, 0x58u);/        slide_start(object, 0x000A0000u, 0xFFFFD000u, 0x59u);/
 * @mutant s/== 0u) r/== 1u) r/
 * @mutant s/        set_state(object, 2u);/        set_state(object, 3u);/
 * @mutant s/t, 0x03A300u, a/t, 0x3A301u, a/
 * @mutant s/ > 0x58, 0/ > 0x59, 0/
 * @mutant s/Cu) + sor/Cu) - sor/
 * @mutant s/^    sor1_w32(object + 0x5Eu, gain);$//
 * @mutant s/^    sor1_w32(object + 0x1Cu, sor1_r32(object + 0x1Cu) + sor1_r32(object + 0x5Eu));$//
 * @mutant s/^    sor1_w16(object + 0x18u, y);$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ + 0x5Eu, g/ + 0x60u, g/
 * @mutant s/    sor1_w16(object + 0x10u, x);/    sor1_w16(object + 0x12u, x);/
 * @mutant s/      sor1_w16(object + 0x10u, x);/      sor1_w16(object + 0x12u, x);/
 * @mutant s/ + 0x1Cu) +/ + 0x1Eu) +/
 * @mutant s/ + 0x18u, y/ + 0x1Au, y/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_75(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C7D0u, call, "sor1_title_75", 0u)
