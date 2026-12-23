/*
 * $005768 sor1_panel_name: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF09 12 --set8 FFFF0A 34 --set8 FFFF0B 56 --set8 FFFF11 98 --set8 FFFF12 76 --set8 FFFF13 50 --set8 FF600A 00 --set8 FF600B 00 --set8 FF603E 00 --set8 FF603F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF09 12 --set8 FFFF0A 34 --set8 FFFF0B 56 --set8 FFFF11 98 --set8 FFFF12 76 --set8 FFFF13 50 --set8 FF600A 00 --set8 FF600B 00 --set8 FF603E 00 --set8 FF603F 00 --setreg A0 FFFFB880
 * @mutant s/0xFF600Au/0xFF600Cu/
 * @mutant s/0xFF603Eu/0xFF603Cu/
 * @mutant s/0xFFFF09u : /0xFFFF0Au : /
 * @mutant s/: 0xFFFF11u/: 0xFFFF12u/
 * @mutant s/0x0057C6u/0x0057C7u/
 * @mutant s/0x0057CEu/0x0057CDu/
 * @mutant s/0x07C0u/0x07C1u/
 * @mutant s/0x07DBu/0x07DCu/
 * @mutant s/to + 8u/to + 10u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_panel_name(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x005768u, call, "sor1_panel_name", 0u)
