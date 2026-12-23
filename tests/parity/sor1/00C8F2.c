/*
 * $00C8F2 sor1_title_88: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --setreg A0 FFFFD900
 * @mutant s/x30u) == 0u) t/x30u) != 0u) t/
 * @mutant s/== 0u) t/== 1u) t/
 * @mutant s/t, 0xACu, 0/t, 0xADu, 0/
 * @mutant s/u, 0x48u, 6/u, 0x49u, 6/
 * @mutant s/x48u, 6u, 0x04/x48u, 7u, 0x04/
 * @mutant s/u, 0x04D9u, 3/u, 0x4DAu, 3/
 * @mutant s/4D9u, 3u);/4D9u, 4u);/
 * @mutant s/r8(object + 0x30u) == 0u) tit/r8(object + 0x32u) == 0u) tit/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_88(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C8F2u, call, "sor1_title_88", 0u)
