/*
 * $006214 sor2_demo_player_face: A2 the player, as the demo's set-up
 * ($00612A, $006166) sets it after the face's VDP address; its callers
 * read no register it leaves. The route attract-idle calls it twice a
 * demo (players 1 and 2, at tick 5193): @every 1.
 *
 * Sweeps: the character byte +$0D at 4 and 6 (kind 6 takes the Japanese
 * console's other name, 8 bytes on, when version bit 7 is clear).
 *
 * @route attract-idle
 * @from 5190
 * @every 1
 * @sweep FFFC22 0 0 --set8 0D 04
 * @sweep FFFC22 0 0 --set8 0D 06
 * @mutant s/for (unsigned i = 0; i < 0x40u; i++, face += 2u)/for (unsigned i = 0; i < 0x3Fu; i++, face += 2u)/
 * @mutant s/FACES + (uint32_t)(int32_t)(int16_t)kind2/FACES + (uint32_t)(int32_t)(int16_t)kind2 + 4u/
 * @mutant s/kind4 == 0x18u) names += 8u;/kind4 == 0x18u) names += 4u;/
 * @mutant s/VERSION_EXPORT) == 0u \&\& kind4/VERSION_EXPORT) != 0u \&\& kind4/
 * @mutant s/sor2_w32(self + OBJ_NAME + 4u, sor2_be32(sor2_data(name + 4u, 4u)));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_demo_player_face(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x006214u, call, "sor2_demo_player_face", 2u)
