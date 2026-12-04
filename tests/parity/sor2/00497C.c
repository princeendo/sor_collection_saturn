/*
 * $00497C sor2_pick_up: the player in A2. Its caller ($00BD06, at
 * $00BF7E) reads C alone, which is compared. The route picks up weapons
 * but no food, money or 1-up: the sweeps turn each of the six objects at
 * $FFF700 into the items $8C-$94 (with full and low health), and make
 * the player carry a weapon already (the object at $FFF980 or $FFF700,
 * with no use left or five), set bit 1 of the six objects' +$32,
 * and move the player's X across the edges of the reach.
 *
 * @every 7
 * @sweep FFF70C 0 8 --step 2 --set8 FFF70D 8C
 * @sweep FFF70C 0 8 --step 2 --set8 FFF70D 8C --set8 80 00 --set8 81 10
 * @sweep FFF78C 0 8 --step 2 --set8 FFF78D 8C
 * @sweep FFF78C 0 8 --step 2 --set8 FFF78D 8C --set8 80 00 --set8 81 10
 * @sweep FFF80C 0 8 --step 2 --set8 FFF80D 8C
 * @sweep FFF80C 0 8 --step 2 --set8 FFF80D 8C --set8 80 00 --set8 81 10
 * @sweep FFF88C 0 8 --step 2 --set8 FFF88D 8C
 * @sweep FFF88C 0 8 --step 2 --set8 FFF88D 8C --set8 80 00 --set8 81 10
 * @sweep FFF90C 0 8 --step 2 --set8 FFF90D 8C
 * @sweep FFF90C 0 8 --step 2 --set8 FFF90D 8C --set8 80 00 --set8 81 10
 * @sweep FFF98C 0 8 --step 2 --set8 FFF98D 8C
 * @sweep FFF98C 0 8 --step 2 --set8 FFF98D 8C --set8 80 00 --set8 81 10
 * @sweep 32 0 0 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F9 --set8 37 80 --set8 FFF9F2 00 --set8 FFF9F3 00
 * @sweep 32 0 0 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00 --set8 FFF772 00 --set8 FFF773 05
 * @sweep 32 0 0 --or8 FFF732 02 --or8 FFF7B2 02 --or8 FFF832 02 --or8 FFF8B2 02 --or8 FFF932 02 --or8 FFF9B2 02
 * @sweep 02 -80 80 --step 2
 * @mutant s/(f32 \& 0x01u) != 0u/(f32 \& 0x02u) != 0u/
 * @mutant s/kind <= 0x94u/kind <= 0x92u/
 * @mutant s/POINTS_5000);/POINTS_1000);/
 * @mutant s/if (health > HEALTH_FULL) //
 * @mutant s/(uses \& 0x8000u) == 0u/(uses \& 0x8000u) != 0u/
 * @mutant s/+ o_half + o_half);/+ o_half);/
 * @mutant s/if ((d \& 0x8000u) != 0u) continue;//
 * @mutant s/sor2_w8(item + OBJ_1E, 0u);//
 * @mutant s/sor2_sound_request(0x0428u)/sor2_sound_request(0x0427u)/
 * @mutant s/clear_bit8(item + OBJ_FLAGS_32, 0x02u);//
 * @mutant s/sor2_w32(old + OBJ_SPEED_5A, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_pick_up(in->a[2]) == ((ref->end.sr & 1u) != 0u);
}

SOR2_PARITY_ENTRY(0x00497Cu, call, "sor2_pick_up", 2u)
