/*
 * $000F46 sor1_stage_palettes: the list A1, the loader A5. No result.
 *
 * @sweep FFDA00 0 0 --set8 FFDA04 80 --set8 FFDA05 01 --setreg A1 FFDA00
 * @sweep FFDA00 0 0 --set8 FFDA04 81 --set8 FFDA05 01 --setreg A1 FFDA00
 * @mutant s/>> 4) + 8u/>> 4) + 7u/
 * @mutant s/pair + 2u, 2u/pair, 2u/
 * @mutant s/\& 0x0Fu);$/\& 0x1Fu);/
 * @mutant s/entry, 4u/entry + 4u, 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_stage_palettes(in->a[1], (in->a[5] & 0xFFFFFFu) == 0x010538u ? 0xFFF480u : 0xFFF400u);
    return true;
}

SOR1_PARITY_ENTRY(0x000F46u, call, "sor1_stage_palettes", 0u)
