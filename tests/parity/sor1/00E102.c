/*
 * $00E102 sor1_enemy_reaches: the enemy A0; Z clear when it does.
 *
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 01 --set8 FFB871 10 --set8 FFB872 01 --set8 FFB873 18 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 00 --set8 FFB871 E8 --set8 FFB872 00 --set8 FFB873 F0 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 00 --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 02 --set8 000042 B8 --set8 000043 00 --set8 FFB870 01 --set8 FFB871 10 --set8 FFB872 01 --set8 FFB873 18 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 02 --set8 000042 B8 --set8 000043 00 --set8 FFB870 00 --set8 FFB871 E8 --set8 FFB872 00 --set8 FFB873 F0 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 02 --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 FD --set8 000042 B8 --set8 000043 00 --set8 FFB870 01 --set8 FFB871 10 --set8 FFB872 01 --set8 FFB873 18 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 FD --set8 000042 B8 --set8 000043 00 --set8 FFB870 00 --set8 FFB871 E8 --set8 FFB872 00 --set8 FFB873 F0 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 FD --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 FF --set8 000042 B8 --set8 000043 00 --set8 FFB870 01 --set8 FFB871 10 --set8 FFB872 01 --set8 FFB873 18 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 FF --set8 000042 B8 --set8 000043 00 --set8 FFB870 00 --set8 FFB871 E8 --set8 FFB872 00 --set8 FFB873 F0 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000000 20 --set8 000009 FF --set8 000042 B8 --set8 000043 00 --set8 FFB870 02 --set8 FFB871 00 --set8 FFB872 02 --set8 FFB873 10 --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF
 * @mutant s/ ? 0x13u : / ? 0x14u : /
 * @mutant s/ : 0x12u)) / : 0x13u)) /
 * @mutant s/u, 0x0A00u);/u, 0xA01u);/
 * @mutant s/^    sor1_w16(enemy + 0x30u, 0x0A00u);$//
 * @mutant s/emy + 0x30u, 0x0A/emy + 0x32u, 0x0A/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_enemy_reaches(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00E102u, call, "sor1_enemy_reaches", 0u)
