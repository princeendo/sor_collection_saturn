/*
 * $00A00E sor1_step_depth: the object A0; bit 1 of D5 set at the edge.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD916 00 --set8 FFD917 00 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD914 00 --set8 FFD915 6F --set8 FFD916 00 --set8 FFD917 00 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD914 00 --set8 FFD915 6E --set8 FFD916 00 --set8 FFD917 00 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFD914 00 --set8 FFD915 9F --set8 FFD916 00 --set8 FFD917 00 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFD914 00 --set8 FFD915 9E --set8 FFD916 00 --set8 FFD917 00 --set8 FFD920 00 --set8 FFD921 01 --set8 FFD922 00 --set8 FFD923 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD914 00 --set8 FFD915 03 --set8 FFD916 00 --set8 FFD917 00 --set8 FFD920 FF --set8 FFD921 FF --set8 FFD922 00 --set8 FFD923 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD914 00 --set8 FFD915 02 --set8 FFD916 00 --set8 FFD917 00 --set8 FFD920 FF --set8 FFD921 FF --set8 FFD922 00 --set8 FFD923 00 --setreg A0 FFD900 --setreg D5 0
 * @mutant s/>= front/> front/
 * @mutant s/< 0x00020000/<= 0x00020000/
 * @mutant s/0x00A00000 :/0x00B00000 :/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_step_depth(in->a[0]) == ((ref->end.d[5] & 2u) != 0u) || (in->d[5] & 2u) != 0u;
}

SOR1_PARITY_ENTRY(0x00A00Eu, call, "sor1_step_depth", 0u)
