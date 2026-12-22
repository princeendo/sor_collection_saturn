/*
 * $004140 sor1_player_boxes: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB802 00 --set8 FFB803 00 --set8 FFB84B 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB882 00 --set8 FFB883 00 --set8 FFB8CB 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB802 00 --set8 FFB803 00 --set8 FFB84B 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB882 00 --set8 FFB883 00 --set8 FFB8CB 02 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB802 01 --set8 FFB803 02 --set8 FFB84B 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB882 01 --set8 FFB883 02 --set8 FFB8CB 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB802 01 --set8 FFB803 02 --set8 FFB84B 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB882 01 --set8 FFB883 02 --set8 FFB8CB 02 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB802 00 --set8 FFB803 02 --set8 FFB84B 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB882 00 --set8 FFB883 02 --set8 FFB8CB 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB802 03 --set8 FFB803 00 --set8 FFB84B 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB882 03 --set8 FFB883 00 --set8 FFB8CB 00 --setreg A0 FFFFB880
 * @mutant s/? 0u : 0x00100010u/? 0u : 0u/
 * @mutant s/== 0xB800u ? 0u : 0x00100010u/== 0xB880u ? 0u : 0x00100010u/
 * @mutant s/0x4Bu) \& 2u/0x4Bu) \& 4u/
 * @mutant s/0x70u, 0u);/0x70u, none);/
 * @mutant s/0x70u, none);/0x70u, 0u);/
 * @mutant s/0x64u, boxes, depths, blow/0x64u, boxes, depths, body/
 * @mutant s/0x70u, boxes, depths, body/0x70u, boxes, depths, blow/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_boxes(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x004140u, call, "sor1_player_boxes", 0u)
