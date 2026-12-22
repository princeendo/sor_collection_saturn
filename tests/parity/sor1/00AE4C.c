/*
 * $00AE4C sor1_draw_list_add: the object A0. No result.
 *
 * @sweep FFB814 0 0 --set8 FFB800 01 --set8 FFB801 00 --set8 FFB814 FF
 * @sweep FFB814 0 0 --set8 FFB800 01 --set8 FFB801 00 --set8 FFB814 00 --set8 FFB815 F5
 * @sweep FFB814 0 0 --set8 FFB800 01 --set8 FFB801 00 --set8 FFB814 00 --set8 FFB815 E8
 * @mutant s/depth > 0xF0) {/depth > 0xE0) {/
 * @mutant s/depth << 3/depth << 2/
 * @mutant s/>= 0x1Eu) return/>= 0x02u) return/
 * @mutant s/1u) \& 1u) != 0u/1u) \& 2u) != 0u/
 * @mutant s/depth < 0 ? 0 : 0xF0/depth < 0 ? 0xF0 : 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_draw_list_add(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00AE4Cu, call, "sor1_draw_list_add", 0u)
