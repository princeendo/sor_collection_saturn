/*
 * $01BE08 sor2_kind16_hop_throw_state: the enemy in A2. The dispatcher
 * reads no register it leaves; work RAM and the sound requests are
 * compared. Sweeps: the frame +$18 with +$16 landed or not, the level
 * +$DF (one, two or three items), and four or all six item objects taken.
 *
 * @every 1
 * @from 98800
 * @sweep 18 0 10 --set8 18 00 --set8 19 00 --set8 17 01 --max 64
 * @sweep 18 0 10 --set8 18 00 --set8 19 00 --set8 17 00 --max 64
 * @sweep DE 3 6 --set8 DF 00 --set8 18 00 --set8 19 04 --set8 16 00 --set8 17 01 --max 64
 * @sweep FFFC22 0 0 --set8 18 00 --set8 19 04 --set8 17 01 --set8 DF 05 --or8 FFF701 02 --or8 FFF781 02 --or8 FFF801 02 --or8 FFF881 02 --max 32
 * @sweep FFFC22 0 0 --set8 18 00 --set8 19 04 --set8 17 01 --set8 DF 05 --or8 FFF701 02 --or8 FFF781 02 --or8 FFF801 02 --or8 FFF881 02 --or8 FFF901 02 --or8 FFF981 02 --max 32
 * @mutant s/frame >= 3u \&\& frame <= 8u/frame >= 2u \&\& frame <= 8u/
 * @mutant s/frame >= 3u \&\& frame <= 8u/frame >= 3u \&\& frame <= 7u/
 * @mutant s/vz + 0x00006000u/vz + 0x00004000u/
 * @mutant s/if ((height \& 0x80000000u) == 0u) {/if ((height \& 0x80000000u) != 0u) {/
 * @mutant s/sor2_w16(self + OBJ_LANDED, 1u);//
 * @mutant s/if (now == 9u) {/if (now == 8u) {/
 * @mutant s/0xFFF70000u);/0xFFF80000u);/
 * @mutant s/} else if (now == 4u) {/} else if (now == 5u) {/
 * @mutant s/0xFFFA0000u, 0x00080000u/0xFFFA0000u, 0x00070000u/
 * @mutant s/sor2_sound_request(SOUND_THROW);//
 * @mutant s/OBJ_LEVEL_DF) < 4u) return;/OBJ_LEVEL_DF) < 3u) return;/
 * @mutant s/OBJ_LEVEL_DF) < 5u) return;/OBJ_LEVEL_DF) < 6u) return;/
 * @mutant s/0xFFF80000u, 0x00060000u/0xFFF80000u, 0x00050000u/
 * @mutant s/0xFFF60000u, 0x00040000u/0xFFF60000u, 0x00030000u/
 * @mutant s/if (!slot.found) return false;/if (!slot.found) return true;/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind16_hop_throw_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BE08u, call, "sor2_kind16_hop_throw_state", 2u)
