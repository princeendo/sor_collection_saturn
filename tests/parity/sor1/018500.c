/*
 * $018500 sor1_bonus_cells: the end of the line A4, the bonus A6. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFC3C 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --setreg A4 FF8040 --setreg A6 FFFFFC3D
 * @sweep FFFF00 0 0 --set8 FFFC3C 00 --set8 FFFC3D 00 --set8 FFFC3E 00 --set8 FFFC3F 00 --setreg A4 FF8040 --setreg A6 FFFFFC3D
 * @sweep FFFF00 0 0 --set8 FFFC3C 00 --set8 FFFC3D 00 --set8 FFFC3E 00 --set8 FFFC3F 01 --setreg A4 FF8040 --setreg A6 FFFFFC3D
 * @sweep FFFF00 0 0 --set8 FFFC3C 00 --set8 FFFC3D 10 --set8 FFFC3E 00 --set8 FFFC3F 00 --setreg A4 FF8040 --setreg A6 FFFFFC3D
 * @mutant s/0x27DBu/0x47DBu/
 * @mutant s/end - 20u/end - 18u/
 * @mutant s/bonus - 1u) != 0u/bonus - 1u) == 0u/
 * @mutant s/i < 3u; i++) sor1_digits_cells/i < 2u; i++) sor1_digits_cells/
 * @mutant s/bonus + i)/bonus + 2u - i)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_bonus_cells(in->a[4], in->a[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x018500u, call, "sor1_bonus_cells", 0u)
