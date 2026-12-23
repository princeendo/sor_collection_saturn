/*
 * $016BC6 sor1_boss_copy: the boss A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD05D 00 --set8 FFD008 00 --set8 FFD009 04 --set8 FFD00A 03 --set8 FFD010 01 --set8 FFD011 11 --set8 FFD014 00 --set8 FFD015 22 --set8 FFD018 00 --set8 FFD019 33 --set8 FFFF18 03 --set8 FFD080 00 --setreg A0 FFFFD000
 * @sweep FFFF00 0 0 --set8 FFD05D 00 --set8 FFD008 00 --set8 FFD009 04 --set8 FFD00A 03 --set8 FFD010 01 --set8 FFD011 11 --set8 FFD014 00 --set8 FFD015 22 --set8 FFD018 00 --set8 FFD019 33 --set8 FFFF18 03 --set8 FFD080 01 --set8 FFD100 00 --setreg A0 FFFFD000
 * @sweep FFFF00 0 0 --set8 FFD05D 00 --set8 FFD008 00 --set8 FFD009 04 --set8 FFD00A 03 --set8 FFD010 01 --set8 FFD011 11 --set8 FFD014 00 --set8 FFD015 22 --set8 FFD018 00 --set8 FFD019 33 --set8 FFFF18 03 --set8 FFD080 01 --set8 FFD100 01 --set8 FFD180 00 --setreg A0 FFFFD000
 * @sweep FFFF00 0 0 --set8 FFD15D 00 --set8 FFD108 00 --set8 FFD109 04 --set8 FFD10A 03 --set8 FFD110 01 --set8 FFD111 11 --set8 FFD114 00 --set8 FFD115 22 --set8 FFD118 00 --set8 FFD119 33 --set8 FFFF18 03 --set8 FFD180 00 --setreg A0 FFFFD100
 * @sweep FFFF00 0 0 --set8 FFD15D 00 --set8 FFD108 00 --set8 FFD109 04 --set8 FFD10A 03 --set8 FFD110 01 --set8 FFD111 11 --set8 FFD114 00 --set8 FFD115 22 --set8 FFD118 00 --set8 FFD119 33 --set8 FFFF18 03 --set8 FFD180 01 --set8 FFD200 00 --setreg A0 FFFFD100
 * @sweep FFFF00 0 0 --set8 FFD05D 01 --set8 FFD008 00 --set8 FFD009 04 --set8 FFD00A 03 --set8 FFD010 01 --set8 FFD011 11 --set8 FFD014 00 --set8 FFD015 22 --set8 FFD018 00 --set8 FFD019 33 --set8 FFFF18 03 --set8 FFD080 00 --setreg A0 FFFFD000
 * @sweep FFFF00 0 0 --set8 FFD05D 00 --set8 FFD008 00 --set8 FFD009 04 --set8 FFD00A 03 --set8 FFD010 01 --set8 FFD011 11 --set8 FFD014 00 --set8 FFD015 22 --set8 FFD018 00 --set8 FFD019 33 --set8 FFFF18 01 --set8 FFD080 00 --setreg A0 FFFFD000
 * @sweep FFFF00 0 0 --set8 FFD05D 00 --set8 FFD008 00 --set8 FFD009 04 --set8 FFD00A 03 --set8 FFD010 01 --set8 FFD011 11 --set8 FFD014 00 --set8 FFD015 22 --set8 FFD018 00 --set8 FFD019 33 --set8 FFFF18 02 --set8 FFD080 00 --setreg A0 FFFFD000
 * @sweep FFFF00 0 0 --set8 FFD05D 01 --set8 FFD008 00 --set8 FFD009 04 --set8 FFD00A 03 --set8 FFD010 01 --set8 FFD011 11 --set8 FFD014 00 --set8 FFD015 22 --set8 FFD018 00 --set8 FFD019 33 --set8 FFFF18 01 --set8 FFD080 00 --setreg A0 FFFFD000
 * @mutant s/copy, 0x99u/copy, 0x98u/
 * @mutant s/0x225Cu/0x025Cu/
 * @mutant s/0x02E44Au/0x02E8B4u/
 * @mutant s/copy + 0x0Au, sor1_r8(boss + 0x0Au)/copy + 0x0Au, 0u/
 * @mutant s/sor1_place_copy(boss, copy);//
 * @mutant s/!= 0u ? 3u : /== 0u ? 3u : /
 * @mutant s/== 3u ? 4u : 5u/!= 0u ? 4u : 5u/
 * @mutant s/copy + 0x80u < 0xFFD180u/copy + 0x80u <= 0xFFD180u/
 * @mutant s/copy + 0x80u < 0xFFD180u/copy + 0x80u < 0xFFD100u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_copy(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x016BC6u, call, "sor1_boss_copy", 0u)
