/*
 * $00513A sor2_thrown_hit: the thrown object in A2. Its callers
 * ($00D132, $00D356, $00EC9E, $00ED46) read no register it leaves; work
 * RAM is compared.
 *
 * Every hit on one of the six small objects ends in sound request $0203;
 * those captures replay and are compared since parity answers every
 * device read (2026-12-07), and the small-object loop has its own
 * mutants. Dropping the "other == self" test is equivalent: self
 * never passes its own height test (dy - tall is 0, not negative).
 *
 * @every 5
 * @sweep 2 -64 64 --step 2 --poke 6A 200
 * @sweep 6 -64 64 --step 2 --poke 6A 200
 * @sweep 2 -64 64 --step 4 --poke 6A 200 --set8 00 00 --set8 01 0A
 * @sweep 2 -64 64 --step 2 --poke 6A 200 --set8 FFEF0C 00 --set8 FFEF0D 00 --set8 FFF00C 00 --set8 FFF00D 00
 * @sweep 2 -96 96 --step 2 --poke 6A 200 --set8 8A FF --set8 8B FF --set8 8C EF --set8 8D 00
 * @sweep 2 -96 96 --step 2 --poke 6A 200 --set8 8A FF --set8 8B FF --set8 8C F0 --set8 8D 00
 * @sweep 2 -96 96 --step 2 --poke 6A 200 --or8 FFF151 10 --or8 FFF251 10 --or8 FFF351 10 --or8 FFF451 10 --or8 FFF551 10 --or8 FFF651 10
 * @mutant s/sor2_r32(self + OBJ_HELD_BY) == other) {/0) {/
 * @mutant s/sor2_r16(other + OBJ_TIMER_50) != 0u ||/0 ||/
 * @mutant s/if ((dx \& 0x8000u) != 0u || /if (/
 * @mutant s/((uint16_t)(dx - (uint16_t)(half + half)) \& 0x8000u) == 0u/((uint16_t)(dx - half) \& 0x8000u) == 0u/
 * @mutant s/if ((dy \& 0x8000u) != 0u || /if (/
 * @mutant s/((uint16_t)(dy - tall) \& 0x8000u) == 0u/((uint16_t)(dy - tall - tall) \& 0x8000u) == 0u/
 * @mutant s/(uint8_t)(f | 0x44u)/(uint8_t)(f | 0x04u)/
 * @mutant s/== 0u ? 0x20u : 0x10u/== 0u ? 0x10u : 0x10u/
 * @mutant s/if (sor2_r16(self + OBJ_STATE) == 0x0Au) {/if (sor2_r16(self + OBJ_STATE) != 0x0Au) {/
 * @mutant s/sor2_sound_request(SOUND_THROWN_HIT);//
 * @mutant s/sor2_w32(other + OBJ_HELD_BY, sor2_r32(self + OBJ_HELD_BY));//
 * @mutant s/if ((sor2_r8(self + OBJ_FACING) \& 0x01u) == 0u) f |= 0x01u;/if ((sor2_r8(self + OBJ_FACING) \& 0x01u) != 0u) f |= 0x01u;/
 * @mutant s/if ((d \& 0x8000u) != 0u) continue;/if (0) continue;/
 * @mutant s/(uint16_t)(s_half + s_half + o_half + o_half)/(uint16_t)(s_half + o_half + o_half)/
 * @mutant s/^            add16(self + OBJ_FRAME_TIMER, 6u);/            add16(self + OBJ_FRAME_TIMER, 7u);/
 * @mutant s/^        or8(other + OBJ_FLAGS_49, 0x04u);/        or8(other + OBJ_FLAGS_49, 0x10u);/
 * @mutant s/sor2_w8(other + OBJ_FLAGS_49, f);/sor2_w8(other + OBJ_FLAGS_49, (uint8_t)(f ^ 0x01u));/
 * @mutant s/SOUND_SMALL_HIT = 0x0203u/SOUND_SMALL_HIT = 0x0204u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_thrown_hit(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00513Au, call, "sor2_thrown_hit", 2u)
