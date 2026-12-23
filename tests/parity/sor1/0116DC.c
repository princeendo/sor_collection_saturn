/*
 * $0116DC sor1_blink_cells: the count A1, the cells A2. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA25 01 --set8 FFFA26 00 --set8 FF609C 00 --set8 FF609D 00 --set8 FF609E 00 --set8 FF609F 00 --set8 FF60A0 00 --set8 FF60A1 00 --set8 FF60A2 00 --set8 FF60A3 00 --set8 FF60A4 00 --set8 FF60A5 00 --set8 FF60A6 00 --set8 FF60A7 00 --set8 FF60A8 00 --set8 FF60A9 00 --setreg A1 FFFFFA25 --setreg A2 FF608E
 * @sweep FFFF00 0 0 --set8 FFFA25 01 --set8 FFFA26 01 --set8 FF609C 00 --set8 FF609D 00 --set8 FF609E 00 --set8 FF609F 00 --set8 FF60A0 00 --set8 FF60A1 00 --set8 FF60A2 00 --set8 FF60A3 00 --set8 FF60A4 00 --set8 FF60A5 00 --set8 FF60A6 00 --set8 FF60A7 00 --set8 FF60A8 00 --set8 FF60A9 00 --setreg A1 FFFFFA25 --setreg A2 FF608E
 * @sweep FFFF00 0 0 --set8 FFFA25 01 --set8 FFFA26 FF --set8 FF609C 00 --set8 FF609D 00 --set8 FF609E 00 --set8 FF609F 00 --set8 FF60A0 00 --set8 FF60A1 00 --set8 FF60A2 00 --set8 FF60A3 00 --set8 FF60A4 00 --set8 FF60A5 00 --set8 FF60A6 00 --set8 FF60A7 00 --set8 FF60A8 00 --set8 FF60A9 00 --setreg A1 FFFFFA25 --setreg A2 FF608E
 * @sweep FFFF00 0 0 --set8 FFFA25 02 --set8 FFFA26 01 --set8 FF609C 00 --set8 FF609D 00 --set8 FF609E 00 --set8 FF609F 00 --set8 FF60A0 00 --set8 FF60A1 00 --set8 FF60A2 00 --set8 FF60A3 00 --set8 FF60A4 00 --set8 FF60A5 00 --set8 FF60A6 00 --set8 FF60A7 00 --set8 FF60A8 00 --set8 FF60A9 00 --setreg A1 FFFFFA25 --setreg A2 FF608E
 * @mutant s/count) - 1u/count) - 2u/
 * @mutant s/count, 8u/count, 7u/
 * @mutant s/odd ^ 1u/odd | 1u/
 * @mutant s/cells - 0x3Au/cells - 0x38u/
 * @mutant s/0x3Au, 0x06D7u/0x3Au, 0x06D8u/
 * @mutant s/0x011764u : 0x011754u/0x011754u : 0x011764u/
 * @mutant s/w16(at.to, 0x06D7u)/w16(at.to, 0x06D8u)/
 * @mutant s/at.to + 2u);$/at.to);/
 * @mutant s/i < 6u; i += 2u/i < 4u; i += 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_blink_cells(in->a[1], in->a[2]);
    return true;
}

SOR1_PARITY_ENTRY(0x0116DCu, call, "sor1_blink_cells", 0u)
