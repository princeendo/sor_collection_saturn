/*
 * $00DD8A sor2_enemy_pass: the caller's D3.B, D6.W, D7.W and A6. The
 * stage frame's area flow reads the D6.W, D7.W and A6 it leaves (the
 * last area move's D6 and D7), compared here except where an enemy
 * handler ran after the last area move (D6, D7) or a palette handler ran
 * (A6): what a handler leaves there is not modelled (the result's
 * `loose`; 32 of the 564 route replays); its callers read no other
 * register it leaves; work RAM, device writes and sound requests are
 * compared. Some handlers request $02xx sounds, which take the Z80 bus
 * in the driver; those replays finish and are compared like the rest.
 *
 * D3.B: the 68000 leaves each handler's D3 for the next object's handler;
 * the lift passes the caller's D3.B, and after each area move ($00EDDC)
 * its edge flag, as the original does, but not what a handler leaves.
 * Only handlers that take d3 read it (in the attack box, for an animation
 * frame without one); no capture shows a difference.
 *
 * Kind $14's pair removal ($01D1F8): no capture takes it, so the last
 * sweep makes it in the last object, $FFF600: kind $14 in state $2C
 * ($01CC2C), its wait +$D0 done, no hit, +$20 = $8000 (off the screen
 * for any camera), +$CB = 1 (leave), its twin +$C0 = $FFF500 (made free,
 * +$32 bit 0 set, linked +$34 = $FFF700 with +$DE bit 4 set). The
 * removal leaves A2 = $FFF700, and the pass clears that object's +$DE
 * bit 4 and skips its area move, where a pass that kept $FFF600 would
 * clear $FFF6DE's and move it. $01CE98's removal goes through the same
 * continuation; no sweep here takes it (its area move must not clamp).
 *
 * @every 24
 * @sweep FFF150 1 3 --max 64
 * @sweep FFF250 1 3 --max 64
 * @sweep FFF180 -3 3 --max 64
 * @sweep FFF280 -3 3 --max 64
 * @sweep FFFC22 0 0 --set8 FFFC4D 01 --max 64
 * @sweep FFFC22 0 0 --or8 FFF1DE 10 --or8 FFF2DE 10 --or8 FFF3DE 10 --max 64
 * @sweep FFFC22 0 0 --setreg D6 5555 --setreg D7 1234 --setreg A6 00ABCDEF --max 64
 * @sweep FFFC22 0 0 --set8 FFF600 00 --set8 FFF601 2C --set8 FFF60C 00 --set8 FFF60D 14 --set8 FFF649 00 --set8 FFF6D0 00 --set8 FFF6D1 00 --set8 FFF620 80 --set8 FFF621 00 --set8 FFF6CB 01 --set8 FFF632 00 --set8 FFF6C0 FF --set8 FFF6C1 FF --set8 FFF6C2 F5 --set8 FFF6C3 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF532 01 --set8 FFF534 FF --set8 FFF535 FF --set8 FFF536 F7 --set8 FFF537 00 --or8 FFF7DE 10 --max 64
 * @mutant s/self = sor2_kind14_wait_turn(self, d3);/(void)sor2_kind14_wait_turn(self, d3);/
 * @mutant s/\& 0x0FFEu);/\& 0x0FFCu);/
 * @mutant s/\& 0x0FFEu) \* 2u)/\& 0x0FFEu) * 4u)/
 * @mutant s/(state \* 2u) - 4u/(state * 2u) - 8u/
 * @mutant s/(uint16_t)(count - 1u)/(uint16_t)(count - 2u)/
 * @mutant s/if (count != 0u)/if (count != 1u)/
 * @mutant s/(uint16_t)(shown - 1)/(uint16_t)(shown - 2)/
 * @mutant s/(uint16_t)(shown + 2)/(uint16_t)(shown + 1)/
 * @mutant s/if (life < shown) {/if (life <= shown) {/
 * @mutant s/(uint8_t)(de \& ~0x10u)/(uint8_t)(de \& ~0x20u)/
 * @mutant s/if ((de \& 0x10u) == 0u)/if ((de \& 0x10u) != 0u)/
 * @mutant s/ENEMY_COUNT = 6u/ENEMY_COUNT = 5u/
 * @mutant s/ENEMY_STRIDE = 0x100u/ENEMY_STRIDE = 0x80u/
 * @mutant s/sor2_w8(KNOCK_ALL, 0u);//
 * @mutant s/        sor2_enemies_knock_all();//
 * @mutant s/case 0x014664u: sor2_kind12_walk_state(self)/case 0x014664u: sor2_kind18_walk_state(self)/
 * @mutant s/case 0x015B04u: sor2_electra_walk(self)/case 0x015B04u: sor2_kind18_walk_state(self)/
 * @mutant s/case 0x00F03Au: sor2_enemy_attack(self, d3)/case 0x00F03Au: sor2_enemy_hit_reel(self)/
 * @mutant s/case 0x013DAAu: sor2_enemy_approach(self, d3)/case 0x013DAAu: sor2_kind8_leap_state(self)/
 * @mutant s/case 0x00E908u: sor2_enemy_hit_reel(self)/case 0x00E908u: sor2_enemy_knocked_down(self)/
 * @mutant s/case 0x0165B2u: sor2_kind18_walk_state(self)/case 0x0165B2u: sor2_kind12_walk_state(self)/
 * @mutant s/case 0x015058u: sor2_barbon_fight(self)/case 0x015058u: sor2_barbon_idle(self)/
 * @mutant s/            left.d6 = r.d6;//
 * @mutant s/            left.d7 = r.d7;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_enemy_pass(sor2_left_in(in));
    unsigned which = SOR2_LEFT_D6 | SOR2_LEFT_D7 | SOR2_LEFT_A6;
    if ((r.loose & SOR2_LOOSE_D6_D7) != 0u) which &= ~(unsigned)(SOR2_LEFT_D6 | SOR2_LEFT_D7);
    if ((r.loose & SOR2_LOOSE_A6) != 0u) which &= ~(unsigned)SOR2_LEFT_A6;
    return sor2_left_matches(r, ref, which);
}

SOR2_PARITY_ENTRY(0x00DD8Au, call, "sor2_enemy_pass", 2u)
