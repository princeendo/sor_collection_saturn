/*
 * $012A4E sor1_aim_way: the object A0; D7's words.
 *
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB816 00 --set8 FFB817 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 1F --set8 FFB812 FF --set8 FFB813 FF --set8 FFB814 00 --set8 FFB815 30 --set8 FFB816 00 --set8 FFB817 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 2F --set8 FFB816 FF --set8 FFB817 FF --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 30 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB816 00 --set8 FFB817 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 20 --set8 FFB816 00 --set8 FFB817 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFD900
 * @mutant s/at + 0x14u) - sor1_r32/at + 0x18u) - sor1_r32/
 * @mutant s/at + 0x10u) - sor1_r32/at + 0x18u) - sor1_r32/
 * @mutant s/\& 0x80000000u) != 0u ? -1 : 1;$/\& 0x80000000u) == 0u ? -1 : 1;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    int16_t depth;
    const int16_t x = sor1_aim_way(in->a[0], &depth);
    return (uint16_t)x == (ref->end.d[7] & 0xFFFFu) && (uint16_t)depth == ref->end.d[7] >> 16;
}

SOR1_PARITY_ENTRY(0x012A4Eu, call, "sor1_aim_way", 0u)
