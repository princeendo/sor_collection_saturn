/*
 * $001DAE sor2_enemy_bars: no register input. Its callers ($005E10, $007696 and
 * others) read none of the registers it leaves; work RAM and the port
 * writes (from $001DCC and $001CE8) are compared.
 *
 * @every 225
 * @mutant s/0x51B20003u/0x51B00003u/
 * @mutant s/0x87F8u/0x87F0u/
 * @mutant s/sor2_enemy_bar(PLAYER1, /sor2_enemy_bar(PLAYER2, /
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_enemy_bars();
    return true;
}

SOR2_PARITY_ENTRY(0x001DAEu, call, "sor2_enemy_bars", 3u)
