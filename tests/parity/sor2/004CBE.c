/*
 * $004CBE sor2_hit_test: the attacker in A2, the caller's D3.B (the
 * height $0048E6 writes when the frame has no box). Its callers ($00AE96
 * and others) read no register it leaves; work RAM is compared.
 *
 * Captures through a sound request (a hit's sound, and $0203 at the end
 * of every hit on one of the six small objects) replay and are compared
 * since parity answers every device read (2026-12-07); the small-object
 * hit's body has its own mutants.
 * +$49 bit 6 for a target off the ground was always set already, so its
 * mutant writes bit 5 instead.
 *
 * @every 160
 * @sweep 2 -128 128 --step 4 --poke 6A 200
 * @sweep 6 -64 64 --step 2 --poke 6A 200
 * @sweep 2 -128 128 --step 4 --poke 6A 200 --set8 FFFC18 00 --set8 FFFC19 02
 * @sweep 2 -96 96 --step 4 --poke 6A 200 --set8 0C 00 --set8 0D 00 --set8 0E 00 --set8 0F 52
 * @sweep 2 -96 96 --step 4 --poke 6A 200 --set8 0C 00 --set8 0D 06 --set8 0E 00 --set8 0F 32
 * @sweep 2 -128 128 --step 4 --poke 6A 200 --set8 FFF650 00 --set8 FFF651 00 --or8 FFF649 80
 * @sweep 2 -32768 32764 --step 4 --poke 6A 1000 --or8 FFF9B2 40 --or8 FFF9C9 80 --max 4
 * @sweep 18 -4 4 --poke 6A 200
 * @sweep FFF15E -64 64 --step 2 --poke 6A 200
 * @sweep FFEF5E -64 64 --step 2 --poke 6A 200
 * @mutant s/if (other == self || /if (/
 * @mutant s/sor2_r16(other + OBJ_TIMER_50) != 0u ||/0 ||/
 * @mutant s/(sor2_r8(other + OBJ_FLAGS_49) \& 0x80u) == 0u || !sor2_depth_overlap(self, other)) {/!sor2_depth_overlap(self, other)) {/
 * @mutant s/|| !sor2_depth_overlap(self, other)) {/) {/
 * @mutant s/LARGE_COUNT = 8u/LARGE_COUNT = 7u/
 * @mutant s/(kind == 0u \&\& anim == 0x52u) || //
 * @mutant s/ || (kind == 6u \&\& anim == 0x32u)//
 * @mutant s/if ((d \& 0x8000u) != 0u) return false;//
 * @mutant s/(uint16_t)(half + half + len)/(uint16_t)(half + len)/
 * @mutant s/const bool back = (reach \& 0x8000u) != 0u;/const bool back = false;/
 * @mutant s/\*side \&= (uint8_t)~0x01u;//
 * @mutant s/if ((int16_t)y > (int16_t)top) continue;//
 * @mutant s/if ((int16_t)y < (int16_t)(uint16_t)(base - sor2_r16(other + OBJ_TALL))) continue;//
 * @mutant s/if (lift != 0u) top/if (0) top/
 * @mutant s/OBJ_TALL) >> 1/OBJ_TALL) >> 2/
 * @mutant s/(sor2_r8(self + OBJ_FLAGS_49) \& 0x02u) != 0u) {/(sor2_r8(self + OBJ_FLAGS_49) \& 0x04u) != 0u) {/
 * @mutant s/sor2_r16(MODE_FC18) != 2u \&\& //
 * @mutant s/other <= PLAYERS_TO/other < PLAYERS_TO/
 * @mutant s/\& 0xFF9Fu)/\& 0xFFFFu)/
 * @mutant s/(int16_t)power >> 2/(int16_t)power >> 1/
 * @mutant s/if (last > 8u) last = 8u;//
 * @mutant s/) >> 2) + 4u)/) >> 2) + 3u)/
 * @mutant s/if ((z \& 0x8000u) != 0u) or8/if (0) or8/
 * @mutant s/damage < 8u ?/damage < 9u ?/
 * @mutant s/sound = SOUND_SPECIAL_HIT;//
 * @mutant s/\& 0x3Cu)/\& 0x38u)/
 * @mutant s/sor2_w32(other + OBJ_HELD_BY, self);//
 * @mutant s/HEIGHT) != 0u) or8(other + OBJ_FLAGS_49, 0x40u)/HEIGHT) != 0u) or8(other + OBJ_FLAGS_49, 0x20u)/
 * @mutant s/or8(self + OBJ_FLAGS_49, 0x02u);//
 * @mutant s/SMALL_COUNT = 6u/SMALL_COUNT = 5u/
 * @mutant s/(sor2_r8(other + OBJ_FLAGS_32) \& 0x40u) == 0u ||/0 ||/
 * @mutant s/^        add16(self + OBJ_FRAME_TIMER, 6u);/        add16(self + OBJ_FRAME_TIMER, 7u);/
 * @mutant s/^        or8(other + OBJ_FLAGS_49, 0x04u);/        or8(other + OBJ_FLAGS_49, 0x10u);/
 * @mutant s/sor2_w16(self + OBJ_SPARK, 0x0703u);/sor2_w16(self + OBJ_SPARK, 0x0603u);/
 * @mutant s/SOUND_SMALL_HIT = 0x0203u/SOUND_SMALL_HIT = 0x0204u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_hit_test(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x004CBEu, call, "sor2_hit_test", 2u)
