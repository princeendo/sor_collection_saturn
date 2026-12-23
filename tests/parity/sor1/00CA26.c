/*
 * $00CA26 sor1_title_7c: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 01 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 C7 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 C8 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 00 --set8 FFD911 C9 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 FF --set8 FFD911 F0 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x30u) != 0u) {/
 * @mutant s/+ 0x58u) == 0u ? 0x1/+ 0x58u) != 0u ? 0x1/
 * @mutant s/x10u) > 0xC8)/x10u) >= 0xC8)/
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x30u) == 1u) {/
 * @mutant s/u) == 0u ? 0x1/u) == 1u ? 0x1/
 * @mutant s/ ? 0x140u : / ? 0x141u : /
 * @mutant s/ : 0xC8u, 0/ : 0xC9u, 0/
 * @mutant s/xC8u, 0xD8u, 4u, /xC8u, 0xD9u, 4u, /
 * @mutant s/C8u, 0xD8u, 4u, 0xC031u, 3/C8u, 0xD8u, 5u, 0xC031u, 3/
 * @mutant s/u, 0xC031u, 3/u, 0xC032u, 3/
 * @mutant s/031u, 3u);/031u, 4u);/
 * @mutant s/u, 0xFFFCu);/u, 0xFFFDu);/
 * @mutant s/0u) > 0xC8) {/0u) > 0xC9) {/
 * @mutant s/x10u, 0xC8u);/x10u, 0xC9u);/
 * @mutant s/^        sor1_w16(object + 0x1Cu, 0xFFFCu);$//
 * @mutant s/^        sor1_w16(object + 0x10u, 0xC8u);$//
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x32u) == 0u) {/
 * @mutant s/r1_r8(object + 0x58u) == 0u ? 0x140/r1_r8(object + 0x5Au) == 0u ? 0x140/
 * @mutant s/ + 0x1Cu, 0/ + 0x1Eu, 0/
 * @mutant s/object + 0x10u) > 0xC8)/object + 0x12u) > 0xC8)/
 * @mutant s/ect + 0x10u, 0xC8/ect + 0x12u, 0xC8/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_7c(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00CA26u, call, "sor1_title_7c", 0u)
