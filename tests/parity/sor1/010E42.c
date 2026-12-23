/*
 * $010E42 sor1_panel_tiles: no argument, no result.
 *
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFFF2A 01 --set8 FFFF02 00 --set8 FFFF03 00
 * @sweep FFFF00 0 0 --set8 FFFF2A 00 --set8 FFFF02 00 --set8 FFFF03 00
 * @sweep FFFF00 0 0 --set8 FFFF2A 00 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFF2A 00 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFFF2A 00 --set8 FFFF02 00 --set8 FFFF03 07
 * @mutant s/0xFFFF2Au) != 0u) return/0xFFFF2Au) == 0u) return/
 * @mutant s/0xFF8060u + sor1/0xFF8080u + sor1/
 * @mutant s/0xFFFF02u) \* 64u/0xFFFF02u) * 32u/
 * @mutant s/colour_kept(two >> 4) << 4/colour_kept(two >> 4) << 3/
 * @mutant s/colour_kept(two \& 15u)/colour_kept(0u)/
 * @mutant s/0x5FC00003u/0x5FC00002u/
 * @mutant s/0x2B8u/0x2B7u/
 * @mutant s/0x11111111u);/0x33333333u);/
 * @mutant s/0x52400003u/0x52400002u/
 * @mutant /^void sor1_panel_tiles/,/^}/s/== 7u) {$/== 6u) {/
 * @mutant s/0x7E200003u/0x7E200002u/
 * @mutant s/0xFF8000u, 0u, 0u/0xFF8000u, 0u, 1u/
 * @mutant s/0x6F000002u/0x6F000003u/
 * @mutant s/0x010F5Eu, 0xFF8000u, 1u/0x010F5Eu, 0xFF8000u, 2u/
 * @mutant s/0x5C000002u/0x5C000003u/
 * @mutant s/0x7E800003u/0x7E800002u/
 * @mutant s/0x010F67u, 0xFF8000u, 2u/0x010F66u, 0xFF8000u, 2u/
 * @mutant s/0x010F67u, 0xFF8000u, 2u/0x010F67u, 0xFF8000u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_panel_tiles();
    return true;
}

SOR1_PARITY_ENTRY(0x010E42u, call, "sor1_panel_tiles", 0u)
