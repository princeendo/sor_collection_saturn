/*
 * $002EF2 sor1_state_set_kept: the player A0, the state D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 30 02 --set8 58 FF --set8 5A 01 --set8 5B 09 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 30 02 --set8 58 FD --set8 5A 01 --set8 5B 09 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 30 04 --set8 58 FF --set8 5A 01 --set8 5B 09 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 30 00 --set8 58 02 --set8 5A 01 --set8 5B 09 --setreg D0 3
 * @sweep FFFF00 0 0 --set8 30 0C --set8 58 00 --set8 5A 01 --set8 5B 09 --setreg D0 C
 * @sweep FFFF00 0 0 --set8 30 02 --set8 58 02 --set8 5A 03 --set8 5B 09 --setreg D0 6
 * @mutant s/0x30u) == state) return;/0x30u) == 0xFFu) return;/
 * @mutant s/sor1_state_set(player, state);/sor1_state_set(player, 0u);/
 * @mutant s/(flags & 2u) == 0u) return;/(flags \& 2u) != 0u) return;/
 * @mutant s/flags & 0xFDu/flags/
 * @mutant s/player + 0x5Au));/player + 0x5Bu));/
 * @mutant s/0x0Du, sor1_r8(player + 0x5Bu)/0x0Du, sor1_r8(player + 0x5Au)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_set_kept(in->a[0], (uint8_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002EF2u, call, "sor1_state_set_kept", 0u)
