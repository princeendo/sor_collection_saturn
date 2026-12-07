/*
 * $01A0C6 sor2_kind20_knocked_down: the enemy in A2. Its caller, the
 * enemy dispatcher's table, reads no register it leaves; work RAM is
 * compared.
 *
 * The sweeps: the wait +$4A; flying with the Y speed's high word moved
 * (the catch above $44000) and the height moved, not thrown and thrown
 * (in the air the thrown hit test, landed the damage), thrown and moved
 * along X +$20 and Y +$24 (to bring others into its reach), the health +$80
 * across the damage with and without lives +$82, and the damage +$8E
 * about a health of 8 with one life and none; bouncing at heights
 * about 0 with the speed not negative and negative; down with the
 * animation's end and without.
 *
 * The thrown hit test in the air ($00513A) met no one in any replay,
 * even moved along X and Y, and then writes nothing: dropping it is not
 * caught, so it has no mutant.
 *
 * @every 2
 * @from 25000
 * @sweep FFFC22 0 0 --set8 4A 02
 * @sweep 2E -8 8 --set8 48 00 --set8 4A 00
 * @sweep 5E -3 3 --set8 48 00 --set8 4A 00 --set8 2E 00 --set8 2F 00
 * @sweep 5E -3 3 --set8 48 80 --set8 4A 00 --set8 2E 00 --set8 2F 00
 * @sweep 20 -192 192 --step 12 --max 32 --set8 48 80 --set8 4A 00 --set8 2E 00 --set8 2F 00
 * @sweep 24 -96 96 --step 12 --max 32 --set8 48 80 --set8 4A 00 --set8 2E 00 --set8 2F 00
 * @sweep 80 -64 64 --step 8 --set8 48 80 --set8 4A 00 --set8 2E 00 --set8 2F 00 --set8 5E 00 --set8 5F 00
 * @sweep 80 -64 64 --step 8 --set8 48 80 --set8 4A 00 --set8 2E 00 --set8 2F 00 --set8 5E 00 --set8 5F 00 --set8 82 00 --set8 83 00
 * @sweep 8E -4 4 --set8 8E 00 --set8 8F 08 --set8 48 80 --set8 4A 00 --set8 2E 00 --set8 2F 00 --set8 5E 00 --set8 5F 00 --set8 80 00 --set8 81 08 --set8 82 00 --set8 83 01
 * @sweep 8E -4 4 --set8 8E 00 --set8 8F 08 --set8 48 80 --set8 4A 00 --set8 2E 00 --set8 2F 00 --set8 5E 00 --set8 5F 00 --set8 80 00 --set8 81 08 --set8 82 00 --set8 83 00
 * @sweep 5E -2 2 --set8 48 04 --set8 4A 00 --set8 2E 00 --set8 2F 00 --or8 1E 01
 * @sweep 5E -2 2 --set8 48 04 --set8 4A 00 --set8 2E FF --set8 2F FF
 * @sweep FFFC22 0 0 --set8 48 08 --set8 4A 00 --or8 1E 01
 * @sweep FFFC22 0 0 --set8 48 08 --set8 4A 00 --set8 1E 00
 * @mutant s/enum { FAST_FALL = 0x00044000 }/enum { FAST_FALL = 0x00034000 }/
 * @mutant s/set_anim(self, 0x1Au)/set_anim(self, 0x1Cu)/
 * @mutant s/OBJ_50, 0x32u)/OBJ_50, 0x30u)/
 * @mutant s/OBJ_50, 0x1Eu)/OBJ_50, 0x1Cu)/
 * @mutant s/OBJ_STATE, 0x18u)/OBJ_STATE, 0x16u)/
 * @mutant s/OBJ_16, 1u)/OBJ_16, 2u)/
 * @mutant s/+ 0x68u))/+ 0x60u))/
 * @mutant s/OBJ_90, 0x0Cu)/OBJ_90, 0x0Au)/
 * @mutant s/if (health <= damage) {/if (health < damage) {/
 * @mutant s/OBJ_STATE, 6u)/OBJ_STATE, 4u)/
 * @mutant s/set_anim(self, 0x18u)/set_anim(self, 0x1Au)/
 * @mutant s/OBJ_6C, 0x1509u)/OBJ_6C, 0x1508u)/
 * @mutant s/sor2_w8(self + OBJ_FREEZE, (uint8_t)(wait - 1u));/sor2_w8(self + OBJ_FREEZE, 0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_knocked_down(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A0C6u, call, "sor2_kind20_knocked_down", 2u)
