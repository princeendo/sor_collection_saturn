/*
 * $00DD8A sor2_enemy_pass: the caller's D3.B. Its callers read no
 * register it leaves; work RAM, device writes and sound requests are
 * compared. Some handlers request $02xx sounds, which take the Z80 bus
 * in the driver: those replays do not finish (@unreplayable).
 *
 * D3.B: the 68000 leaves each handler's D3 for the next object's handler;
 * the lift passes the caller's D3.B, and after each area move ($00EDDC)
 * its edge flag, as the original does, but not what a handler leaves.
 * Only handlers that take d3 read it (in the attack box, for an animation
 * frame without one); no capture shows a difference.
 *
 * @every 24
 * @unreplayable
 * @sweep FFF150 1 3 --max 64
 * @sweep FFF250 1 3 --max 64
 * @sweep FFF180 -3 3 --max 64
 * @sweep FFF280 -3 3 --max 64
 * @sweep FFFC22 0 0 --set8 FFFC4D 01 --max 64
 * @sweep FFFC22 0 0 --or8 FFF1DE 10 --or8 FFF2DE 10 --or8 FFF3DE 10 --max 64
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
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_pass((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00DD8Au, call, "sor2_enemy_pass", 2u)
