/*
 * $00E752 sor2_enemies_fall: the boss in A2. Its caller reads no register it leaves; work RAM is compared.
 *
 * @every 1
 * @join-every 1
 * @mutant s/state == 6u ||/state == 4u ||/
 * @mutant s/sor2_w32(obj + OBJ_SPEED_Y, 0xFFFAC400u);//
 * @mutant s/rec += 0x18u/rec += 0x10u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemies_fall(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00E752u, call, "sor2_enemies_fall", 2u)
