/*
 * $00839E sor2_area_end_heal: no input. $008188 reads no register it leaves; work RAM is
 * compared. The route's four calls find both players at full health
 * ($68), so the sweeps lower it: $49 (healed to $69, cut to $68), $50,
 * player 2's alone, and player 1's with its lives negative.
 *
 * @every 1
 * @from 119100
 * @sweep FFEF80 0 0 --set8 FFEF80 00 --set8 FFEF81 49 --set8 FFF080 00 --set8 FFF081 49
 * @sweep FFEF80 0 0 --set8 FFEF80 00 --set8 FFEF81 50
 * @sweep FFF080 0 0 --set8 FFF080 00 --set8 FFF081 30
 * @sweep FFEF80 0 0 --set8 FFEF80 00 --set8 FFEF81 30 --set8 FFEF82 FF
 * @mutant s/health > HEALTH_MAX/health > 0x69u/
 * @mutant s/HEAL = 0x20u/HEAL = 0x10u/
 * @mutant s/if ((sor2_r16(self + OBJ_LIVES) \& 0x8000u) != 0u) continue;//
 * @mutant s/i < 2u;/i < 1u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_area_end_heal();
    return true;
}

SOR2_PARITY_ENTRY(0x00839Eu, call, "sor2_area_end_heal", 2u)
