/*
 * $01781E sor1_boss_part_97: the boss A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD980 00 --set8 FFD964 B8 --set8 FFD965 80 --set8 FFD94A 07 --set8 FFD94C 00 --set8 FFD94D A0 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFD909 00 --set8 FFD90A 02 --set8 FFD910 02 --set8 FFD911 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD980 00 --set8 FFD964 B8 --set8 FFD965 80 --set8 FFD94A 07 --set8 FFD94C 00 --set8 FFD94D A0 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD910 02 --set8 FFD911 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD980 00 --set8 FFD964 B8 --set8 FFD965 80 --set8 FFD94A 07 --set8 FFD94C 00 --set8 FFD94D A0 --set8 FFD94E 12 --set8 FFD94F 34 --set8 FFD909 00 --set8 FFD90A 15 --set8 FFD910 02 --set8 FFD911 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD980 01 --set8 FFDA00 00 --set8 FFD964 B8 --set8 FFD965 80 --set8 FFD94C 00 --set8 FFD94D A0 --set8 FFD94E 56 --set8 FFD94F 78 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD080 55 --set8 FFD100 00 --set8 FFD180 00 --setreg A0 FFFFD080
 * @sweep FFFF00 0 0 --set8 FFD080 55 --set8 FFD100 01 --set8 FFD180 00 --setreg A0 FFFFD080
 * @sweep FFFF00 0 0 --set8 FFD000 55 --set8 FFD080 01 --set8 FFD100 00 --set8 FFD180 00 --setreg A0 FFFFD000
 * @sweep FFFF00 0 0 --set8 FFD000 55 --set8 FFD080 01 --set8 FFD100 01 --set8 FFD180 00 --setreg A0 FFFFD000
 * @mutant /part_97(/,/^}/s/boss + 0x4Au/boss + 0x4Bu/
 * @mutant s/part, 0x97u/part, 0x98u/
 * @mutant s/0x025Cu/0x225Cu/
 * @mutant s/0x02EF62u, 0x38u/0x02EF62u, 0x3Cu/
 * @mutant s/sor1_part_before(part, boss);//
 * @mutant s/0x02EF62u/0x02E8B4u/
 * @mutant /part_97(/,/^}/s/part + 0x34u/part + 0x33u/
 * @mutant s/>= 0xFFD180u/> 0xFFD180u/
 * @mutant s/>= 0xFFD180u/>= 0xFFD100u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_part_97(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01781Eu, call, "sor1_boss_part_97", 0u)
