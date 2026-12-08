/*
 * $008510 sor2_end_fade: the dispatcher's D6.W, D7.W and A6, which
 * $008812 keeps in work RAM ($FFFC32-$FFFC39). A replay ends at
 * $008812's first frame wait; work RAM and the port writes up to it are
 * compared.
 *
 * The sweeps make player 1, player 2 or both enter again (health 0, one
 * life), so $007E9C's D6.W and D7.W reach $008812.
 *
 * Not checked: the objects cleared and the script state set after the
 * fade (no capture starts after its frame waits).
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFEF80 00 --set8 FFEF81 00 --set8 FFEF82 00 --set8 FFEF83 01
 * @sweep FFFC22 0 0 --set8 FFF080 00 --set8 FFF081 00 --set8 FFF082 00 --set8 FFF083 01
 * @sweep FFFC22 0 0 --set8 FFEF80 00 --set8 FFEF81 00 --set8 FFEF82 00 --set8 FFEF83 01 --set8 FFF080 00 --set8 FFF081 00 --set8 FFF082 00 --set8 FFF083 01
 * @mutant s/d6 = BLANK_TILE;/d6 = 0x0781u;/
 * @mutant s/d7 = 0xFFFFu;/d7 = 0xFFFEu;/
 * @mutant s/if (sor2_end_health()) {/if (!sor2_end_health()) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)sor2_end_fade((uint16_t)in->d[6], (uint16_t)in->d[7], in->a[6], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x008510u, call, "sor2_end_fade", 0u)
