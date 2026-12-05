/*
 * $0234CE sor2_story_move_object: the object in A5, which it leaves; its
 * caller reads no other register. Work RAM is compared.
 *
 * @every 11
 * @sweep 40 0 3 --or8 0F 01 --set8 42 01
 * @sweep 40 0 3 --set8 0F 00 --set8 42 01
 * @sweep 44 1 2
 * @mutant s/OBJ_MOVED = 0x10u/OBJ_MOVED = 0x20u/
 * @mutant s/\& 1u) != 0u) dx = 0u - dx/\& 2u) != 0u) dx = 0u - dx/
 * @mutant s/OBJ_Y_COPY = 0x06u/OBJ_Y_COPY = 0x08u/
 * @mutant s/    sor2_w32(self + OBJ_SPEED_Y, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_story_move_object(in->a[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x0234CEu, call, "sor2_story_move_object", 5u)
