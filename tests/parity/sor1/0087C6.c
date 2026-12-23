/*
 * $0087C6 sor1_credits_load: no argument, no result.
 *
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFFF1E 00 --set8 FFFF1F 01 --set8 FFFF22 00 --set8 FFD27F 11
 * @sweep FFFF00 0 0 --set8 FFFF1E 01 --set8 FFFF1F 02 --set8 FFFF22 01 --set8 FFD27F 11
 * @sweep FFFF00 0 0 --set8 FFFF1E 02 --set8 FFFF1F 00 --set8 FFFF22 00 --set8 FFD27F 11
 * @sweep FFFF00 0 0 --set8 FFFF1E 02 --set8 FFFF1F 00 --set8 FFFF22 01 --set8 FFD27F 11
 * @mutant s/i < 53u/i < 52u/
 * @mutant s/0x8Fu/0x8Eu/
 * @mutant s/0xFFF910u, 0u/0xFFF910u, 1u/
 * @mutant s/0xFFFF06u, 3u/0xFFFF06u, 2u/
 * @mutant s/0xFFE000u, 1u/0xFFE000u, 2u/
 * @mutant s/0x2726u/0x2626u/
 * @mutant s/0x78000003u/0x78000002u/
 * @mutant s/i < 50u/i < 49u/
 * @mutant s/!= 0u ? 0xFFFF1Fu : 0xFFFF1Eu/!= 0u ? 0xFFFF1Eu : 0xFFFF1Fu/
 * @mutant s/sor1_tilemaps(2u)/sor1_tilemaps(1u)/
 * @mutant s/sor1_palette_full(0x01F922u)/;/
 * @mutant s/0x008884u/0x008880u/
 * @mutant s/0x40u);$/0x41u);/
 * @mutant s/0xFFB900u, 4u/0xFFB900u, 5u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_credits_load();
    return true;
}

SOR1_PARITY_ENTRY(0x0087C6u, call, "sor1_credits_load", 0u)
