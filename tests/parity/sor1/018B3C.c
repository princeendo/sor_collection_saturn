/*
 * $018B3C sor1_plane_edges: the plane A1, its block map A2, the queues A3 (rows) and A4 (columns). No result.
 *
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 00 --set8 52 01 --set8 53 00 --set8 54 00 --set8 55 00 --set8 56 00 --set8 57 00 --set8 B2 00 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 10 --set8 52 01 --set8 53 00 --set8 54 00 --set8 55 40 --set8 56 00 --set8 57 40 --set8 B2 00 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 0F --set8 52 01 --set8 53 00 --set8 54 00 --set8 55 40 --set8 56 00 --set8 57 40 --set8 B2 00 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 00 --set8 52 01 --set8 53 10 --set8 54 00 --set8 55 40 --set8 56 00 --set8 57 40 --set8 B2 00 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 50 00 --set8 51 FF --set8 52 01 --set8 53 00 --set8 54 00 --set8 55 50 --set8 56 00 --set8 57 50 --set8 B2 00 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 00 --set8 52 01 --set8 53 00 --set8 54 00 --set8 55 50 --set8 56 00 --set8 57 40 --set8 B2 00 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 00 --set8 52 01 --set8 53 00 --set8 54 00 --set8 55 40 --set8 56 00 --set8 57 50 --set8 B2 00 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 10 --set8 52 01 --set8 53 00 --set8 54 00 --set8 55 50 --set8 56 00 --set8 57 40 --set8 B2 00 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 00 --set8 52 01 --set8 53 10 --set8 54 00 --set8 55 40 --set8 56 00 --set8 57 50 --set8 B2 00 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 10 --set8 52 01 --set8 53 00 --set8 54 00 --set8 55 50 --set8 56 00 --set8 57 40 --set8 B2 00 --set8 B3 01
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 10 --set8 52 01 --set8 53 00 --set8 54 00 --set8 55 50 --set8 56 00 --set8 57 40 --set8 B2 01 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 50 01 --set8 51 00 --set8 52 01 --set8 53 10 --set8 54 00 --set8 55 50 --set8 56 00 --set8 57 40 --set8 B2 01 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 44 00 --set8 45 01 --set8 50 01 --set8 51 00 --set8 52 01 --set8 53 00 --set8 54 00 --set8 55 50 --set8 56 00 --set8 57 40 --set8 58 00 --set8 59 0F --set8 5A 00 --set8 5B 10 --set8 5C 00 --set8 5D 20 --set8 5E 01 --set8 5F 00 --set8 62 01 --set8 63 10 --set8 64 01 --set8 65 00 --set8 66 00 --set8 67 50 --set8 68 00 --set8 69 40 --set8 B2 00 --set8 B3 00
 * @sweep FFFF00 0 0 --set8 FFE032 00 --set8 FFE033 FF --set8 FFE034 40 --set8 FFE035 00 --set8 FFE02E 00 --set8 FFE02F 20 --set8 FFE042 00 --set8 FFE043 00 --set8 FFE044 00 --set8 FFE045 00 --set8 FFE046 00 --set8 FFE047 0F --set8 FFE048 00 --set8 FFE049 00 --set8 FFE04A 00 --set8 FFE04B 1F --set8 FFE050 01 --set8 FFE051 A0 --set8 FFE052 01 --set8 FFE053 B0 --set8 FFE054 00 --set8 FFE055 C0 --set8 FFE056 00 --set8 FFE057 C0 --set8 FFE0B2 00 --set8 FFE0B3 00 --set8 FF0094 02 --set8 FF0184 02 --set8 FF0194 01 --set8 FF4008 11 --set8 FF4010 22 --setreg A1 FFFFE000 --setreg A2 FFFF0000 --setreg A3 FFFFEA00 --setreg A4 FFFFEC40
 * @mutant s/0xB3u) != 0u) return/0xB3u) == 9u) return/
 * @mutant s/0xB2u) != 0u/0xB2u) == 9u/
 * @mutant s/0x44u) + 1u) \* 0x12u/0x44u) + 0u) * 0x12u/
 * @mutant s/& 0xFFF0u/\& 0xFFF8u/
 * @mutant s/? now - 0x60u : before + 0x1A0u/? before + 0x1A0u : now - 0x60u/
 * @mutant s/now - 0x60u/now - 0x50u/
 * @mutant s/0x1A0u/0x190u/
 * @mutant s/whole ? 0u/whole ? 0x50u/
 * @mutant s/strip + 0x0Eu), &place/strip + 0x0Eu) + 0x10u, \&place/
 * @mutant s/columns = sor1_column_add/(void)sor1_column_add/
 * @mutant s/sor1_w16(columns, 0u);/sor1_w16(columns, 1u);/
 * @mutant s/if (whole) return;//
 * @mutant s/? now : (uint16_t)(before + 0x100u)/? (uint16_t)(before + 0x100u) : now/
 * @mutant s/before + 0x100u/before + 0xF0u/
 * @mutant s/0x0Au) - 0x60u), y/0x0Au) - 0x50u), y/
 * @mutant s/rows = sor1_row_add/(void)sor1_row_add/
 * @mutant s/strip + 4u) + 1u) << 4/strip + 4u) + 1u) << 3/
 * @mutant s/sor1_r16(strip) + 1u) << 4/sor1_r16(strip) + 1u) << 3/
 * @mutant s/sor1_r16(strip + 2u), place/0u, place/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_plane_edges(in->a[1], in->a[2], in->a[3], in->a[4]);
    return true;
}

SOR1_PARITY_ENTRY(0x018B3Cu, call, "sor1_plane_edges", 1u)
