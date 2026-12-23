/*
 * $00C97A sor1_title_7a: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 01 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD918 00 --set8 FFD919 C7 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD918 00 --set8 FFD919 C8 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD918 00 --set8 FFD919 C9 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD918 FF --set8 FFD919 F0 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 11 --set8 FFD961 11 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --set8 FFD924 00 --set8 FFD925 02 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x30u) != 0u) {/
 * @mutant s/+ 0x58u) == 0u ? 0xF/+ 0x58u) != 0u ? 0xF/
 * @mutant s/x18u) > 0xC8)/x18u) >= 0xC8)/
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x30u) == 1u) {/
 * @mutant s/t, 0xA0u, s/t, 0xA1u, s/
 * @mutant s/u) == 0u ? 0xF/u) == 1u ? 0xF/
 * @mutant s/ ? 0xF0u : / ? 0xF1u : /
 * @mutant s/ : 0xC8u, 4/ : 0xC9u, 4/
 * @mutant s/xC8u, 4u, 0xC0/xC8u, 5u, 0xC0/
 * @mutant s/u, 0xC031u, 1/u, 0xC032u, 1/
 * @mutant s/031u, 1u);/031u, 2u);/
 * @mutant s/u, 0xFFFEu);/u, 0xFFFFu);/
 * @mutant s/8u) > 0xC8) {/8u) > 0xC9) {/
 * @mutant s/x18u, 0xC8u);/x18u, 0xC9u);/
 * @mutant s/^        sor1_w16(object + 0x24u, 0xFFFEu);$//
 * @mutant s/^        sor1_w16(object + 0x18u, 0xC8u);$//
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x32u) == 0u) {/
 * @mutant s/r1_r8(object + 0x58u) == 0u ? 0xF0u/r1_r8(object + 0x5Au) == 0u ? 0xF0u/
 * @mutant s/ + 0x24u, 0/ + 0x26u, 0/
 * @mutant s/ + 0x18u) >/ + 0x1Au) >/
 * @mutant s/ + 0x18u, 0/ + 0x1Au, 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_7a(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C97Au, call, "sor1_title_7a", 0u)
