/*
 * $014104 sor2_kind8_take_item: the enemy in A2. Its caller ($0140C6)
 * reads no register it leaves.
 *
 * @every 1
 * @sweep FFF700 0 0 --or8 FFF700 01 --or8 FFF780 01 --or8 FFF800 01 --or8 FFF880 01 --or8 FFF900 01 --or8 FFF980 01 --or8 1E 30
 * @mutant s/KNIFE_TAG = 0x022Eu/KNIFE_TAG = 0x022Fu/
 * @mutant s/sor2_w32(obj + OBJ_LINKED, self);//
 * @mutant s/sor2_w16(obj + OBJ_BOX_66, 0x18u);//
 * @mutant s/OBJ_FLAGS_DE) | 0x10u/OBJ_FLAGS_DE) | 0x20u/
 * @mutant s/OBJ_VISIBLE) \& ~0x10u/OBJ_VISIBLE) \& ~0x20u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind8_take_item(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x014104u, call, "sor2_kind8_take_item", 2u)
