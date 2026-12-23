/*
 * $00AD04 sor1_target_meets: the object A0, the box D1; Z clear when they meet.
 *
 * @sweep FFFF00 0 0 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD900 20 --setreg A0 FFFFD900 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 7F --set8 FFB875 F0 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD900 20 --setreg A0 FFFFD900 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD900 20 --setreg A0 FFFFD900 --setreg D1 1
 * @sweep FFFF00 0 0 --set8 FFB870 00 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 00 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 00 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD900 20 --setreg A0 FFFFD900 --setreg D1 2
 * @mutant s/sor1_r16(body) != 0u \&\& //
 * @mutant s/body + 2u, box/body + 4u, box/
 * @mutant s/0x42u) + 0x70u/0x42u) + 0x64u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_target_meets(in->a[0], (uint16_t)in->d[1]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00AD04u, call, "sor1_target_meets", 0u)
