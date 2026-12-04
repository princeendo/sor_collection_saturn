/*
 * $00BC80 sor2_player_timer_out: the player in A2. Its callers (the
 * dispatchers $00B44E and $00B4CC) read no register it leaves; work RAM,
 * the VDP port writes and the sound requests are compared.
 *
 * The sweeps force: landed or not (+$48 bit 2), the end of the
 * animation (+$1E bit 0), and the height +$5E and Y speed +$2E around 0
 * (the landing).
 *
 * @every 1
 * @unreplayable
 * @sweep FFFC22 0 0 --or8 48 04
 * @sweep FFFC22 0 0 --or8 1E 01
 * @sweep 5E -2 1 --set8 5E 00 --set8 5F 00 --set8 48 00 --or8 1E 01
 * @sweep 2E -2 1 --set8 2E 00 --set8 2F 00 --set8 5E 00 --set8 5F 00 --set8 48 00
 * @mutant s/TIMER_BCD, 0x9900u/TIMER_BCD, 0x9800u/
 * @mutant s/TIMER_FRAMES, 0u/TIMER_FRAMES, 1u/
 * @mutant s/if ((int32_t)speed < 0 || /if (/
 * @mutant s/(int32_t)sor2_r32(self + OBJ_HEIGHT) < 0) return;/false) return;/
 * @mutant s/set_anim(self, 0x1Eu)/set_anim(self, 0x1Cu)/
 * @mutant s/sor2_w16(self + OBJ_50, 0x78u)/sor2_w16(self + OBJ_50, 0x3Cu)/
 * @mutant s/+ 0x00004000u/+ 0x00008000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_timer_out(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00BC80u, call, "sor2_player_timer_out", 2u)
