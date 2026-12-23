/*
 * $00F7C0 sor1_enemy_hit_things: the enemy A0; N set when it is hit.
 *
 * @sweep FFFF00 0 0 --set8 000030 0F --set8 000031 01 --set8 000042 B8 --set8 000043 00 --set8 000052 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB23 00 --set8 FFFF18 00
 * @sweep FFFF00 0 0 --set8 000002 01 --set8 000030 0F --set8 000031 01 --set8 000042 B8 --set8 000043 00 --set8 000052 01 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB23 00 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 000003 01 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000028 01 --set8 000029 00 --set8 000030 0F --set8 000031 01 --set8 000033 20 --set8 000052 01 --set8 FFB900 20 --set8 FFB902 02 --set8 FFB903 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFFF18 00
 * @mutant s/y) >= 0)/y) > 0)/
 * @mutant s/    sor1_w8(enemy + 0x52u, 0u);/    sor1_w8(enemy + 0x52u, 1u);/
 * @mutant s/    sor1_w8(enemy + 0x52u, 0u);/    sor1_w8(enemy + 0x54u, 0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_enemy_hit_things(in->a[0]) == ((ref->end.sr & 8u) != 0u);
}

SOR1_PARITY_ENTRY(0x00F7C0u, call, "sor1_enemy_hit_things", 0u)
