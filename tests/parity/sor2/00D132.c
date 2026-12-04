/*
 * $00D132 sor2_follow_throw_by_anim: the thrown object in A2. Its
 * callers ($00B47A, $00B516) read no register it leaves; work RAM is
 * compared.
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
 * @sweep 18 -2 1 --or8 48 3F
 * @sweep FFEF5E -4 4 --set8 0E 00 --set8 0F 2C --set8 8A 00 --set8 8B FF --set8 8C EF --set8 8D 00
 * @mutant s/if (sor2_r16(self + OBJ_FRAME_TIMER) == 1u) frame/if (0) frame/
 * @mutant s/(uint16_t)(frame << 3)/(uint16_t)(frame << 2)/
 * @mutant s/\& 1u) \* 2u + step)/\& 1u) * 4u + step)/
 * @mutant s/sor2_w16(self + OBJ_HEIGHT, rd16(at + 4u));/sor2_w16(self + OBJ_HEIGHT, rd16(at + 2u));/
 * @mutant s/if (step == last) release/if (step == last + 8u) release/
 * @mutant s/sor2_w16(self + OBJ_THROW_X, 0u);//
 * @mutant s/\& 0x80u));$/\& 0x81u));/
 * @mutant s/OBJ_STATE, 0x0Au)/OBJ_STATE, 0x0Bu)/
 * @mutant s/OBJ_KIND) \* 4u/OBJ_KIND) * 2u/
 * @mutant s/if (speed != 0u) sor2_w8/if (speed == 0u) sor2_w8/
 * @mutant s/rd16(at + 6u)/rd16(at + 4u)/
 * @mutant s/anim == ANIM_THROW_2A/anim == 0x28u/
 * @mutant s/ANIM_THROW_2C = 0x2Cu/ANIM_THROW_2C = 0x2Eu/
 * @mutant s/FLIGHT_2C = 0x00D550u/FLIGHT_2C = 0x00D558u/
 * @mutant s/ + rd16(thrower + OBJ_HEIGHT)//
 * @mutant s/FLIGHT_BY_KIND = 0x00D460u/FLIGHT_BY_KIND = 0x00D558u/
 * @mutant s/flight = FLIGHT;/flight = FLIGHT_2C;/
 * @mutant s/sor2_thrown_hit(self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_follow_throw_by_anim(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00D132u, call, "sor2_follow_throw_by_anim", 2u)
