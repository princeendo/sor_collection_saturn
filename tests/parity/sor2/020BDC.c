/*
 * $020BDC sor2_object_pass: $020BDC: no register inputs, and its caller
 * reads none it leaves.
 *
 * @every 27
 * @sweep FFFC10 0 0 --set8 FFFC11 01
 * @sweep FFFC10 0 0 --set8 FFFC11 00
 * @sweep FFFC10 0 0 --set8 FFFC17 00
 * @sweep FFFC10 0 0 --set8 FFEF1F 03 --set8 FFFA7F 04
 * @sweep FFFC10 0 0 --set8 FFEF1F 85
 * @sweep FFFC10 0 0 --or8 FFEF32 01 --set8 FFEF34 FF --set8 FFEF35 FF --set8 FFEF36 F7 --set8 FFEF37 00
 * @mutant s/sor2_w8(PASS_RUNNING, 0u);/sor2_w8(PASS_RUNNING, 1u);/
 * @mutant s/sor2_w16(PRIORITY, 0x8000u);/sor2_w16(PRIORITY, 0x4000u);/
 * @mutant s/entry >= DRAW_ORDER_END - 28u/entry > DRAW_ORDER_END - 28u/
 * @mutant s/if (sor2_r8(obj + OBJ_CHILD) == 0u) sor2_build_sprites(obj);/sor2_build_sprites(obj);/
 * @mutant s/obj = SMALL + ((uint32_t)child << 5);/obj = SMALL + ((uint32_t)child << 4);/
 * @mutant s/sor2_place_linked(LARGE + 0x100u \* i);//
 * @mutant s/(sor2_r8(FRAME_COUNT) \& 0x01u) == 0u/(sor2_r8(FRAME_COUNT) \& 0x02u) == 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_object_pass();
    return true;
}

SOR2_PARITY_ENTRY(0x020BDCu, call, "sor2_object_pass", 5u)
