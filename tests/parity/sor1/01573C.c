/*
 * $01573C sor1_both_start: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD950 DA --set8 FFD951 00 --set8 FFDA00 55 --set8 FFDA01 55 --set8 FFDA30 09 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 10 --set8 FFD910 02 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD950 DA --set8 FFD951 00 --set8 FFDA00 55 --set8 FFDA01 55 --set8 FFDA30 09 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 03 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFD910 02 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD950 DA --set8 FFD951 00 --set8 FFDA00 55 --set8 FFDA01 55 --set8 FFDA30 09 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 02 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 02 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 00 --setreg A0 FFFFD900
 * @mutant /both_start(/,/^}/s/0x225Cu, 6u/0x225Cu, 4u/
 * @mutant /both_start(/,/^}/s/0x225Cu, 6u/0x225Du, 6u/
 * @mutant s/0xFEu) | 0x0Cu/0xFFu) | 0x0Cu/
 * @mutant s/0xFEu) | 0x0Cu/0xFEu) | 0x08u/
 * @mutant s/other, 0x225Cu, 2u/other, 0x225Du, 2u/
 * @mutant s/other, 0x225Cu, 2u/other, 0x225Cu, 4u/
 * @mutant s/other + 0x30u, 1u/other + 0x30u, 2u/
 * @mutant s/sor1_other_with(object, 0u)/sor1_other_with(object, 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_both_start(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01573Cu, call, "sor1_both_start", 0u)
