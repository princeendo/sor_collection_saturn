/*
 * $006D40 sor1_drop: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD947 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD947 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD947 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD947 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFD947 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFD947 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 50 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD930 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD930 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 00 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD930 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD910 01 --set8 FFD911 23 --set8 FFD918 00 --set8 FFD919 99 --set8 FFD960 00 --set8 FFD961 50 --setreg A0 FFFFD900
 * @mutant / sor1_drop(/,/^}/s/case 0u: hanging_start(object); break;/case 0u: hanging_wait(object); break;/
 * @mutant / sor1_drop(/,/^}/s/case 1u: hanging_wait(object); break;/case 1u: hanging_drop(object); break;/
 * @mutant / sor1_drop(/,/^}/s/case 2u: hanging_wait(object); break;/case 2u: hanging_drop(object); break;/
 * @mutant / sor1_drop(/,/^}/s/case 3u: hanging_drop(object); break;/case 3u: hanging_fall(object); break;/
 * @mutant / sor1_drop(/,/^}/s/case 4u: hanging_fall(object); break;/case 4u: hanging_wait(object); break;/
 * @mutant / sor1_drop(/,/^}/s/case 5u: hanging_wait(object); break;/case 5u: hanging_again(object); break;/
 * @mutant / sor1_drop(/,/^}/s/case 6u: hanging_again(object); break;/case 6u: hanging_wait(object); break;/
 * @mutant s/0x18u, 0x50u/0x18u, 0x51u/
 * @mutant s/0x60u, 0x50u/0x60u, 0x51u/
 * @mutant s/0x47u, 0x14u/0x47u, 0x15u/
 * @mutant s/shown(object, 0x06D2A6u)/shown(object, 0x06D2E6u)/
 * @mutant s/0x47u, 4u/0x47u, 5u/
 * @mutant s/(object + 0x0Au) + 1u/(object + 0x0Au) + 2u/
 * @mutant s/0x24u, 3u/0x24u, 4u/
 * @mutant s/0x5800u/0x5000u/
 * @mutant s/0x47u, 1u);/0x47u, 2u);/
 * @mutant s/sor1_w8(object, 0x14u)/sor1_w8(object, 0x15u)/
 * @mutant s/0x0006D2A6u);$/0x0006D2E6u);/
 * @mutant s/, y = sor1_r16(object + 0x60u)/, y = sor1_r16(object + 0x18u)/
 * @mutant s/^    bits_set(object, 0x40u);$/    ;/
 * @mutant s/^    sor1_container_end(object);$/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_drop(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006D40u, call, "sor1_drop", 0u)
