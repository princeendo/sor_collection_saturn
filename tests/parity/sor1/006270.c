/*
 * $006270 sor1_weapon_start_6270: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 00 --set8 FFD908 00 --set8 FFD909 00 --set8 FFD934 99 --set8 FFD950 77 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFB24 00 --set8 FFFB25 00 --set8 FFFB26 00 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 00 --set8 FFD908 00 --set8 FFD909 04 --set8 FFD934 99 --set8 FFD950 77 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFB24 00 --set8 FFFB25 00 --set8 FFFB26 00 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 00 --set8 FFD908 00 --set8 FFD909 06 --set8 FFD934 99 --set8 FFD950 77 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFB24 00 --set8 FFFB25 00 --set8 FFFB26 00 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 00 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD934 99 --set8 FFD950 77 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFB24 00 --set8 FFFB25 00 --set8 FFFB26 00 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 BB --set8 FFD930 00 --set8 FFD908 00 --set8 FFD909 06 --set8 FFD934 99 --set8 FFD950 77 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFB24 00 --set8 FFFB25 00 --set8 FFFB26 00 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @mutant s/object, 2u, 0x06FD42u/object, 3u, 0x06FD42u/
 * @mutant s/0x34u, 2u/0x34u, 3u/
 * @mutant s/0x50u, 3u/0x50u, 2u/
 * @mutant s/if (offset != 4u) bits_set(object, 4u)/bits_set(object, 4u)/
 * @mutant s/offset == 4u ? 7u : 8u/offset == 4u ? 8u : 7u/
 * @mutant s/if (offset != 4u) sor1_list_join/if (offset == 4u) sor1_list_join/
 * @mutant s/0x06FD42u, offset, 0u/0x06FD42u, 0u, 0u/
 * @mutant s/if (offset == 0u) {/if (offset <= 2u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_weapon_start_6270(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006270u, call, "sor1_weapon_start_6270", 0u)
