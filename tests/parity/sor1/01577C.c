/*
 * $01577C sor1_both_dash: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD950 DA --set8 FFD951 00 --set8 FFDA00 55 --set8 FFDA01 55 --set8 FFDA30 09 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 10 --set8 FFD910 02 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD950 DA --set8 FFD951 00 --set8 FFDA00 55 --set8 FFDA01 55 --set8 FFDA30 09 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 03 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFD910 02 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD950 DA --set8 FFD951 00 --set8 FFDA00 55 --set8 FFDA01 55 --set8 FFDA30 09 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 02 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 02 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 00 --setreg A0 FFFFD900
 * @mutant s/^    sor1_both_start(object);$//
 * @mutant s/object + 0x20u, 0x00060000u/object + 0x20u, 0x00050000u/
 * @mutant s/object + 0x1Cu, 0x00060000u/object + 0x1Cu, 0x00050000u/
 * @mutant s/^    sor1_both_toward(object);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_both_dash(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01577Cu, call, "sor1_both_dash", 0u)
