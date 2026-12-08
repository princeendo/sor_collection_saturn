/*
 * $00B3A6 sor2_forward_special_skate: Skate's forward special (player
 * state $28 of kind 6), the player in A2, the dispatcher's D3.B (for
 * $004CBE's $0048E6) and its buttons D7.W (Left and Right held steer it).
 * Its callers ($00B47A, $00B516) read no register it leaves; work RAM and
 * the port writes are compared. No recorded route runs it, so the route
 * forward-special-skate (Skate in Stage 1, A with Left or Right held eight
 * times, then Left, Right or nothing held) does; sweeps add the hit-stop,
 * the animation's end, frame $0A, the buttons and the height's speed.
 *
 * @route forward-special-skate
 * @every 1
 * @from 1900
 * @sweep FFFC22 0 0 --set8 4A 02 --max 32
 * @sweep FFFC22 0 0 --set8 4A 00 --or8 1E 01 --max 32
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 18 00 --set8 19 0A --max 32
 * @sweep FFFC22 0 0 --set8 4A 00 --setreg D7 0400 --max 512
 * @sweep FFFC22 0 0 --set8 4A 00 --setreg D7 0800 --max 512
 * @sweep FFFC22 0 0 --set8 4A 00 --setreg D7 0C00 --max 512
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 0F 4A --setreg D7 0400 --max 512
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 0F 4A --setreg D7 0800 --max 512
 * @sweep 2E -2 2 --set8 4A 00 --max 64
 * @sweep 5E -2 2 --set8 4A 00 --max 64
 * @mutant s/(uint8_t)(n - 1u)/(uint8_t)(n - 2u)/
 * @mutant s/OBJ_HEALTH) - 8u/OBJ_HEALTH) - 7u/
 * @mutant s/OBJ_FRAME) == 0x0Au) return;/OBJ_FRAME) == 0x0Bu) return;/
 * @mutant s/vz + 0x8000u/vz + 0x4000u/
 * @mutant s/OBJ_HEIGHT) + vz)/OBJ_HEIGHT) - vz)/
 * @mutant s/if ((next \& 0x80000000u) != 0u) return;//
 * @mutant s/OBJ_FLAGS_49) | 0x80u/OBJ_FLAGS_49) | 0x40u/
 * @mutant s/OBJ_HEIGHT) \& 0x80000000u) == 0u/OBJ_HEIGHT) \& 0x80000000u) != 0u/
 * @mutant s/uint16_t step = 4u;/uint16_t step = 3u;/
 * @mutant s/BTN_LEFT) != 0u) step = 2u;/BTN_LEFT) != 0u) step = 6u;/
 * @mutant s/BTN_RIGHT) != 0u) step = 6u;/BTN_RIGHT) != 0u) step = 2u;/
 * @mutant s/BTN_LEFT) != 0u) step = 6u;/BTN_LEFT) != 0u) step = 4u;/
 * @mutant s/BTN_RIGHT) != 0u) step = 2u;/BTN_RIGHT) != 0u) step = 4u;/
 * @mutant s/OBJ_SPEED_X, (uint16_t)(vx + step)/OBJ_SPEED_X, (uint16_t)(vx - step)/
 * @mutant s/    sor2_hit_test(self, d3);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_forward_special_skate(in->a[2], (uint8_t)in->d[3], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B3A6u, call, "sor2_forward_special_skate", 2u)
