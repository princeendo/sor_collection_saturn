/*
 * $0051CC sor1_players_push_out: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD814 00 --set8 FFD815 00 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA00E 11 --set8 FFA00F 11 --set8 FFA010 22 --set8 FFA011 11 --set8 FFA012 11 --set8 FFB800 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFFF03 00 --set8 FFB880 02
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD814 00 --set8 FFD815 00 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA00E 11 --set8 FFA00F 11 --set8 FFA010 22 --set8 FFA011 11 --set8 FFA012 11 --set8 FFB880 01 --set8 FFB890 01 --set8 FFB891 00 --set8 FFB898 01 --set8 FFB899 00 --set8 FFFF03 00 --set8 FFB800 02
 * @mutant s/push_out(0xFFB800u)/push_out(0xFFB880u)/
 * @mutant s/push_out(0xFFB880u)/push_out(0xFFB800u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_players_push_out();
    return true;
}

SOR1_PARITY_ENTRY(0x0051CCu, call, "sor1_players_push_out", 0u)
