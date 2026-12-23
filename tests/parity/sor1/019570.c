/*
 * $019570 sor1_part_next: the plane A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA0D 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFE002 01 --set8 FFE003 23 --set8 FFE004 45 --set8 FFE005 67 --set8 FFFA71 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFFA0D FE --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFE002 01 --set8 FFE003 23 --set8 FFE004 45 --set8 FFE005 67 --set8 FFFA71 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFFA0D 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF04 00 --set8 FFFF05 00 --set8 FFE002 01 --set8 FFE003 23 --set8 FFE004 45 --set8 FFE005 67 --set8 FFFA71 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFFA0D 01 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFFF04 00 --set8 FFFF05 01 --set8 FFE002 01 --set8 FFE003 23 --set8 FFE004 45 --set8 FFE005 67 --set8 FFFA71 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFFA0D FF --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF04 00 --set8 FFFF05 01 --set8 FFE002 01 --set8 FFE003 23 --set8 FFE004 45 --set8 FFE005 67 --set8 FFFA71 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFFA0D 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF04 00 --set8 FFFF05 05 --set8 FFE002 01 --set8 FFE003 23 --set8 FFE004 45 --set8 FFE005 67 --set8 FFFA71 00 --setreg A1 FFFFE000
 * @sweep FFFF00 0 0 --set8 FFFA0D 01 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF04 00 --set8 FFFF05 07 --set8 FFE002 01 --set8 FFE003 23 --set8 FFE004 45 --set8 FFE005 67 --set8 FFFA71 00 --setreg A1 FFFFE000
 * @mutant s/plane + (stage == 7u ? 0x1Eu : 0x1Au), behind/plane + 0x1Au, behind/
 * @mutant s/behind = plane + (stage == 7u ? 0x1Au : 0x1Eu)/behind = plane + 0x1Eu/
 * @mutant /^void sor1_part_next(/,/^}/s/flags \& 0xFEu/flags/
 * @mutant /^void sor1_part_next(/,/^}/s/(flags \& 1u) != 0u/(flags \& 3u) != 0u/
 * @mutant /^void sor1_part_next(/,/^}/s/0xFFFF04u) + 1u/0xFFFF04u) + 2u/
 * @mutant s/0x0195E6u : 0x0195D8u/0x0195E8u : 0x0195D8u/
 * @mutant s/0x0195E6u : 0x0195D8u/0x0195E6u : 0x0195DAu/
 * @mutant s/sor1_w16(ahead, end);//
 * @mutant s/0xFFFA71u, 1u/0xFFFA71u, 2u/
 * @mutant s/0xFFFB0Cu, 0x40u/0xFFFB0Cu, 0x41u/
 * @mutant s/stage == 2u) sor1_sea/stage == 3u) sor1_sea/
 * @mutant s/sor1_w16(0xFFFF04u, part);/(void)part;/
 * @mutant s/^            sor1_make_48();$//
 * @mutant s/^            sor1_time_start();$//
 * @mutant s/sor1_w32(behind, sor1_r32(plane + 2u))/sor1_w32(behind, sor1_r32(plane + 6u))/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_part_next(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x019570u, call, "sor1_part_next", 0u)
