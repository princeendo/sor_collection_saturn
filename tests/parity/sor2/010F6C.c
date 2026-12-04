/*
 * $010F6C sor2_take_item_slot: no input. Its callers read C and A0, both
 * compared; it restores D2.
 *
 * @every 1
 * @sweep FFF700 0 0 --or8 FFF700 01 --or8 FFF780 01 --or8 FFF800 01
 * @sweep FFF700 0 0 --or8 FFF700 01 --or8 FFF780 01 --or8 FFF800 01 --or8 FFF880 01 --or8 FFF900 01 --or8 FFF980 01
 * @sweep FFF700 0 0 --set8 FFF71F 05 --set8 FFF79F 05 --set8 FFF81F 05 --set8 FFF89F 05 --set8 FFF91F 05 --set8 FFF99F 05 --set8 FFF749 7F --set8 FFF7C9 7F --set8 FFF849 7F
 * @mutant s/ITEM_STRIDE = 0x80u/ITEM_STRIDE = 0x40u/
 * @mutant s/ITEM_COUNT = 6u/ITEM_COUNT = 5u/
 * @mutant s/sor2_w16(obj + 0x72u, 3u);/sor2_w16(obj + 0x72u, 2u);/
 * @mutant s/sor2_w32(obj + 0x5Eu, 0u);//
 * @mutant s/sor2_w8(obj + 0x1Fu, 0u);//
 * @mutant s/return (sor2_slot_t){false, obj};/return (sor2_slot_t){false, ITEM_FIRST};/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    const sor2_slot_t r = sor2_take_item_slot();
    return r.found == ((ref->end.sr & 1u) == 0u) && r.obj == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x010F6Cu, call, "sor2_take_item_slot", 0u)
