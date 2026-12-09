/*
 * $004B18 sor2_find_touching: $004B18: the object in A2. Its callers
 * test C and, when it is set, use the touched object in A3; both are
 * compared here, with the D3.B its last $0053EA leaves ($00D6C8's y move
 * passes it on).
 *
 * @every 60
 * @sweep 2 -96 96
 * @sweep 66 -24 24
 * @sweep 24 -64 64
 * @sweep 2 -160 160 --step 2 --or8 FFF732 40 --or8 FFF749 80 --or8 FFF7B2 40 --or8 FFF7C9 80
 * @sweep 24 -96 96 --step 2 --or8 FFF732 40 --or8 FFF749 80 --or8 FFF7B2 40 --or8 FFF7C9 80
 * @sweep 66 0 65280 --step 256 --or8 FFF732 40 --or8 FFF749 80 --or8 FFF7B2 40 --or8 FFF7C9 80
 * @sweep 2 -160 160 --step 8 --or8 48 80 --or8 FFF732 40 --or8 FFF749 80 --or8 FFF7B2 40 --or8 FFF7C9 80
 * @sweep 2 -32768 32752 --step 16 --poke 66 200 --poke 6A 200 --or8 FFF9B2 40 --or8 FFF9C9 80 --max 32
 * @mutant s/\& 0x40u) == 0u/\& 0x20u) == 0u/
 * @mutant s/TOUCH_COUNT = 6u/TOUCH_COUNT = 5u/
 * @mutant s/+ o_half + o_half)/+ o_half)/
 * @mutant s/if ((d \& 0x8000u) != 0u) {/if (0) {/
 * @mutant s/(sor2_r16(self + OBJ_X) - s_half)/(sor2_r16(self + OBJ_X) - s_half + 1u)/
 * @mutant s/if (((uint16_t)(d - limit) \& 0x8000u) != 0u) {/if ((int16_t)d < (int16_t)limit) {/
 * @mutant s/|| (sor2_r8(self + OBJ_FLAGS_48) \& 0x80u) != 0u//
 * @mutant s/? a_half : a_half \* 2u/? a_half : a_half * 3u/
 * @mutant s/        \*d3 = depth_overlap_d3(self, other);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint8_t d3 = (uint8_t)in->d[3];
    const uint32_t other = sor2_find_touching_d3(in->a[2], &d3);
    if (d3 != (uint8_t)ref->end.d[3]) return false;
    if ((ref->end.sr & 1u) == 0u) return other == 0u;
    return other != 0u && other == ref->end.a[3];
}

SOR2_PARITY_ENTRY(0x004B18u, call, "sor2_find_touching_d3", 2u)
