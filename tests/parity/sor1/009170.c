/*
 * $009170 sor1_menu_mode_start: no argument. No result.
 *
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFF46 81 --set8 FFFF47 64 --set8 FFFF48 81 --set8 FFFF49 24
 * @mutant s/^    sor1_dev_write(0xC00004u, sor1_r16(0xFFFF48u), 2u);$/    ;/
 * @mutant s/^    sor1_vdp_clear();$/    ;/
 * @mutant s/^    sor1_menu_start();$/    ;/
 * @mutant s/^    sor1_pads_ignore();$/    ;/
 * @mutant s/^    sor1_dev_write(0xC00004u, sor1_r16(0xFFFF46u), 2u);$/    ;/
 * @mutant s/^    sor1_menu_mode();$/    ;/
 * @mutant s/0xFFFF48u/0xFFFF46u/
 * @mutant s/0xFFFF46u/0xFFFF48u/
 * @mutant s/sor1_r16(0xFFFF00u) + 2u/sor1_r16(0xFFFF00u) + 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_menu_mode_start();
    return true;
}

SOR1_PARITY_ENTRY(0x009170u, call, "sor1_menu_mode_start", 0u)
