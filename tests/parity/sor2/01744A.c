/*
 * $01744A sor2_kind24_lurk_d3: the object in A2. Its dispatcher hands the
 * D3.B it leaves to the next handler with +$DE bit 4 set; work RAM and
 * D3.B are compared.
 * Springing ends in sound request $043D; every device read the driver
 * makes is answered, so those calls replay and the spring (facing,
 * flags, animation $30, state $2A, speeds, sound) has mutants. The
 * route's speeds +$2A and +$2E are 0 there, so one sweep sets both to
 * $10000 off the screen's left.
 *
 * @from 64700
 * @every 2
 * @sweep 20 -2048 -2048
 * @sweep 20 -2048 -2048 --set8 2A 00 --set8 2B 01 --set8 2E 00 --set8 2F 01
 * @sweep 20 -160 160 --step 4
 * @sweep 20 -640 640 --step 2 --max 32
 * @mutant s/t.dx > 0x40u)/t.dx > 0x48u)/
 * @mutant s/if (screen_x(self) >= 0) {/if (screen_x(self) >= 8) {/
 * @mutant s/(uint16_t)(t.dirs \& 1u)/(uint16_t)(~t.dirs \& 1u)/
 * @mutant s/0x2Au);/0x2Cu);/
 * @mutant s/SOUND_WAKE_18 = 0x043Du/SOUND_WAKE_18 = 0x043Eu/
 * @mutant /^uint8_t sor2_kind24_lurk_d3/,/^}/s/sor2_w32(self + OBJ_SPEED_X, 0u);//
 * @mutant /^uint8_t sor2_kind24_lurk_d3/,/^}/s/sor2_w32(self + OBJ_SPEED_Y, 0u);//
 * @mutant /^uint8_t sor2_kind24_lurk_d3/,/^}/s/clear8(self + OBJ_0A, 0x80u);//
 * @mutant /^uint8_t sor2_kind24_lurk_d3/,/^}/s/clear8(self + OBJ_FLAGS_DE, 0x01u);//
 * @mutant /^uint8_t sor2_kind24_lurk_d3/,/^}/s/set_anim(self, 0x30u);/set_anim(self, 0x32u);/
 * @mutant s/^            return sor2_target_d3(t);/            return 0u;/
 * @mutant s/^    return sor2_target_d3(t);/    return 0u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind24_lurk_d3(in->a[2]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x01744Au, call, "sor2_kind24_lurk_d3", 2u)
