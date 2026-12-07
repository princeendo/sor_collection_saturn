/*
 * $018C44 sor2_kind56_spawn_parts: X in D0, Y in D1, the height in D7, the
 * state in D2.W and the step in D3.W. It keeps D1-D7 and A0-A4; its
 * callers read none of the registers it leaves; work RAM is compared.
 *
 * @from 17000
 * @every 1
 * @sweep FFFA60 0 0 --set8 FFFA60 01 --set8 FFFA80 01 --set8 FFFAA0 01 --set8 FFFAC0 01 --set8 FFFAE0 01 --set8 FFFB00 01 --set8 FFFB20 01 --set8 FFFB40 01 --set8 FFFB60 01 --set8 FFFB80 01 --max 4
 * @sweep FFFC22 0 0 --setreg D7 FFC01234 --max 16
 * @mutant s/< 4u) return;/< 3u) return;/
 * @mutant s/height \& 0xFFFF0000u/height/
 * @mutant s/0x0034u}/0x0033u}/
 * @mutant s/sor2_w8(prev + OBJ_SLOT, 0xFFu);//
 * @mutant s/>> 5);/>> 4);/
 * @mutant s/x, height + y, height/x, y, height/
 * @mutant s/sor2_w16(obj + OBJ_STEP_TIME, 0x000Fu);/sor2_w16(obj + OBJ_STEP_TIME, 0x000Eu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind56_spawn_parts(in->d[0], in->d[1], in->d[7], (uint16_t)in->d[2], (uint16_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x018C44u, call, "sor2_kind56_spawn_parts", 2u)
