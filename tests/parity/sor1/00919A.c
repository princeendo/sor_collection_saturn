/*
 * $00919A sor1_menu_mode: no argument. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 02 --set8 FFFC05 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 04 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 10 --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFB0E 00 --set8 FFFB0F 2C --set8 FFFC05 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @mutant s/{ sor1_menu_step(); }/{ }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_menu_mode();
    return true;
}

SOR1_PARITY_ENTRY(0x00919Au, call, "sor1_menu_mode", 0u)
