/*
 * $00C2B6 sor2_player_knocked_down: the player in A2, the buttons in
 * D7.W. Its callers (the dispatchers $00B44E and $00B4CC) read no
 * register it leaves; work RAM and the sound requests are compared,
 * those that read the Z80 or YM bus too (2026-12-07): the landings'
 * sounds ($0422, $0426) and what follows them have mutants.
 *
 * The sweeps force: the wait +$4A; bouncing (+$48 bit 2) in the air and
 * landing; down (bit 3) with and without the end of the animation; a
 * thrown landing (height and Y speed 0, +$48 bit 7) with the damage
 * against the health, the hitter +$8A around $FFF000, in the duel, and
 * the break fall (bit 6 with D7 bits 8 and 13, or one of them).
 *
 * @every 42
 * @sweep FFFC22 0 0 --set8 4A 03
 * @sweep 5E -2 1 --set8 5E 00 --set8 5F 00 --set8 48 04 --set8 2E 00 --set8 2F 00 --or8 1E 01
 * @sweep 2E -2 1 --set8 2E 00 --set8 2F 00 --set8 5E FF --set8 5F FF --set8 48 04
 * @sweep FFFC18 0 2 --set8 FFFC18 00 --set8 FFFC19 00 --or8 1E 01 --set8 48 08
 * @sweep FFFC22 0 0 --or8 1E 01 --set8 48 08
 * @sweep 80 0 64 --step 8 --set8 80 00 --set8 81 00 --set8 8E 00 --set8 8F 20 --set8 48 80 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00
 * @sweep 8C -4 4 --set8 8A FF --set8 8B FF --set8 8C F0 --set8 8D 00 --set8 80 00 --set8 81 30 --set8 8E 00 --set8 8F 40 --set8 48 80 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00
 * @sweep 8C -4 4 --set8 8A FF --set8 8B FF --set8 8C F0 --set8 8D 00 --set8 80 00 --set8 81 30 --set8 8E 00 --set8 8F 40 --set8 48 80 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00 --set8 FFFC18 00 --set8 FFFC19 02
 * @sweep FFFC22 0 0 --set8 48 C0 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00 --setreg D7 2100
 * @sweep FFFC22 0 0 --set8 48 C0 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00 --setreg D7 2000
 * @sweep FFFC22 0 0 --set8 48 C0 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00 --setreg D7 0100
 * @sweep FFFC22 0 0 --set8 48 80 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00 --setreg D7 2100
 * @sweep 92 -4 4 --set8 92 00 --set8 93 00 --set8 48 00 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00
 * @sweep 92 -4 4 --set8 92 00 --set8 93 00 --set8 48 80 --set8 5E FF --set8 5F 00 --set8 2E 00 --set8 2F 00
 * @mutant s/(uint8_t)(wait - 1u)/(uint8_t)(wait - 2u)/
 * @mutant s/if ((f48 \& 0x04u) != 0u) {/if ((f48 \& 0x02u) != 0u) {/
 * @mutant s/(uint16_t)(x - d) : (uint16_t)(x + d)/(uint16_t)(x + d) : (uint16_t)(x - d)/
 * @mutant s/set_anim(self, 0x18u)/set_anim(self, 0x1Au)/
 * @mutant s/set_bit8(self + OBJ_FLAGS_48, 0x08u)/set_bit8(self + OBJ_FLAGS_48, 0x10u)/
 * @mutant s/(buttons \& 0x2000u)/(buttons \& 0x1000u)/
 * @mutant s/(buttons \& 0x0100u)/(buttons \& 0x0200u)/
 * @mutant s/damage >> 2/damage >> 1/
 * @mutant s/<= PLAYER2/< PLAYER2/
 * @mutant s/if (health <= damage)/if (health < damage)/
 * @mutant s/0x1509u/0x1508u/
 * @mutant s/0xFFFE4000u/0xFFFE0000u/
 * @mutant s/0x1Eu : 0x3Cu/0x3Cu : 0x3Cu/
 * @mutant s/SHAKE, 0x1Fu/SHAKE, 0x1Eu/
 * @mutant s/OBJ_92) >> 1)/OBJ_92) >> 2)/
 * @mutant s/(int16_t)sor2_r16(self + OBJ_92) >> 1/sor2_r16(self + OBJ_92) >> 1/
 * @mutant s/if ((sor2_r8(self + OBJ_FLAGS_48) \& 0x80u) != 0u) sor2_thrown_hit(self);/sor2_thrown_hit(self);/
 * @mutant s/if ((thrown \& 0x40u) != 0u \&\& /if (/
 * @mutant s/if ((int16_t)sor2_r16(self + OBJ_HEIGHT) < 0) {/if ((int16_t)sor2_r16(self + OBJ_HEIGHT) <= 0) {/
 * @mutant s/if ((sor2_r8(self + OBJ_1E) \& 0x01u) != 0u) get_up(self);/get_up(self);/
 * @mutant s/^            sor2_sound_request(0x0422u);/            sor2_sound_request(0x0423u);/
 * @mutant s/sor2_sound_request(0x0426u);/sor2_sound_request(0x0427u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 6u);/sor2_w16(self + OBJ_STATE, 7u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_knocked_down(in->a[2], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x00C2B6u, call, "sor2_player_knocked_down", 2u)
