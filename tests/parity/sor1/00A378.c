/*
 * $00A378 sor1_held_follow: the object A0, the list A2; N set when the hold ends.
 *
 * @sweep FFFF00 0 0 --set8 FFD820 02 --set8 FFD821 05 --set8 FFD822 01 --set8 FFD823 03 --set8 FFD824 05 --set8 FFB850 00 --set8 FFB80A 00 --set8 FFB810 00 --set8 FFB811 02 --set8 FFB818 00 --set8 FFB819 90 --set8 FFD909 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 00 --set8 FFD811 50 --set8 FFA000 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD93E B8 --set8 FFD93F 00 --setreg A0 FFFFD900 --setreg A2 FFFFD820
 * @sweep FFFF00 0 0 --set8 FFD820 02 --set8 FFD821 05 --set8 FFD82B 01 --set8 FFD82C 03 --set8 FFD82D 06 --set8 FFB850 01 --set8 FFB80A 02 --set8 FFB810 00 --set8 FFB811 02 --set8 FFB818 00 --set8 FFB819 90 --set8 FFD909 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 00 --set8 FFD811 50 --set8 FFA000 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD93E B8 --set8 FFD93F 00 --setreg A0 FFFFD900 --setreg A2 FFFFD820
 * @sweep FFFF00 0 0 --set8 FFD820 02 --set8 FFD821 05 --set8 FFD825 FF --set8 FFD826 FD --set8 FFD827 07 --set8 FFB850 00 --set8 FFB80A 01 --set8 FFB810 00 --set8 FFB811 02 --set8 FFB818 00 --set8 FFB819 90 --set8 FFD909 02 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 00 --set8 FFD811 50 --set8 FFA000 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD93E B8 --set8 FFD93F 00 --setreg A0 FFFFD900 --setreg A2 FFFFD820
 * @sweep FFFF00 0 0 --set8 FFD820 02 --set8 FFD821 05 --set8 FFD825 03 --set8 FFD826 04 --set8 FFD827 80 --set8 FFB850 00 --set8 FFB80A 01 --set8 FFB810 00 --set8 FFB811 02 --set8 FFB818 00 --set8 FFB819 90 --set8 FFD909 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 00 --set8 FFD811 00 --set8 FFA000 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD93E B8 --set8 FFD93F 00 --setreg A0 FFFFD900 --setreg A2 FFFFD820
 * @sweep FFFF00 0 0 --set8 FFD820 02 --set8 FFD821 05 --set8 FFD828 03 --set8 FFD829 04 --set8 FFD82A 99 --set8 FFB850 01 --set8 FFB80A 01 --set8 FFB810 00 --set8 FFB811 02 --set8 FFB818 00 --set8 FFB819 90 --set8 FFD909 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 00 --set8 FFD811 50 --set8 FFA000 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD93E B8 --set8 FFD93F 00 --setreg A0 FFFFD900 --setreg A2 FFFFD820
 * @sweep FFFF00 0 0 --set8 FFD820 02 --set8 FFD821 05 --set8 FFD828 03 --set8 FFD829 04 --set8 FFD82A 9A --set8 FFB850 01 --set8 FFB80A 01 --set8 FFB810 00 --set8 FFB811 02 --set8 FFB818 00 --set8 FFB819 90 --set8 FFD909 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 00 --set8 FFD811 50 --set8 FFA000 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD93E B8 --set8 FFD93F 00 --setreg A0 FFFFD900 --setreg A2 FFFFD820
 * @sweep FFFF00 0 0 --set8 FFD820 02 --set8 FFD821 05 --set8 FFD82B 02 --set8 FFD82C 08 --set8 FFD82D 7F --set8 FFB850 00 --set8 FFB80A 03 --set8 FFB810 00 --set8 FFB811 02 --set8 FFB818 00 --set8 FFB819 90 --set8 FFD909 01 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 00 --set8 FFD811 00 --set8 FFA000 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD93E B8 --set8 FFD93F 00 --setreg A0 FFFFD900 --setreg A2 FFFFD820
 * @mutant s/0x0Au) \* 3u/0x0Au) * 2u/
 * @mutant s/? -(int8_t)row\[0\]/? (int8_t)row[0]/
 * @mutant s/0x18u) - (int8_t)row/0x18u) + (int8_t)row/
 * @mutant s/(void)sor1_ground_here(object, \&height);$/height = 1u;/
 * @mutant s/if (height == 0u) sor1_w16(object + 0x10u/if (height != 0u) sor1_w16(object + 0x10u/
 * @mutant s/!= 0x99u/!= 0x9Au/
 * @mutant s/row\[2\] >= 0x80u/row[2] > 0x80u/
 * @mutant s/list + sor1_r8(player + 0x50u)/list/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_held_follow(in->a[0], in->a[2]) == ((ref->end.sr & 8u) != 0u);
}

SOR1_PARITY_ENTRY(0x00A378u, call, "sor1_held_follow", 0u)
