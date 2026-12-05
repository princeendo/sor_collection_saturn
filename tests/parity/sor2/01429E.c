/*
 * $01429E sor2_hold_item: the item in A0, the enemy in A2. Its callers
 * read A0, which it keeps, and nothing else.
 *
 * @every 1
 * @mutant s/OBJ_VISIBLE, 0x1Cu/OBJ_VISIBLE, 0x1Du/
 * @mutant s/| 0x81u/| 0x80u/
 * @mutant s/OBJ_HEIGHT, 0x18u/OBJ_HEIGHT, 0x10u/
 * @mutant s/OBJ_TIMER_72, 3u/OBJ_TIMER_72, 2u/
 * @mutant s/OBJ_BOX_68, 8u/OBJ_BOX_68, 9u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_hold_item(in->a[0], in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01429Eu, call, "sor2_hold_item", 2u)
