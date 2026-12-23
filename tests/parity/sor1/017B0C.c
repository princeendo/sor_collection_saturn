/*
 * $017B0C sor1_boss_face: the boss A0, its target A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 60 --set8 FFD909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 01 --set8 FFD914 00 --set8 FFD915 41 --set8 FFD909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 FF --set8 FFD914 00 --set8 FFD915 3F --set8 FFD909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD909 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 60 --set8 FFD909 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 60 --set8 FFD909 FF --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @mutant s/^    sor1_boss_distances(boss, target);//
 * @mutant s/(boss + 9u) \& 0xFDu) | (/(boss + 9u) \& 0xFFu) | (/
 * @mutant s/(boss + 0x60u) \& 2u)));/(boss + 0x61u) \& 2u)));/
 * @mutant s/(boss + 0x60u) \& 2u)));/(boss + 0x60u) \& 4u)));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_face(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x017B0Cu, call, "sor1_boss_face", 0u)
