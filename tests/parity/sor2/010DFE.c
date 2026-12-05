/*
 * $010DFE $sor2_item_fade_away: the object in A2. Its caller $010AF0 reads no register it
 * leaves; work RAM is compared.
 *
 * @every 2
 * @mutant s/| 0x16u));/| 0x14u));/
 * @mutant s/^    if ((timer \& 0x8000u) != 0u) {$/    if (timer == 0u) {/
 * @mutant s/^static void flicker(uint32_t obj) {/static void flicker(uint32_t obj) { return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_fade_away(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x010DFEu, call, "sor2_item_fade_away", 2u)
