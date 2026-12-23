/*
 * $009604 sor1_go_to_place: the enemy A0; D7 is 1, and Z clear, when it is there.
 *
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD960 01 --set8 FFD961 00 --set8 FFD962 00 --set8 FFD963 40 --set8 FFD964 02 --set8 FFD965 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 03 --set8 FFD914 00 --set8 FFD915 43 --set8 FFD960 01 --set8 FFD961 00 --set8 FFD962 00 --set8 FFD963 40 --set8 FFD964 02 --set8 FFD965 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 FD --set8 FFD914 00 --set8 FFD915 3D --set8 FFD960 01 --set8 FFD961 00 --set8 FFD962 00 --set8 FFD963 40 --set8 FFD964 02 --set8 FFD965 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 04 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD960 01 --set8 FFD961 00 --set8 FFD962 00 --set8 FFD963 40 --set8 FFD964 02 --set8 FFD965 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 FC --set8 FFD914 00 --set8 FFD915 40 --set8 FFD960 01 --set8 FFD961 00 --set8 FFD962 00 --set8 FFD963 40 --set8 FFD964 02 --set8 FFD965 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 44 --set8 FFD960 01 --set8 FFD961 00 --set8 FFD962 00 --set8 FFD963 40 --set8 FFD964 02 --set8 FFD965 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 3C --set8 FFD960 01 --set8 FFD961 00 --set8 FFD962 00 --set8 FFD963 40 --set8 FFD964 02 --set8 FFD965 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 60 --set8 FFD960 01 --set8 FFD961 00 --set8 FFD962 00 --set8 FFD963 40 --set8 FFD964 02 --set8 FFD965 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 00 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 10 --set8 FFD960 01 --set8 FFD961 00 --set8 FFD962 00 --set8 FFD963 40 --set8 FFD964 02 --set8 FFD965 00 --setreg A0 FFFFD900
 * @mutant s/apart(to_x, x) < 4u/apart(to_x, x) <= 4u/
 * @mutant s/apart(to_z, z) < 4u/apart(to_z, z) <= 4u/
 * @mutant s/apart(to_x, x) < 4u/apart(to_x, x) < 3u/
 * @mutant s/apart(to_z, z) < 4u/apart(to_z, z) < 3u/
 * @mutant s/(d \& 0x8000u) != 0u ? (uint16_t)-d : d/d/
 * @mutant s/enemy + 0x64u/enemy + 0x62u/
 * @mutant s/return true;/return false;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_go_to_place(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x009604u, call, "sor1_go_to_place", 0u)
