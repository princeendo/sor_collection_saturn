/*
 * $011876 sor1_boss_bar: the slot A4, the cells A1, the table A2, the type at A6 + 1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 00 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 07 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 08 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 11906 --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 0F --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 13 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 14 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 15 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 18 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 19 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 01 --set8 FFD933 00 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 FF --set8 FFD933 FF --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 80 --set8 FFD933 03 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 55 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @sweep FFFF00 0 0 --set8 FFF502 00 --set8 FFF503 00 --set8 FFF504 AA --set8 FFF505 AA --set8 FFF506 BB --set8 FFF507 BB --set8 FFD900 56 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD800 00 --set8 FFD801 56 --setreg A4 FFFFF502 --setreg A1 FFFFF51A --setreg A2 118DC --setreg A6 FFFFD800
 * @mutant s/boss != 0u \&\& sor1_r8(boss) == type/boss != 0u/
 * @mutant s/boss + 0x32u);/boss + 0x30u);/
 * @mutant s/\& 0x8000u) != 0u ? 0u/\& 0x8000u) != 0u ? 4u/
 * @mutant s/width << 2/width << 1/
 * @mutant s/width > 0x50u/width > 0x54u/
 * @mutant s/width > 0x50u/width >= 0x50u/
 * @mutant s/width > 0x60u/width > 0x64u/
 * @mutant s/width > 0x60u/width >= 0x60u/
 * @mutant s/0x86FB86FBu : 0x86FA86FAu/0x86FB86FBu : 0x86FB86FBu/
 * @mutant s/sor1_fill16(cells + 4u, two)/sor1_fill12(cells + 4u, two)/
 * @mutant s/(10u - width/(9u - width/
 * @mutant s/i < 20u; i += 2u) sor1_w16(cells/i < 18u; i += 2u) sor1_w16(cells/
 * @mutant s/slot + 2u, sor1_be32/slot + 4u, sor1_be32/
 * @mutant s/0x011930u + width % 8u/0x011930u + width % 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_bar(in->a[4], in->a[1], in->a[2], sor1_data(in->a[6] + 1u, 1u)[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x011876u, call, "sor1_boss_bar", 0u)
