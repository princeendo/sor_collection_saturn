/*
 * $0092D0 sor1_enemy_rest: the enemy A0; Z clear when it is on the ground.
 *
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD802 00 --set8 FFD814 00 --set8 FFD815 A0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 22 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD900 20 --set8 FFD908 00 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD802 01 --set8 FFD814 00 --set8 FFD815 A0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 22 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD900 20 --set8 FFD908 00 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD802 02 --set8 FFD814 00 --set8 FFD815 A0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 22 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD900 20 --set8 FFD908 00 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD802 03 --set8 FFD814 00 --set8 FFD815 A0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 22 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD900 20 --set8 FFD908 00 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD802 04 --set8 FFD814 00 --set8 FFD815 A0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 22 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD900 20 --set8 FFD908 00 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD802 02 --set8 FFD814 00 --set8 FFD815 A0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 22 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 9F --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD900 20 --set8 FFD908 00 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD802 02 --set8 FFD814 00 --set8 FFD815 A0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 22 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 40 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD900 20 --set8 FFD908 00 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD802 03 --set8 FFD814 01 --set8 FFD815 00 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 22 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 FF --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD900 20 --set8 FFD908 00 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD802 00 --set8 FFD814 00 --set8 FFD815 A0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 22 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 FC --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD900 20 --set8 FFD908 00 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D5 0
 * @mutant s/kind == 2u) sor1/kind == 4u) sor1/
 * @mutant s/kind == 3u) sor1/kind == 4u) sor1/
 * @mutant s/if (kind == 0u) return sor1_fall/if (kind == 1u) return sor1_fall/
 * @mutant s/(object + 0x10u) + 1u));/(object + 0x10u) + 2u));/
 * @mutant s/^    return true;$/    return false;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_enemy_rest(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x0092D0u, call, "sor1_enemy_rest", 0u)
