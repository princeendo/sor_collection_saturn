/*
 * $01022A sor2_duel_wall_push: one object's sloped walls on the duel's
 * stage $0C; its input is the object (A5) and its callers ($0101FA) read
 * no register it leaves. Work RAM is compared.
 *
 * No M2.2a route plays stage $0C, so the captures come from the route
 * duel-stage-0c-p2-ko (research/m2.2a-routes/): the duel route with the
 * stage set to $0C, player 1 standing and player 2 punching. The frames
 * from tick 1990 call it eight times each (two players, six item slots).
 *
 * Sweeps (on the first 16 captures; each sets the object's bytes, so
 * every capture runs the same paths): X from -$100 by 8 across both
 * tables' edges, at depth $B0 (one wall: edges $D8 and $158) and $D0
 * (two walls: $118/$220 and -$20/$A0), with +$49, +$5E and the X speed
 * +$40 cleared; the depth $B0 to $D0 by 1 at X $100 (the split at $C0);
 * the depth $0050 (below $A0: the offset negative) with X by 8; and each
 * of +$49 bit 4, bit 5 and +$5E set at X $100, depth $B0 (a push but for
 * them).
 *
 * @route duel-stage-0c-p2-ko
 * @from 1990
 * @every 50
 * @sweep 20 0 1024 --step 8 --max 16 --set8 20 FF --set8 21 00 --set8 24 00 --set8 25 B0 --set8 49 00 --set8 5E 00 --set8 5F 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00
 * @sweep 20 0 1024 --step 8 --max 16 --set8 20 FF --set8 21 00 --set8 24 00 --set8 25 D0 --set8 49 00 --set8 5E 00 --set8 5F 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00
 * @sweep 20 0 1024 --step 8 --max 16 --set8 20 FF --set8 21 00 --set8 24 00 --set8 25 50 --set8 49 00 --set8 5E 00 --set8 5F 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00
 * @sweep 24 0 32 --max 16 --set8 20 01 --set8 21 00 --set8 24 00 --set8 25 B0 --set8 49 00 --set8 5E 00 --set8 5F 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00
 * @sweep FFFC22 0 0 --max 16 --set8 20 01 --set8 21 00 --set8 24 00 --set8 25 B0 --set8 49 10 --set8 5E 00 --set8 5F 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00
 * @sweep FFFC22 0 0 --max 16 --set8 20 01 --set8 21 00 --set8 24 00 --set8 25 B0 --set8 49 20 --set8 5E 00 --set8 5F 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00
 * @sweep FFFC22 0 0 --max 16 --set8 20 01 --set8 21 00 --set8 24 00 --set8 25 B0 --set8 49 00 --set8 5E 00 --set8 5F 01 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00
 * @mutant s/(sor2_r8(obj + OBJ_FLAGS) \& 0x10u) != 0u) return;/(sor2_r8(obj + OBJ_FLAGS) \& 0x08u) != 0u) return;/
 * @mutant s/(sor2_r8(obj + OBJ_FLAGS) \& 0x20u) != 0u) return;/(sor2_r8(obj + OBJ_FLAGS) \& 0x40u) != 0u) return;/
 * @mutant s/if (sor2_r16(obj + OBJ_HELD) != 0u) return;//
 * @mutant s/WALL_SPLIT = 0x00C0u/WALL_SPLIT = 0x00C1u/
 * @mutant s/NEAR_BASE = 0x00A0u/NEAR_BASE = 0x00A2u/
 * @mutant s/FAR_BASE = 0x00C0u/FAR_BASE = 0x00C2u/
 * @mutant s/walls = 2u;/walls = 1u;/
 * @mutant s/sor2_be16(wall + 2u)) <= x) return;/sor2_be16(wall + 2u)) < x) return;/
 * @mutant s/sor2_be16(wall)) <= x) {/sor2_be16(wall)) < x) {/
 * @mutant s/(depth + depth)/(depth)/
 * @mutant s/sor2_be32(wall + 4u)/sor2_be32(wall)/
 * @mutant s/OBJ_X = 0x20u/OBJ_X = 0x22u/
 * @mutant s/at -= 8u;/at -= 6u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_duel_wall_push(in->a[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x01022Au, call, "sor2_duel_wall_push", 5u)
