/*
 * $020442 sor2_kind50_run_state: the enemy in A2. The dispatcher reads no register it leaves;
 * work RAM and the sound request are compared. The route's eight calls
 * run on, with the nearest player $13 to $3B away in X, so the sweeps
 * move the enemy across X (dY 0, and dY 9), and one sets the count +$D0
 * to 1. The attack's sound $022D polls the Z80 bus in the driver; it
 * replays like the rest, so the attack (+$AA, animation $3C, state $38,
 * the sound) has mutants, as have its tests.
 *
 * @every 1
 * @from 125400
 * @route 2p-ms-air
 * @sweep 20 0 96
 * @sweep 20 0 96 --poke 24 9
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01
 * @mutant s/t.dx <= 0x005Au/t.dx <= 0x0059u/
 * @mutant s/t.dx > 0x006Eu/t.dx > 0x006Fu/
 * @mutant s/t.dy > 0x0008u/t.dy > 0x0009u/
 * @mutant s/0xFFFF8000u/0xFFFF7000u/
 * @mutant s/0u - sor2_r32(self + OBJ_MOVE_X)/sor2_r32(self + OBJ_MOVE_X)/
 * @mutant s/sor2_w32(self + OBJ_ACCEL_X, 0xFFFF4000u);/sor2_w32(self + OBJ_ACCEL_X, 0xFFFF5000u);/
 * @mutant s/set_anim(self, 0x003Cu);/set_anim(self, 0x003Eu);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0038u);/sor2_w16(self + OBJ_STATE, 0x003Au);/
 * @mutant s/sor2_sound_request(0x022Du);/sor2_sound_request(0x022Eu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind50_run_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x020442u, call, "sor2_kind50_run_state", 2u)
