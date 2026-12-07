/*
 * $018C54 sor2_spawn_parts: the caller's object in A2, X and Y in D0 and
 * D1 (X = 0: A2's shadow), the state word in D2.W, +$D2/+$D4 in D3.W. It
 * restores D4-D7 and A0-A4; its callers read no register it leaves.
 *
 * @from 17000
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFFA60 02 --set8 FFFA80 02 --set8 FFFAA0 02 --set8 FFFAC0 02 --set8 FFFAE0 02 --set8 FFFB00 02 --set8 FFFB20 02 --set8 FFFB40 02 --set8 FFFB60 02 --set8 FFFB80 00 --set8 FFFB81 00 --set8 FFFBA0 00 --set8 FFFBA1 00 --set8 FFFBC0 00 --set8 FFFBC1 00 --set8 FFFBE0 00 --set8 FFFBE1 00
 * @sweep FFFC22 0 0 --setreg D0 05600000 --setreg D1 00500000 --max 8
 * @mutant s/PARTS_FREE = 4u/PARTS_FREE = 5u/
 * @mutant s/height \& 0xFFFF0000u/height/
 * @mutant s/py = height + y;/py = y;/
 * @mutant s/0x30u, 0x31u, 0x32u, 0x34u/0x30u, 0x31u, 0x33u, 0x34u/
 * @mutant s/>> 5)/>> 4)/
 * @mutant s/        sor2_part_setup(part\[i\], px, py);//
 * @mutant s/sor2_w16(body + 0xD6u, 0x000Fu);//
 * @mutant s/: 0xFFu);/: 0xFEu);/
 * @mutant s/px = x, py = y,/px = x, py = y + 0x10000u,/
 * @mutant s/sor2_w16(body + 0xD4u, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_spawn_parts(in->a[2], in->d[0], in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x018C54u, call, "sor2_spawn_parts", 2u)
