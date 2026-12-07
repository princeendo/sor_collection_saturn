/*
 * $01FF3C sor2_kind50_fall: enemy kind $32 in A2, from its state table
 * (the pass reads nothing it leaves); work RAM and the port writes are
 * compared. Sweeps set the health, damage and lives for each end of
 * a thrown landing (no life left, a life spent, health equal to the
 * damage), a rise still under way on the ground (height positive, the
 * height speed negative) and a bounce that lands with the height
 * speed positive.
 *
 * @every 1
 * @from 124800
 * @sweep FFFC22 0 0 --set8 48 00 --set8 5E 00 --set8 2E 00 --max 32
 * @sweep FFFC22 0 0 --set8 48 80 --set8 5E 00 --set8 2E 00 --max 32
 * @sweep FFFC22 0 0 --set8 48 C0 --set8 5E 00 --set8 2E 00 --max 32
 * @sweep 80 -16 16 --step 8 --set8 48 80 --set8 5E 00 --set8 2E 00 --max 16
 * @sweep FFFC22 0 0 --set8 82 00 --set8 83 00 --set8 80 00 --set8 81 01 --set8 8E 00 --set8 8F 08 --set8 48 80 --set8 5E 00 --set8 2E 00 --max 16
 * @sweep FFFC22 0 0 --set8 82 00 --set8 83 01 --set8 80 00 --set8 81 01 --set8 8E 00 --set8 8F 08 --set8 48 80 --set8 5E 00 --set8 2E 00 --max 16
 * @sweep FFFC22 0 0 --set8 82 00 --set8 83 00 --set8 80 00 --set8 81 10 --set8 8E 00 --set8 8F 10 --set8 48 80 --set8 5E 00 --set8 2E 00 --max 16
 * @sweep FFFC22 0 0 --set8 48 00 --set8 5E 00 --set8 2E FF --set8 2F FF --set8 30 00 --max 32
 * @sweep FFFC22 0 0 --set8 48 04 --set8 5E FF --set8 5F FF --set8 60 FF --set8 61 FF --set8 2E 00 --set8 2F 01 --or8 1E 01 --max 32
 * @sweep FFFC22 0 0 --set8 48 04 --max 32
 * @sweep FFFC22 0 0 --set8 48 04 --set8 5E 00 --or8 1E 01 --max 32
 * @sweep 18 -3 3 --set8 48 08 --max 32
 * @sweep 18 -3 3 --set8 48 08 --set8 16 00 --set8 17 01 --or8 1E 01 --max 32
 * @sweep FFFC22 0 0 --set8 4A 02 --max 16
 * @mutant s/(fall_step(self, 0x4000u) \& 0x80000000u) != 0u || /(fall_step(self, 0x4000u) \& 0u) != 0u || /
 * @mutant s/(fall_step(self, 0x4000u) \& 0x80000000u) != 0u) return;/(fall_step(self, 0x4000u) \& 0x80000000u) == 0u) return;/
 * @mutant s/if (!(life > damage)) {/if (!(life >= damage)) {/
 * @mutant s/+ 0x68u/+ 0x67u/
 * @mutant s/OBJ_BAR_CELLS, 0x0Cu/OBJ_BAR_CELLS, 0x0Bu/
 * @mutant s/OBJ_STATE, 6u/OBJ_STATE, 8u/
 * @mutant s/0x1509u/0x1508u/
 * @mutant s/>> 1));/>> 2));/
 * @mutant s/0xFFFE4000u/0xFFFE8000u/
 * @mutant s/OBJ_STATE, 0x24u/OBJ_STATE, 0x26u/
 * @mutant s/anim(self, 0x18u);/anim(self, 0x1Au);/
 * @mutant s/vz + 0x3000u/vz + 0x2000u/
 * @mutant s/frame == 5u/frame == 6u/
 * @mutant s/0xFFFE8000u);/0xFFFE4000u);/
 * @mutant s/frame == 4u || //
 * @mutant s/if (thrown == 0u)/if (thrown != 0u)/
 * @mutant s/OBJ_COUNT_50, 0x14u/OBJ_COUNT_50, 0x15u/
 * @mutant s/? (uint16_t)(x - d) : (uint16_t)(x + d)/? (uint16_t)(x + d) : (uint16_t)(x - d)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind50_fall(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01FF3Cu, call, "sor2_kind50_fall", 2u)
