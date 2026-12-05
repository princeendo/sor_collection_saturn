/*
 * $00E526 sor2_enemies_knock_all: no arguments. Its caller reads no register it leaves; work RAM is compared.
 *
 * @every 1
 * @join-every 1
 * @sweep FFF100 0 22 --set8 FFF100 00 --set8 FFF101 00 --set8 FFF1DE 00 --set8 FFF19B 00
 * @sweep FFF100 2 2 --set8 FFF100 00 --set8 FFF101 00 --set8 FFF1DE 00 --set8 FFF19B 02
 * @mutant s/state >= 6u \&\& state <= 0x14u/state >= 6u \&\& state <= 0x12u/
 * @mutant s/sor2_w32(obj + OBJ_SPEED_Y, 0xFFFD0000u);/sor2_w32(obj + OBJ_SPEED_Y, 0xFFFE0000u);/
 * @mutant s/(sor2_r8(obj + OBJ_9B) \& 0x01u) != 0u/(sor2_r8(obj + OBJ_9B) \& 0x02u) != 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_enemies_knock_all();
    return true;
}

SOR2_PARITY_ENTRY(0x00E526u, call, "sor2_enemies_knock_all", 2u)
