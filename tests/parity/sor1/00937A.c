/*
 * $00937A sor1_enemy_start: the enemy A0; Z set when it does not appear or finds no player.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 60 --set8 FFD940 00 --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 21 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 60 --set8 FFD940 00 --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 22 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 60 --set8 FFD940 00 --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 03 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 23 --set8 FFD910 01 --set8 FFD911 F0 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 60 --set8 FFD940 00 --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 03 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 24 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 60 --set8 FFD940 00 --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 25 --set8 FFD910 04 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 60 --set8 FFD940 00 --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 60 --set8 FFD940 80 --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD910 01 --set8 FFD911 01 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 60 --set8 FFD940 80 --set8 FFD901 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF18 01 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --setreg A0 FFFFD900
 * @mutant s/if (!sor1_appear(enemy)) return false;/(void)sor1_appear(enemy);/
 * @mutant s/if (!sor1_appear(enemy)) return false;/if (!sor1_appear(enemy)) return true;/
 * @mutant s/next_0(enemy, animations, tile)/next_0(enemy, animations, 0u)/
 * @mutant s/return sor1_aim(enemy);/(void)sor1_aim(enemy); return true;/
 * @mutant s/return sor1_aim(enemy);/return true;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_enemy_start(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00937Au, call, "sor1_enemy_start", 0u)
