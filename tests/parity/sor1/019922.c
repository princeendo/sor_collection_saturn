/*
 * $019922 sor1_plane_start: the plane A1, the list A2, the block map A4; the end of the list A2.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --setreg A1 FFFFE000 --setreg A2 0005F738 --setreg A4 00FF0000
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --setreg A1 FFFFE100 --setreg A2 0005F744 --setreg A4 00FF2000
 * @mutant s/plane + 0x2Au, map/plane + 0x2Au, 0u/
 * @mutant s/plane + 0x2Eu, sor1_be16(head)/plane + 0x2Eu, sor1_be16(head + 2)/
 * @mutant s/plane + 0x30u, sor1_be16(head + 2)/plane + 0x30u, sor1_be16(head)/
 * @mutant s/0x42u, kind/0x42u, 0u/
 * @mutant s/stage == 6u && plane_a/stage == 5u \&\& plane_a/
 * @mutant s/stage == 6u && plane_a/stage == 6u/
 * @mutant s/sor1_be16(limits));/0u);/
 * @mutant s/0x22u, sor1_be16(limits + 2)/0x22u, 0u/
 * @mutant s/0x1Eu, sor1_be16(limits + 4)/0x1Eu, 1u/
 * @mutant s/0x1Au, sor1_be16(limits + 6)/0x1Au, 0u/
 * @mutant s/plane + 6u, x/plane + 6u, 1u/
 * @mutant s/plane + 2u, x/plane + 2u, 1u/
 * @mutant s/0x0Eu, y/0x0Eu, 1u/
 * @mutant s/0x12u, y/0x12u, 1u/
 * @mutant s/sor1_be16(head + 10)/1u/
 * @mutant s/stage \* 4u/stage * 2u/
 * @mutant s/plane_a ? 0u : 2u/plane_a ? 2u : 0u/
 * @mutant s/return list + 12u/return list + 10u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_plane_start(in->a[1], in->a[2], in->a[4]) == ref->end.a[2];
}

SOR1_PARITY_ENTRY(0x019922u, call, "sor1_plane_start", 0u)
