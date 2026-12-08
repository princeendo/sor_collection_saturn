/*
 * $019A2C sor2_kind20_start_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $0199C0 state 0), which reads no register it
 * leaves. Its tails are $019CE8 (state 2) and $01A904 (the wait); the
 * third, $01A8CC (+$CE = 2), no route runs; the last sweep sets +$CE to 2.
 *
 * @from 24800
 * @every 1
 * @sweep DE 0 11 --set8 DF 00
 * @sweep DE 0 11 --set8 DF 00 --set8 CE 00 --set8 CF 01
 * @sweep FFFC22 -300 300 --step 37 --set8 CE 00 --set8 CF 01
 * @sweep FFFC22 0 0 --set8 CE 01 --set8 CF 01
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --or8 0A 40
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 02
 * @mutant s/0x1Cu);/0x1Du);/
 * @mutant s/LEVEL_MAX = 9u/LEVEL_MAX = 8u/
 * @mutant s/RECORD_SIZE = 0x20u/RECORD_SIZE = 0x1Fu/
 * @mutant s/0xFFE00000u);/0xFFF00000u);/
 * @mutant s/if (how == 1u) {/if (how == 4u) {/
 * @mutant s/const uint8_t how = (uint8_t)/const uint16_t how = (uint16_t)/
 * @mutant s/? 0xFFFFu : 0u;/? 0u : 0u;/
 * @mutant s/+ 0xFFC00000u);/+ 0xFFD00000u);/
 * @mutant s/0x00060000u);/0x00050000u);/
 * @mutant s/SOUND_ENTER = 0x043Bu/SOUND_ENTER = 0x043Cu/
 * @mutant s/0x9FFFu) | 0xA000u/0xFFFFu) | 0xA000u/
 * @mutant s/clear8(self + OBJ_FLAGS_DE, 0x01u);//
 * @mutant s/if (how == 2u) {/if (how == 3u) {/
 * @mutant s/0xFFFF8000u);/0xFFFF0000u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_start_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x019A2Cu, call, "sor2_kind20_start_state", 2u)
