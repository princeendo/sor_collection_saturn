/*
 * $007D7A sor1_object_7d7a: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA15 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 10 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA15 01 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 10 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA15 01 --set8 FFD918 01 --set8 FFD919 4F --set8 FFD924 00 --set8 FFD925 10 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA15 01 --set8 FFD918 01 --set8 FFD919 50 --set8 FFD924 00 --set8 FFD925 10 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFFA15 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 10 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFFA15 01 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 10 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFFA15 01 --set8 FFD918 01 --set8 FFD919 4F --set8 FFD924 00 --set8 FFD925 10 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFFA15 01 --set8 FFD918 01 --set8 FFD919 50 --set8 FFD924 00 --set8 FFD925 10 --set8 FFD926 00 --set8 FFD927 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD910 77 --set8 FFD911 77 --set8 FFD914 77 --set8 FFD915 77 --set8 FFD918 77 --set8 FFD919 77 --setreg A0 FFFFD900
 * @mutant / sor1_object_7d7a(/,/^}/s/case 0u: lift_start(object); break;/case 0u: lift_wait(object); break;/
 * @mutant / sor1_object_7d7a(/,/^}/s/case 1u: lift_wait(object); break;/case 1u: lift_go(object); break;/
 * @mutant / sor1_object_7d7a(/,/^}/s/case 2u: lift_go(object); break;/case 2u: lift_wait(object); break;/
 * @mutant s/bits_set(object, 8u)/bits_set(object, 9u)/
 * @mutant s/0x300u, 0u, 0xA0u/0x300u, 1u, 0xA0u/
 * @mutant s/0x06E822u/0x06E7EAu/
 * @mutant s/0x00085E00u/0x00085F00u/
 * @mutant s/0xC8u/0xCAu/
 * @mutant s/0xC9u/0xCAu/
 * @mutant s/STATE, 1u);$/STATE, 0u);/
 * @mutant s/0x18u, 0xA0u);/0x18u, 0xA1u);/
 * @mutant s/>= 0x160u/> 0x160u/
 * @mutant s/^    sor1_w16(object + 0x10u, x);$//
 * @mutant s/^    sor1_w16(object + 0x14u, z);$//
 * @mutant s/^    sor1_w16(object + 0x18u, y);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_7d7a(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007D7Au, call, "sor1_object_7d7a", 0u)
