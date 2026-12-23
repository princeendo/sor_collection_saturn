/*
 * $0077B6 sor1_wall: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFFF18 01 --set8 FFB7FF 11 --set8 FFA000 11 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFFF18 02 --set8 FFB7FF 11 --set8 FFA000 11 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFFF18 03 --set8 FFB7FF 11 --set8 FFA000 11 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFF18 01 --set8 FFB7FF 11 --set8 FFA000 11 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFF18 02 --set8 FFB7FF 11 --set8 FFA000 11 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFF18 03 --set8 FFB7FF 11 --set8 FFA000 11 --setreg A0 FFFFD900
 * @mutant / sor1_wall(/,/^}/s/case 0u: wall_start(object); break;/case 0u: wall_break(object); break;/
 * @mutant / sor1_wall(/,/^}/s/case 1u: wall_break(object); break;/case 1u: wall_start(object); break;/
 * @mutant s/i < 48u/i < 47u/
 * @mutant s/0x0077B4u/0x0077B6u/
 * @mutant s/players \* 14u/players * 0u + 14u/
 * @mutant s/sor1_be32(from + 4)/sor1_be32(from)/
 * @mutant s/sor1_be16(from + 10)/0u/
 * @mutant s/i <= sor1_be16(from + 8)/i < sor1_be16(from + 8)/
 * @mutant s/players == 3u ? 3u/players == 2u ? 3u/
 * @mutant s/to += row + 4u/to += row + 8u/
 * @mutant s/0xB7u : 0x4Bu/0x4Bu : 0xB7u/
 * @mutant s/0xFFFA18u, 1u/0xFFFA18u, 2u/
 * @mutant s/0xC2u/0xC3u/
 * @mutant s/^    wall_break(object);/    ;/
 * @mutant s/^    sor1_container_end(object);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_wall(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0077B6u, call, "sor1_wall", 0u)
