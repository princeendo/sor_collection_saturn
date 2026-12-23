/*
 * $00927C sor1_select_mode_start: no argument. No result.
 *
 * @through-waits
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @mutant / sor1_select_mode_start(/,/^}/s/0xFFFF48u/0xFFFF46u/
 * @mutant / sor1_select_mode_start(/,/^}/s/0xFFFF46u/0xFFFF48u/
 * @mutant / sor1_select_mode_start(/,/^}/s/^    sor1_vdp_clear();/    ;/
 * @mutant / sor1_select_mode_start(/,/^}/s/^    sor1_z80_load();/    ;/
 * @mutant / sor1_select_mode_start(/,/^}/s/^    sor1_pads_ignore();/    ;/
 * @mutant / sor1_select_mode_start(/,/^}/s/0xFFFF00u) + 2u/0xFFFF00u) + 4u/
 * @mutant / sor1_select_mode_start(/,/^}/s/^    sor1_select_start();/    ;/
 * @mutant / sor1_select_mode_start(/,/^}/s/^    sor1_select_mode();/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_select_mode_start();
    return true;
}

SOR1_PARITY_ENTRY(0x00927Cu, call, "sor1_select_mode_start", 0u)
