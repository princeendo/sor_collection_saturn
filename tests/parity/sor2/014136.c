/*
 * $014136 sor2_launch_item_4e: no input (its caller $0140FE has the
 * enemy in A2, which it does not read). Its caller reads no register it
 * leaves.
 *
 * @every 1
 * @sweep FFF700 0 0 --set8 FFF720 80 --set8 FFF7A0 80 --set8 FFF820 80 --set8 FFF8A0 80 --set8 FFF920 80 --set8 FFF9A0 80
 * @sweep FFF700 0 0 --or8 FFF700 01 --or8 FFF780 01 --or8 FFF800 01 --or8 FFF880 01 --or8 FFF900 01 --or8 FFF980 01 --set8 FFF70C 00 --set8 FFF70D 4E --set8 FFF78C 00 --set8 FFF78D 4E --set8 FFF80C 00 --set8 FFF80D 4E --set8 FFF88C 00 --set8 FFF88D 4E --set8 FFF90C 00 --set8 FFF90D 4E --set8 FFF98C 00 --set8 FFF98D 4E --set8 FFF9A0 7F
 * @mutant s/ITEM_KIND_4E = 0x4Eu/ITEM_KIND_4E = 0x4Cu/
 * @mutant s/(best \& 0x80000000u) != 0u/best == 0xFFFFFFFFu/
 * @mutant s/0x00060000u/0x00050000u/
 * @mutant s/sor2_r32(item + OBJ_SHADOW_Y) + sor2_r32(item + OBJ_OFFSET_Y)/sor2_r32(item + OBJ_SHADOW_Y)/
 * @mutant s/if (best < x) continue;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_launch_item_4e();
    return true;
}

SOR2_PARITY_ENTRY(0x014136u, call, "sor2_launch_item_4e", 2u)
