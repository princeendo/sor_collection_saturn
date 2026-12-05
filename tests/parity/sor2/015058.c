/*
 * $015058 sor2_barbon_fight: Barbon in A2. A state handler the
 * enemy pass ($00DD8A) calls through his state table; the pass reads no
 * register or flag it leaves, so work RAM and the sound request are
 * compared.
 * The original's test of |dX| below $14 ($015298) never decides: with
 * |dY| at most 7 such a target is nearer than $20, taken first.
 *
 * @every 3
 * @sweep 20 -192 192 --max 24 --set8 CE 0 --set8 CF 0 --set8 D0 0 --set8 D1 0 --or8 FFEF49 80 --or8 FFF049 80
 * @sweep 20 -192 192 --max 24 --set8 CE 0 --set8 CF 0 --set8 D0 0 --set8 D1 0 --set8 FFEF49 0 --set8 FFF049 0
 * @sweep 24 -12 12 --max 48 --set8 CE 0 --set8 CF 0 --set8 D0 0 --set8 D1 0 --or8 FFEF49 80 --or8 FFF049 80
 * @sweep 20 -96 96 --max 24 --set8 CE 0 --set8 CF 1 --or8 FFEF49 80 --or8 FFF049 80
 * @sweep 24 -10 10 --max 48 --set8 CE 0 --set8 CF 1 --or8 FFEF49 80 --or8 FFF049 80
 * @sweep 20 -96 96 --max 24 --set8 CE 0 --set8 CF 8 --set8 D0 0 --set8 D1 0
 * @sweep 20 -96 96 --max 24 --set8 CE 0 --set8 CF 9 --set8 D0 0 --set8 D1 0
 * @sweep 20 -96 96 --max 24 --set8 CE 0 --set8 CF 0A
 * @sweep 24 -10 10 --max 48 --set8 CE 0 --set8 CF 0A
 * @sweep 0E 0 1 --max 48 --set8 CE 0 --set8 CF 0B
 * @sweep 20 -192 192 --step 2 --max 24 --set8 DC 0 --set8 DD 0 --set8 FFEF49 0 --set8 FFF049 0
 * @mutant s/t.dist < 0x20u/t.dist < 0x21u/
 * @mutant s/t.dist > 0xA0u/t.dist > 0x9Fu/
 * @mutant s/if (t.dy > 7u) {/if (t.dy > 8u) {/
 * @mutant s/OBJ_MOVE_D0, 0x0Eu/OBJ_MOVE_D0, 0x0Du/
 * @mutant s/t->dx < 0x3Eu/t->dx < 0x3Du/
 * @mutant s/t->dx < 0x4Au/t->dx < 0x49u/
 * @mutant s/(t->dx + t->dy) < 0x1Eu/(t->dx + t->dy) < 0x1Du/
 * @mutant s/t->dy <= 6u/t->dy <= 5u/
 * @mutant s/t->dx < 0x3Cu/t->dx < 0x3Bu/
 * @mutant s/sor2_enemy_way8(self) ^ 4u/sor2_enemy_way8(self) ^ 2u/
 * @mutant s/0xFFE00000u/0xFFF00000u/
 * @mutant s/stand_off(self, 0x80u)/stand_off(self, 0x7Fu)/
 * @mutant s/OBJ_MOVE_D6, 0x0Cu/OBJ_MOVE_D6, 0x0Du/
 * @mutant s/random_below(8u) + 4u/random_below(8u) + 3u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_fight(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015058u, call, "sor2_barbon_fight", 2u)
