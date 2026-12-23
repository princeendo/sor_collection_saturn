/*
 * $01566E sor1_both_toward: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 00 --set8 FFD989 00 --set8 FFB810 05 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 20 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD920 00 --set8 FFD921 00 --set8 FFD922 80 --set8 FFD923 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 00 --set8 FFD989 00 --set8 FFB810 05 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 20 --set8 FFD91C FF --set8 FFD91D FE --set8 FFD91E 12 --set8 FFD91F 34 --set8 FFD920 FF --set8 FFD921 FF --set8 FFD922 80 --set8 FFD923 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 00 --set8 FFD989 00 --set8 FFB810 03 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD920 00 --set8 FFD921 00 --set8 FFD922 80 --set8 FFD923 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 02 --set8 FFD989 02 --set8 FFB810 03 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFD91C FF --set8 FFD91D FE --set8 FFD91E 12 --set8 FFD91F 34 --set8 FFD920 FF --set8 FFD921 FF --set8 FFD922 80 --set8 FFD923 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 02 --set8 FFD989 02 --set8 FFB810 05 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 60 --set8 FFD91C FF --set8 FFD91D FE --set8 FFD91E 12 --set8 FFD91F 34 --set8 FFD920 FF --set8 FFD921 FF --set8 FFD922 80 --set8 FFD923 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 00 --set8 FFD989 00 --set8 FFB810 03 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 20 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 23 --set8 FFD91F 45 --set8 FFD920 00 --set8 FFD921 00 --set8 FFD922 80 --set8 FFD923 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 00 --set8 FFD989 00 --set8 FFB810 03 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 20 --set8 FFD91C FF --set8 FFD91D FE --set8 FFD91E 12 --set8 FFD91F 34 --set8 FFD920 FF --set8 FFD921 FF --set8 FFD922 80 --set8 FFD923 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD95C B8 --set8 FFD95D 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD909 00 --set8 FFD989 00 --set8 FFB810 04 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD91C 00 --set8 FFD91D 00 --set8 FFD91E 00 --set8 FFD91F 00 --set8 FFD920 00 --set8 FFD921 00 --set8 FFD922 00 --set8 FFD923 00 --setreg A0 FFFFD900
 * @mutant s/\& 0x8000u) == 0u) return false/\& 0x8000u) != 0u) return false/
 * @mutant s/0u - sor1_r32(at)/~sor1_r32(at)/
 * @mutant s/way)) sor1_both_face(object)/way)) (void)object/
 * @mutant s/object + 0x20u, depth)/object + 0x20u, way)/
 * @mutant s/if (speed_toward(object + 0x1Cu, way))/if (speed_toward(object + 0x1Cu, depth))/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_both_toward(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01566Eu, call, "sor1_both_toward", 0u)
