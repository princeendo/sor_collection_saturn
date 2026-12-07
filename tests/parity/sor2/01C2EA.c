/*
 * $01C2EA sor2_kind14_setup_state: the enemy in A2. The dispatcher reads
 * no register it leaves; work RAM and the sound requests are compared.
 * It runs the state it picks this frame, so the replay covers that state
 * too, and its shared ending $01CA04 (sor2_kind14_pair_entrance, state
 * $42). Sweeps: +$CF over every value (each way in, the knife bit 7 and
 * the high nibble), the row +$DF past 9, $FFFC6A, the camera for the
 * entrances from the sides (4, 5), and every enemy object taken (the
 * entrance finds no twin and removes self). Dropped mutants: copying 31
 * of the 32 setting bytes is equivalent (+$FF is overwritten next); the
 * D3.B the entrance hands on (|dY|) reaches only the attack test
 * ($01D56E), which no capture or sweep makes hit, so a changed D3 is
 * not seen here (cross, throw-off and drop check their D3 in their own
 * specs).
 *
 * @every 1
 * @from 16090
 * @sweep CE 0 255 --set8 CE 00 --set8 CF 00 --max 6
 * @sweep DE 0 15 --set8 DF 00 --max 16
 * @sweep FFFC6A -2 2 --step 2 --max 16
 * @sweep FFFC22 -300 300 --step 100 --set8 CE 00 --set8 CF 05 --max 8
 * @sweep FFFC22 -300 300 --step 100 --set8 CE 00 --set8 CF 06 --max 8
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 02 --or8 FFF101 02 --or8 FFF201 02 --or8 FFF301 02 --or8 FFF401 02 --or8 FFF501 02 --or8 FFF601 02 --max 8
 * @mutant s/if (row > 9u) row = 9u;/if (row > 8u) row = 8u;/
 * @mutant s/sor2_data(SETTINGS + (uint32_t)row \* 32u, 32u)/sor2_data(SETTINGS + (uint32_t)row * 32u + 1u, 32u)/
 * @mutant s/sor2_r16(PLAYERS) >> 1/sor2_r16(PLAYERS) >> 2/
 * @mutant s/(setup \& 0x000Fu) == 0x0007u/(setup \& 0x000Fu) == 0x0006u/
 * @mutant s/(setup \& 0x00F0u) >> 4/(setup \& 0x00F0u) >> 3/
 * @mutant s/+ 0x00100000u);/+ 0x00080000u);/
 * @mutant s/- 0x00500000u);/- 0x00400000u);/
 * @mutant s/if ((cf \& 0x80u) != 0u) sor2_enemy_take_knife(self);//
 * @mutant s/case 1u: pair_in(self, 0u)/case 1u: pair_in(self, 1u)/
 * @mutant s/case 3u: pair_in(self, 2u)/case 3u: pair_in(self, 3u)/
 * @mutant s/        sor2_enemy_take_pipe(self);//
 * @mutant s/case 5u: pair_in(self, 4u)/case 5u: pair_in(self, 5u)/
 * @mutant s/enter(self, 0x0020u, 0x0020u)/enter(self, 0x0020u, 0x0022u)/
 * @mutant s/sor2_w32(self + OBJ_SPEED_5E, 0xFFE80000u);/sor2_w32(self + OBJ_SPEED_5E, 0xFFF00000u);/
 * @mutant s/(how - 0x0Au) \* 2u), (uint16_t)(0x001Au/(how - 0x0Au) * 2u), (uint16_t)(0x0018u/
 * @mutant s/    case 0x0Cu://
 * @mutant s/entry_x(0xFFB00000u)/entry_x(0xFFA00000u)/
 * @mutant s/return ((v >> 16) | (v << 16)) + offset;/return (v << 16) + offset;/
 * @mutant s/0u - own_speed(self));/own_speed(self));/
 * @mutant s/if (!slot.found) {/if (0) {/
 * @mutant s/sor2_w8(self + OBJ_SPLIT, 0xFFu);/sor2_w8(self + OBJ_SPLIT, 0x01u);/
 * @mutant s/clr8(twin + OBJ_HIT, 0x80u);//
 * @mutant s/sor2_w16(self + OBJ_ANIM_C8, sor2_r16(self + OBJ_ANIM));//
 * @mutant s/0xFFA00000u);/0xFFB00000u);/
 * @mutant s/0xFFFEu) | left)/0xFFFEu))/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_setup_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01C2EAu, call, "sor2_kind14_setup_state", 2u)
