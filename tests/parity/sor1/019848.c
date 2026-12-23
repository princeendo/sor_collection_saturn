/*
 * $019848 sor1_planes_load: no argument, no result.
 *
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FF3FF0 11 --set8 FF3FF1 22 --set8 FF3FF2 33 --set8 FF3FF3 44 --set8 FFE0F0 12 --set8 FFE0F1 34 --set8 FFE1F0 56 --set8 FFE1F1 78
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FF3FF0 11 --set8 FF3FF1 22 --set8 FF3FF2 33 --set8 FF3FF3 44 --set8 FFE0F0 12 --set8 FFE0F1 34 --set8 FFE1F0 56 --set8 FFE1F1 78
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FF3FF0 11 --set8 FF3FF1 22 --set8 FF3FF2 33 --set8 FF3FF3 44 --set8 FFE0F0 12 --set8 FFE0F1 34 --set8 FFE1F0 56 --set8 FFE1F1 78
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FF3FF0 11 --set8 FF3FF1 22 --set8 FF3FF2 33 --set8 FF3FF3 44 --set8 FFE0F0 12 --set8 FFE0F1 34 --set8 FFE1F0 56 --set8 FFE1F1 78
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FF3FF0 11 --set8 FF3FF1 22 --set8 FF3FF2 33 --set8 FF3FF3 44 --set8 FFE0F0 12 --set8 FFE0F1 34 --set8 FFE1F0 56 --set8 FFE1F1 78
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FF3FF0 11 --set8 FF3FF1 22 --set8 FF3FF2 33 --set8 FF3FF3 44 --set8 FFE0F0 12 --set8 FFE0F1 34 --set8 FFE1F0 56 --set8 FFE1F1 78
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FF3FF0 11 --set8 FF3FF1 22 --set8 FF3FF2 33 --set8 FF3FF3 44 --set8 FFE0F0 12 --set8 FFE0F1 34 --set8 FFE1F0 56 --set8 FFE1F1 78
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FF3FF0 11 --set8 FF3FF1 22 --set8 FF3FF2 33 --set8 FF3FF3 44 --set8 FFE0F0 12 --set8 FFE0F1 34 --set8 FFE1F0 56 --set8 FFE1F1 78
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFFFF02u) \* 2u/0xFFFF02u) * 1u/
 * @mutant /^void sor1_planes_load(/,/^}/s/^    sor1_planes_data_clear();$//
 * @mutant /^void sor1_planes_load(/,/^}/s/i < 128u/i < 127u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0x0199B6u/0x0199B8u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0x05F5B8u + stage/0x05F5BAu + stage/
 * @mutant /^void sor1_planes_load(/,/^}/s/i < 2u/i < 1u/
 * @mutant /^void sor1_planes_load(/,/^}/s/list, 4u)), 4u/list, 4u)), 2u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFF8000u);$/0xFF8002u);/
 * @mutant /^void sor1_planes_load(/,/^}/s/tiles = 0xFF8000u/tiles = 0xFF8020u/
 * @mutant /^void sor1_planes_load(/,/^}/s/j < 151u/j < 150u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFF4000u, 0u/0xFF4002u, 0u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFF4000u, 0u/0xFF4000u, 1u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFF4800u, 0u/0xFF4802u, 0u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFFA000u/0xFFA002u/
 * @mutant /^void sor1_planes_load(/,/^}/s/^    sor1_palette_full.*$//
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFFE032u, 0xFF4000u/0xFFE032u, 0xFF4002u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFFE132u, 0xFF4800u/0xFFE132u, 0xFF4802u/
 * @mutant /^void sor1_planes_load(/,/^}/s/list + 16u, 0xFF0000u/list + 18u, 0xFF0000u/
 * @mutant /^void sor1_planes_load(/,/^}/s/list + 16u, 0xFF0000u/list + 16u, 0xFF0002u/
 * @mutant /^void sor1_planes_load(/,/^}/s/list, 0xFF2000u/list, 0xFF2002u/
 * @mutant /^void sor1_planes_load(/,/^}/s/^    sor1_ground_start();$//
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFF0000u, 0xFFEA00u/0xFF0002u, 0xFFEA00u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFFEA00u/0xFFEA02u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFF2000u, 0xFFEB20u/0xFF2002u, 0xFFEB20u/
 * @mutant /^void sor1_planes_load(/,/^}/s/0xFFEB20u/0xFFEB22u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_planes_load();
    return true;
}

SOR1_PARITY_ENTRY(0x019848u, call, "sor1_planes_load", 0u)
