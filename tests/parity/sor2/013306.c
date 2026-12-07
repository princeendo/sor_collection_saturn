/*
 * $013306 sor2_kind38_hold: the enemy in A2, the dispatcher's D3.B (for
 * $004FB2). The dispatcher reads no register it leaves; work RAM is
 * compared.
 *
 * The route calls it once (1p-brawl, tick 80500), while it is being hit
 * (+$49 bit 2: the hit reaction ends the frame), so the sweeps set +$49
 * to $20 (holding, not hit) for the paths after it. The sweeps: no
 * longer holding (+$49 = 0); the animation's end; steps 0 (with +$C3 and
 * +$C4 set) and 1 before it, with the frame +$18 about 3.
 *
 * @route 1p-brawl
 * @every 1
 * @from 80450
 * @sweep FFFC22 0 0 --set8 49 00
 * @sweep FFFC22 0 0 --set8 49 20 --or8 1E 01
 * @sweep 18 -3 3 --set8 49 20 --set8 1E 00 --set8 CE 00 --set8 CF 00 --set8 18 00 --set8 19 03 --set8 C3 05 --set8 C4 00 --set8 C5 07
 * @sweep FFFC22 0 0 --set8 49 20 --set8 1E 00 --set8 CE 00 --set8 CF 01
 * @mutant s/OBJ_FRAME) > 3u)/OBJ_FRAME) > 2u)/
 * @mutant s/set_anim(self, 0x36u)/set_anim(self, 0x34u)/
 * @mutant s/set_anim(self, 0x38u)/set_anim(self, 0x3Au)/
 * @mutant s/OBJ_STATE, 0x28u)/OBJ_STATE, 0x2Au)/
 * @mutant s/sor2_w16(self + OBJ_CE, 1u);/sor2_w16(self + OBJ_CE, 2u);/
 * @mutant s/OBJ_FLAGS_49) \& 0x20u)/OBJ_FLAGS_49) \& 0x10u)/
 * @mutant s/sor2_w8(self + OBJ_C3, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_hold(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x013306u, call, "sor2_kind38_hold", 2u)
