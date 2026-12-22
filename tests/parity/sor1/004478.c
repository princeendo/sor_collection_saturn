/*
 * $004478 sor1_player_blows: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFB830 04 --set8 FFB8B0 04 --set8 FFFA20 00 --set8 FFFF18 03 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB864 00 --set8 FFB866 02 --set8 FFB868 00 --set8 FFB86A 02 --set8 FFB86C 00 --set8 FFB86E 02 --set8 FFB8E4 00 --set8 FFB8E6 02 --set8 FFB8E8 00 --set8 FFB8EA 02 --set8 FFB8EC 00 --set8 FFB8EE 02
 * @sweep FFFF00 0 0 --set8 FFB830 04 --set8 FFB8B0 04 --set8 FFFA20 01 --set8 FFFF18 03 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB864 00 --set8 FFB866 02 --set8 FFB868 00 --set8 FFB86A 02 --set8 FFB86C 00 --set8 FFB86E 02 --set8 FFB8E4 00 --set8 FFB8E6 02 --set8 FFB8E8 00 --set8 FFB8EA 02 --set8 FFB8EC 00 --set8 FFB8EE 02
 * @sweep FFFF00 0 0 --set8 FFB830 10 --set8 FFB8B0 04 --set8 FFFA20 00 --set8 FFFF18 03 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFB864 00 --set8 FFB866 02 --set8 FFB868 00 --set8 FFB86A 02 --set8 FFB86C 00 --set8 FFB86E 02 --set8 FFB8E4 00 --set8 FFB8E6 02 --set8 FFB8E8 00 --set8 FFB8EA 02 --set8 FFB8EC 00 --set8 FFB8EE 02
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFFF18 03 --set8 FFFA20 00 --set8 FFB830 04 --set8 FFB8B0 04 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFFF18 03 --set8 FFFA20 00 --set8 FFB830 04 --set8 FFB8B0 04 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 02 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFFF18 03 --set8 FFFA20 00 --set8 FFB830 04 --set8 FFB8B0 04 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 02 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFFF18 03 --set8 FFFA20 00 --set8 FFB830 04 --set8 FFB8B0 04 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 02 --set8 FFB8D9 00 --set8 FFFF18 03 --set8 FFFA20 00 --set8 FFB830 04 --set8 FFB8B0 04 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 02 --set8 FFFF18 03 --set8 FFFA20 00 --set8 FFB830 04 --set8 FFB8B0 04 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFFF18 01 --set8 FFFA20 00 --set8 FFB830 04 --set8 FFB8B0 04 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFFF18 03 --set8 FFFA20 00 --set8 FFB830 00 --set8 FFB8B0 04 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFFF18 03 --set8 FFFA20 00 --set8 FFB830 04 --set8 FFB8B0 00 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFFF18 03 --set8 FFFA20 00 --set8 FFB830 62 --set8 FFB8B0 04 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFFF18 03 --set8 FFFA20 00 --set8 FFB830 04 --set8 FFB8B0 62 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB84B 00 --set8 FFB8CB 00 --set8 FFB859 00 --set8 FFB8D9 00 --set8 FFFF18 03 --set8 FFFA20 03 --set8 FFB830 60 --set8 FFB8B0 04 --set8 FFB834 00 --set8 FFB8B4 00 --set8 FFB809 20 --set8 FFB889 22
 * @mutant s/if (sor1_r16(0xFFFA1Au) != 0u) return;//
 * @mutant s/(sor1_r8(one + 0x4Bu) | /(/
 * @mutant s/ | sor1_r8(two + 0x4Bu)//
 * @mutant s/ | sor1_r8(one + 0x59u)//
 * @mutant s/ | sor1_r8(two + 0x59u)//
 * @mutant s/!= 3u) return/== 0u) return/
 * @mutant s/if (move == 0u) return;//
 * @mutant s/if (other_move == 0u) return;//
 * @mutant s/one + 0x30u) >> 1), 1u)\[0\] \& 0x7Fu/one + 0x30u) >> 1), 1u)[0]/
 * @mutant s/two + 0x30u) >> 1), 1u)\[0\] \& 0x7Fu/two + 0x30u) >> 1), 1u)[0]/
 * @mutant s/if ((turn \& 1u) != 0u)/if ((turn \& 1u) == 0u)/
 * @mutant s/turn ^ 1u/turn | 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    (void)in;
    sor1_player_blows();
    return true;
}

SOR1_PARITY_ENTRY(0x004478u, call, "sor1_player_blows", 0u)
