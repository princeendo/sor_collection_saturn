/*
 * $010AF0 sor2_item_pass: no arguments. Its callers read no register it
 * leaves; work RAM is compared.
 *
 * Captures every 26 calls keep to Stage 1 (ticks 1623-15489), whose item
 * objects run the handlers lifted here; later on the route others run
 * ($010E7E, $011CF8, $01722A). The sweep moves the camera $FFFC22 so
 * that objects scroll off the left ($010C08, $010C28). The swaps of the
 * rarer handlers ($010DB8, $015FA6) are not in the captures; their own
 * specs check them.
 *
 * @every 26
 * @sweep FFFC22 -480 0 --step 48
 * @mutant s/k < 0x78u ? LOW_TABLES/k < 0x20u ? LOW_TABLES/
 * @mutant s/(state \* 2u) - 4u/(state * 2u) - 8u/
 * @mutant s/\& 0x0FFEu)/\& 0x0FFCu)/
 * @mutant s/\& 0xFFFEu) \* 2u)/\& 0xFFFCu) * 2u)/
 * @mutant s/i < ITEM_COUNT/i < 5u/
 * @mutant s/(void)sor2_move_by_speed(obj);/(void)0;/
 * @mutant s/ITEM_STRIDE = 0x80u/ITEM_STRIDE = 0x40u/
 * @mutant s/case 0x010C08u: sor2_item_scroll_off(self)/case 0x010C08u: sor2_item_idle(self)/
 * @mutant s/case 0x010C28u: sor2_item_on_ground(self)/case 0x010C28u: sor2_item_idle(self)/
 * @mutant s/case 0x010D0Cu: sor2_item_knocked_off(self)/case 0x010D0Cu: sor2_item_fade_away(self)/
 * @mutant s/case 0x010DFEu: sor2_item_fade_away(self)/case 0x010DFEu: sor2_item_idle(self)/
 * @mutant s/case 0x010E2Eu: sor2_item_fall(self)/case 0x010E2Eu: sor2_item_idle(self)/
 * @mutant s/case 0x011BECu: sor2_item_pieces(self)/case 0x011BECu: sor2_item_idle(self)/
 * @mutant s/case 0x011D86u: sor2_item_drop_out(self)/case 0x011D86u: sor2_item_idle(self)/
 * @mutant s/case 0x015FEEu: sor2_spark_bounce(self)/case 0x015FEEu: sor2_spark_fly(self)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_item_pass((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x010AF0u, call, "sor2_item_pass", 2u)
