/*
 * $011708 sor1_text_cells: the text A3, the cells A2; both addresses after.
 *
 * @sweep FFFF00 0 0  --setreg A2 FF6000 --setreg A3 1171C
 * @sweep FFFF00 0 0  --setreg A2 FF6000 --setreg A3 11726
 * @sweep FFFF00 0 0  --setreg A2 FF6000 --setreg A3 1172E
 * @sweep FFFF00 0 0  --setreg A2 FF6000 --setreg A3 11738
 * @sweep FFFF00 0 0  --setreg A2 FF6000 --setreg A3 11742
 * @sweep FFFF00 0 0  --setreg A2 FF6000 --setreg A3 11754
 * @sweep FFFF00 0 0  --setreg A2 FF6000 --setreg A3 1175C
 * @sweep FFFF00 0 0  --setreg A2 FF6000 --setreg A3 11764
 * @sweep FFFF00 0 0 --set8 FFD900 00 --set8 FFD901 02 --set8 FFD902 06 --set8 FFD903 D7 --set8 FFD904 01 --set8 FFD905 02 --set8 FFD906 03 --setreg A2 FF6000 --setreg A3 FFFFD900
 * @mutant s/(letter \& 0x80u) != 0u/letter == 0xFFu \&\& false/
 * @mutant s/sor1_be16(head) + 1u; left/sor1_be16(head); left/
 * @mutant s/first + letter/first | letter/
 * @mutant s/at.to += 2u/at.to += 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor1_text_cells_t at = sor1_text_cells(in->a[3], in->a[2]);
    return (at.text & 0xFFFFFFu) == (ref->end.a[3] & 0xFFFFFFu) && (at.to & 0xFFFFFFu) == (ref->end.a[2] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x011708u, call, "sor1_text_cells", 0u)
