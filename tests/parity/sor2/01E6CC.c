/*
 * $01E6CC sor2_kind30_appear_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01E674), which reads no register it leaves.
 * The first sweep clears +$DE (the set-up runs) and steps the level +$DF
 * from 0 to 8; the others free all thirteen effect slots at $FFFA60
 * (state words 0), so the item object is taken and state $18's code runs,
 * with the set-up done or not. The last two set +$DE to 4 alone (the
 * set-up done, bit 3 clear) and free twelve of the slots (the set-up
 * runs, then it waits).
 *
 * @from 123700
 * @every 1
 * @sweep DE 0 8 --set8 DE 00 --set8 DF 00
 * @sweep FFFC22 0 0 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA80 00 --set8 FFFA81 00 --set8 FFFAA0 00 --set8 FFFAA1 00 --set8 FFFAC0 00 --set8 FFFAC1 00 --set8 FFFAE0 00 --set8 FFFAE1 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFFB20 00 --set8 FFFB21 00 --set8 FFFB40 00 --set8 FFFB41 00 --set8 FFFB60 00 --set8 FFFB61 00 --set8 FFFB80 00 --set8 FFFB81 00 --set8 FFFBA0 00 --set8 FFFBA1 00 --set8 FFFBC0 00 --set8 FFFBC1 00 --set8 FFFBE0 00 --set8 FFFBE1 00
 * @sweep DE 0 8 --set8 DE 00 --set8 DF 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA80 00 --set8 FFFA81 00 --set8 FFFAA0 00 --set8 FFFAA1 00 --set8 FFFAC0 00 --set8 FFFAC1 00 --set8 FFFAE0 00 --set8 FFFAE1 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFFB20 00 --set8 FFFB21 00 --set8 FFFB40 00 --set8 FFFB41 00 --set8 FFFB60 00 --set8 FFFB61 00 --set8 FFFB80 00 --set8 FFFB81 00 --set8 FFFBA0 00 --set8 FFFBA1 00 --set8 FFFBC0 00 --set8 FFFBC1 00 --set8 FFFBE0 00 --set8 FFFBE1 00
 * @sweep FFFC22 0 0 --set8 DE 04
 * @sweep FFFC22 0 0 --set8 DE 00 --set8 FFFA60 FF --set8 FFFA80 00 --set8 FFFA81 00 --set8 FFFAA0 00 --set8 FFFAA1 00 --set8 FFFAC0 00 --set8 FFFAC1 00 --set8 FFFAE0 00 --set8 FFFAE1 00 --set8 FFFB00 00 --set8 FFFB01 00 --set8 FFFB20 00 --set8 FFFB21 00 --set8 FFFB40 00 --set8 FFFB41 00 --set8 FFFB60 00 --set8 FFFB61 00 --set8 FFFB80 00 --set8 FFFB81 00 --set8 FFFBA0 00 --set8 FFFBA1 00 --set8 FFFBC0 00 --set8 FFFBC1 00 --set8 FFFBE0 00 --set8 FFFBE1 00
 * @mutant s/LEVEL_MAX = 5u/LEVEL_MAX = 4u/
 * @mutant s/(uint32_t)level \* 32u/(uint32_t)level << 4/
 * @mutant s/EXPORT_ANIM_BASE = 0x20u/EXPORT_ANIM_BASE = 0x10u/
 * @mutant s/sor2_load_palette(PALETTE);//
 * @mutant s/if ((de \& 0x04u) == 0u) {/if ((de \& 0x08u) == 0u) {/
 * @mutant s/| 0x08u));/| 0x00u));/
 * @mutant s/\& ~0x80u));/\& 0xFFu));/
 * @mutant s/| 0x32u));/| 0x30u));/
 * @mutant s/ALL_EFFECTS = 0x0Du/ALL_EFFECTS = 0x0Cu/
 * @mutant s/STATE_WAIT = 0x18u/STATE_WAIT = 0x1Au/
 * @mutant s/DROP_HEIGHT = 0x01100000u/DROP_HEIGHT = 0x01000000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_appear_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E6CCu, call, "sor2_kind30_appear_state", 2u)
