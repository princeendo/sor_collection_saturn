/*
 * $01744A sor2_kind24_lurk: the object in A2. Its dispatcher reads no register it leaves; work RAM is compared.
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
 * @mutant /^void sor2_kind24_lurk/,/^}/s/sor2_w32(self + OBJ_SPEED_X, 0u);//
 * @mutant /^void sor2_kind24_lurk/,/^}/s/sor2_w32(self + OBJ_SPEED_Y, 0u);//
 * @mutant /^void sor2_kind24_lurk/,/^}/s/clear8(self + OBJ_0A, 0x80u);//
 * @mutant /^void sor2_kind24_lurk/,/^}/s/clear8(self + OBJ_FLAGS_DE, 0x01u);//
 * @mutant /^void sor2_kind24_lurk/,/^}/s/set_anim(self, 0x30u);/set_anim(self, 0x32u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_lurk(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01744Au, call, "sor2_kind24_lurk", 2u)
