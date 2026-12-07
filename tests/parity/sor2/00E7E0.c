/*
 * $00E7E0 sor2_enemy_defeated: the enemy in A2. Its dispatcher reads no
 * register it leaves; work RAM is compared. A boss's sound $020B polls
 * the Z80 bus in the driver; those captures replay like the rest, up to
 * the frame wait ($001A5E) that follows, where the replay stops. The
 * sweeps make the enemy a boss (+$DE bit 2), already seen (bit 5) or
 * not, and kind $32.
 *
 * @every 64
 * @sweep FFFC22 0 0 --or8 DE 04 --max 32
 * @sweep FFFC22 0 0 --or8 DE 24 --max 32
 * @sweep FFFC22 0 0 --set8 0C 00 --set8 0D 32 --max 32
 * @mutant s/(uint8_t)(wait - 1u)/(uint8_t)(wait - 2u)/
 * @mutant s/sor2_w16(self + OBJ_3A, 0x3Cu);/sor2_w16(self + OBJ_3A, 0x3Du);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 8u);/sor2_w16(self + OBJ_STATE, 6u);/
 * @mutant s/sor2_w32(self + OBJ_SPEED_Y, 0xFFFE4000u);/sor2_w32(self + OBJ_SPEED_Y, 0xFFFE0000u);/
 * @mutant s/sor2_sound_request(0x020Bu);/sor2_sound_request(0x020Cu);/
 * @mutant s/sor2_w8(NO_INPUT, 0xFFu);//
 * @mutant s/if (!seen) {/if (1) {/
 * @mutant s/if (!kind32) sor2_enemies_fall(self);//
 * @mutant s/    or8(self + OBJ_DE, 0x20u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_defeated(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00E7E0u, call, "sor2_enemy_defeated", 2u)
