/*
 * $00D356 sor2_follow_throw: the thrown object in A2. Its callers
 * ($00B47A, $00B516) read no register it leaves; work RAM is compared.
 *
 * @every 1
 * @sweep 18 -2 1
 * @sweep 16 -2 2
 * @sweep 0E -4 4
 * @sweep 18 -2 2 --set8 0E 00 --set8 0F 2C
 * @sweep 18 -2 2 --set8 0E 00 --set8 0F 2A
 * @sweep 18 -2 2 --set8 8A 00 --set8 8B FF --set8 8C EF --set8 8D 00
 * @sweep FFEF0C 0 6 --step 2 --set8 8A 00 --set8 8B FF --set8 8C EF --set8 8D 00
 * @sweep 18 -1 1 --or8 49 80
 * @mutant s/if (sor2_r16(self + OBJ_FRAME_TIMER) == 1u) frame/if (0) frame/
 * @mutant s/(uint16_t)(frame << 3)/(uint16_t)(frame << 2)/
 * @mutant s/\& 1u) \* 2u + step)/\& 1u) * 4u + step)/
 * @mutant s/sor2_w16(self + OBJ_HEIGHT, rd16(at + 4u));/sor2_w16(self + OBJ_HEIGHT, rd16(at + 2u));/
 * @mutant s/if (step == last) release/if (step == last + 8u) release/
 * @mutant s/sor2_w16(self + OBJ_X, sor2_r16(self + OBJ_THROW_X));//
 * @mutant s/OBJ_STATE, 0x0Au)/OBJ_STATE, 0x0Bu)/
 * @mutant s/OBJ_KIND) \* 4u/OBJ_KIND) * 2u/
 * @mutant s/if (speed != 0u) sor2_w8/if (speed == 0u) sor2_w8/
 * @mutant s/rd16(at + 6u)/rd16(at + 4u)/
 * @mutant s/OFFSETS_FLIP = 0x00D3E8u/OFFSETS_FLIP = 0x00D3EAu/
 * @mutant s/if (step == last) release(self, thrower, FLIGHT);/if (step == last) release(self, thrower, FLIGHT_2C);/
 * @mutant s/sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) \& ~0x80u));//
 * @mutant s/sor2_thrown_hit(self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_follow_throw(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00D356u, call, "sor2_follow_throw", 2u)
