/*
 * $00C756 sor1_title_6f: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 F5 --set8 FFD958 01 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 CF --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 D0 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 D1 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 FF --set8 FFD911 F0 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @mutant s/    if (state == 0u) {/    if (state != 0u) {/
 * @mutant s/    } else if (state == 1u) {/    } else if (state != 1u) {/
 * @mutant s/x10u) > 0xD0,/x10u) >= 0xD0,/
 * @mutant s/x58u) == 0u) r/x58u) != 0u) r/
 * @mutant s/    if (state == 0u) {/    if (state == 1u) {/
 * @mutant s/ject, 0u, 0x90/ject, 1u, 0x90/
 * @mutant s/x90u, 2u, 0x62/x90u, 3u, 0x62/
 * @mutant s/22Fu, 1u);/22Fu, 2u);/
 * @mutant s/000u, 0xFFFFD000u, 0xF8/000u, 0xFFFFD001u, 0xF8/
 * @mutant s/    } else if (state == 1u) {/    } else if (state == 2u) {/
 * @mutant s/0, 0xD0u);/0, 0xD1u);/
 * @mutant s/== 0u) r/== 1u) r/
 * @mutant s/        set_state(object, 2u);/        set_state(object, 3u);/
 * @mutant s/t, 0x03A300u, a/t, 0x3A301u, a/
 * @mutant s/^    sor1_w32(object + 0x1Cu, speed);$//
 * @mutant s/^        sor1_w16(object + 0x10u, x);$//
 * @mutant s/^    sor1_w16(object + 0x18u, y);$//
 * @mutant s/^    sor1_w8(object + 0x0Au, frame);$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ect + 0x1Cu, spee/ect + 0x1Eu, spee/
 * @mutant s/object + 0x58u) == 0u) /object + 0x5Au) == 0u) /
 * @mutant s/      sor1_w16(object + 0x10u, x);/      sor1_w16(object + 0x12u, x);/
 * @mutant s/ + 0x1Cu) +/ + 0x1Eu) +/
 * @mutant s/ + 0x18u, y/ + 0x1Au, y/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_6f(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C756u, call, "sor1_title_6f", 0u)
