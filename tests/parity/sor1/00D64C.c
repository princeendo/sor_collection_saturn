/*
 * $00D64C sor1_enemy_arm: the enemy A0, the type D0; Z set when one was free.
 *
 * @sweep FFFF00 0 0 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 01 --set8 FFCB00 01 --set8 FFCB80 01 --set8 FFCC00 01 --set8 FFCC80 01 --setreg A0 FFFFD900 --setreg D0 26
 * @sweep FFFF00 0 0 --set8 FFC900 00 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 C9 --set8 FFFB25 00 --set8 FFFB26 C9 --set8 FFFB27 00 --set8 FFFB28 00 --set8 FFFB29 00 --set8 FFFB2A 00 --set8 FFFB2B 00 --set8 FFFB2C 00 --set8 FFFB2D 00 --setreg A0 FFFFD900 --setreg D0 26
 * @sweep FFFF00 0 0 --set8 FFC900 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 C9 --set8 FFFB25 00 --set8 FFFB26 C9 --set8 FFFB27 00 --set8 FFFB28 00 --set8 FFFB29 00 --set8 FFFB2A 00 --set8 FFFB2B 00 --set8 FFFB2C 00 --set8 FFFB2D 00 --setreg A0 FFFFD900 --setreg D0 26
 * @sweep FFFF00 0 0 --set8 FFC900 01 --set8 FFC980 00 --setreg A0 FFFFD900 --setreg D0 26
 * @mutant s/enemy, 0x22u/enemy, 0x23u/
 * @mutant s/0x40u, 0u/0x40u, 1u/
 * @mutant s/0x30u, 0x0100u);$/0x30u, 0x0200u);/
 * @mutant s/^    sor1_list_leave(made);//
 * @mutant s/if (sor1_r16(0xFFFB22u) != 0u) sor1_list_leave/if (false) sor1_list_leave/
 * @mutant s/if (sor1_r16(0xFFFB22u) != 0u) sor1_list_leave/sor1_list_leave/
 * @mutant s/sor1_w8(made, type)/sor1_w8(made, 0u)/
 * @mutant s/made + 1u) | 8u/made + 1u) | 0u/
 * @mutant s/0x51u, 1u/0x51u, 0u/
 * @mutant s/0x48u) | 8u/0x48u) | 0u/
 * @mutant s/0x6Au, (uint16_t)made/0x6Au, 0u/
 * @mutant s/0x52u, (uint16_t)enemy/0x52u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_enemy_arm(in->a[0], (uint8_t)in->d[0]) == ((ref->end.sr & 4u) != 0u);
}

SOR1_PARITY_ENTRY(0x00D64Cu, call, "sor1_enemy_arm", 0u)
