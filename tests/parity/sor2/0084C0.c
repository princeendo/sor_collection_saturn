/*
 * $0084C0 sor2_end_health: both players. Its callers pass D6.W and D7.W
 * on to $008812: $0780 and $FFFF when a player entered again
 * ($007E9C), else unchanged; compared here. Work RAM and the port
 * writes are compared.
 *
 * The sweeps force each player's health from $5E to $68 and from -1 to
 * 0 (with a life left), and lives below 0. Health + 8 = $68 exactly
 * writes $68 either way, so the cap's mutant moves the limit to $69.
 *
 * @every 1
 * @sweep FFEF80 94 104 --set8 FFEF80 00 --set8 FFEF81 00
 * @sweep FFF080 94 104 --set8 FFF080 00 --set8 FFF081 00
 * @sweep FFEF80 -1 0 --set8 FFEF80 00 --set8 FFEF81 00 --set8 FFEF82 00 --set8 FFEF83 01
 * @sweep FFF080 -1 0 --set8 FFF080 00 --set8 FFF081 00 --set8 FFF082 00 --set8 FFF083 01
 * @sweep FFEF82 -2 0 --set8 FFEF82 00 --set8 FFEF83 00 --set8 FFEF80 00 --set8 FFEF81 10
 * @sweep FFF082 -2 0 --set8 FFF082 00 --set8 FFF083 00 --set8 FFF080 00 --set8 FFF081 10
 * @mutant s/OBJ_HEALTH) + HEALTH_STEP);/OBJ_HEALTH) + 7u);/
 * @mutant s/if (health > HEALTH_FULL)/if (health > 0x69u)/
 * @mutant s/if (health > HEALTH_FULL) sor2_w16(self + OBJ_HEALTH, HEALTH_FULL);/if (health > HEALTH_FULL) sor2_w16(self + OBJ_HEALTH, 0x67u);/
 * @mutant s/OBJ_LIVES) < 0) return false;/OBJ_LIVES) <= 0) return false;/
 * @mutant s/const bool p2 = top_up(PLAYER2);/const bool p2 = false;/
 * @mutant s/return life == SOR2_LIFE_USED;/return false;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const bool entered = sor2_end_health();
    const uint16_t d6 = entered ? 0x0780u : (uint16_t)in->d[6];
    const uint16_t d7 = entered ? 0xFFFFu : (uint16_t)in->d[7];
    return (uint16_t)ref->end.d[6] == d6 && (uint16_t)ref->end.d[7] == d7;
}

SOR2_PARITY_ENTRY(0x0084C0u, call, "sor2_end_health", 0u)
