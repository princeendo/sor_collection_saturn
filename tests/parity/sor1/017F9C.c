/*
 * $017F9C sor1_link_clear: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD95D 01 --set8 FFD95E B8 --set8 FFD95F 80 --set8 FFB8C0 11 --set8 FFB8C1 22 --set8 FFB8DD 11 --set8 FFB8DE 22 --set8 FFB8DF 11 --set8 FFB8E0 22 --set8 FFB940 11 --set8 FFB941 22 --set8 FFB95D 11 --set8 FFB95E 22 --set8 FFB95F 11 --set8 FFB960 22 --set8 FFC8C0 11 --set8 FFC8C1 22 --set8 FFC8DD 11 --set8 FFC8DE 22 --set8 FFC8DF 11 --set8 FFC8E0 22 --set8 FFC940 11 --set8 FFC941 22 --set8 FFC95D 11 --set8 FFC95E 22 --set8 FFC95F 11 --set8 FFC960 22 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95D 01 --set8 FFD95E B9 --set8 FFD95F 00 --set8 FFB8C0 11 --set8 FFB8C1 22 --set8 FFB8DD 11 --set8 FFB8DE 22 --set8 FFB8DF 11 --set8 FFB8E0 22 --set8 FFB940 11 --set8 FFB941 22 --set8 FFB95D 11 --set8 FFB95E 22 --set8 FFB95F 11 --set8 FFB960 22 --set8 FFC8C0 11 --set8 FFC8C1 22 --set8 FFC8DD 11 --set8 FFC8DE 22 --set8 FFC8DF 11 --set8 FFC8E0 22 --set8 FFC940 11 --set8 FFC941 22 --set8 FFC95D 11 --set8 FFC95E 22 --set8 FFC95F 11 --set8 FFC960 22 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95D 01 --set8 FFD95E C8 --set8 FFD95F 80 --set8 FFB8C0 11 --set8 FFB8C1 22 --set8 FFB8DD 11 --set8 FFB8DE 22 --set8 FFB8DF 11 --set8 FFB8E0 22 --set8 FFB940 11 --set8 FFB941 22 --set8 FFB95D 11 --set8 FFB95E 22 --set8 FFB95F 11 --set8 FFB960 22 --set8 FFC8C0 11 --set8 FFC8C1 22 --set8 FFC8DD 11 --set8 FFC8DE 22 --set8 FFC8DF 11 --set8 FFC8E0 22 --set8 FFC940 11 --set8 FFC941 22 --set8 FFC95D 11 --set8 FFC95E 22 --set8 FFC95F 11 --set8 FFC960 22 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95D 01 --set8 FFD95E C9 --set8 FFD95F 00 --set8 FFB8C0 11 --set8 FFB8C1 22 --set8 FFB8DD 11 --set8 FFB8DE 22 --set8 FFB8DF 11 --set8 FFB8E0 22 --set8 FFB940 11 --set8 FFB941 22 --set8 FFB95D 11 --set8 FFB95E 22 --set8 FFB95F 11 --set8 FFB960 22 --set8 FFC8C0 11 --set8 FFC8C1 22 --set8 FFC8DD 11 --set8 FFC8DE 22 --set8 FFC8DF 11 --set8 FFC8E0 22 --set8 FFC940 11 --set8 FFC941 22 --set8 FFC95D 11 --set8 FFC95E 22 --set8 FFC95F 11 --set8 FFC960 22 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95D 00 --set8 FFD95E B9 --set8 FFD95F 00 --set8 FFB8C0 11 --set8 FFB8C1 22 --set8 FFB8DD 11 --set8 FFB8DE 22 --set8 FFB8DF 11 --set8 FFB8E0 22 --set8 FFB940 11 --set8 FFB941 22 --set8 FFB95D 11 --set8 FFB95E 22 --set8 FFB95F 11 --set8 FFB960 22 --set8 FFC8C0 11 --set8 FFC8C1 22 --set8 FFC8DD 11 --set8 FFC8DE 22 --set8 FFC8DF 11 --set8 FFC8E0 22 --set8 FFC940 11 --set8 FFC941 22 --set8 FFC95D 11 --set8 FFC95E 22 --set8 FFC95F 11 --set8 FFC960 22 --setreg A0 FFD900
 * @mutant s/< 0xB900u/< 0xB880u/
 * @mutant s/< 0xB900u/<= 0xB900u/
 * @mutant s/>= 0xC900u/> 0xC900u/
 * @mutant s/0x40u, 0u);/0x40u, 1u);/
 * @mutant s/0x5Du) == 0u) return;/0x5Du) == 9u) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_link_clear(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x017F9Cu, call, "sor1_link_clear", 0u)
