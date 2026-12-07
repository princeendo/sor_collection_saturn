/*
 * $0173DC sor2_kind18_leap_attack: the enemy in A2, the dispatcher's D3.B
 * (for $004FB2). The dispatcher reads no register it leaves; work RAM is
 * compared.
 *
 * The sweeps: the wait +$4A; the animation's end with X +$20 moved for
 * the next attack's reach; frame 2 in flight, with the height about 0
 * and no speed (landing or not), and other frames, before the end.
 *
 * The route only enters in state $1A; the last two sweeps set the state
 * to $18 in the air on frame 2, with X +$20 moved across the hop's reach
 * ($6E), for the hop again ($0172EA's code, copied). The FFEF24 8 9
 * sweep (as $0172EA's) gives it animation 4, which has no attack box, so
 * $004FB2 writes the D3.B that $00F234 leaves to +$28.
 *
 * Some hit tests ($004FB2) make a sound request that reads the Z80 bus
 * (7 of 512 captures); those replay and are compared since 2026-12-07,
 * and nothing follows the hit test here.
 *
 * @every 1
 * @from 52600
 * @sweep FFFC22 0 0 --set8 4A 02
 * @sweep 20 -96 96 --step 2 --max 24 --set8 4A 00 --or8 1E 01
 * @sweep 24 -10 10 --max 24 --set8 4A 00 --or8 1E 01
 * @sweep 5E -2 2 --set8 4A 00 --set8 1E 00 --set8 18 00 --set8 19 02 --set8 2E 00 --set8 2F 00
 * @sweep 18 -2 2 --set8 4A 00 --set8 1E 00
 * @sweep 20 -160 160 --step 8 --max 32 --set8 01 18 --set8 4A 00 --set8 1E 00 --set8 18 00 --set8 19 02 --set8 5E FF --set8 5F 00 --set8 2E 00 --set8 2F 00
 * @sweep 24 -10 10 --max 32 --set8 01 18 --set8 4A 00 --set8 1E 00 --set8 18 00 --set8 19 02 --set8 5E FF --set8 5F 00 --set8 2E 00 --set8 2F 00
 * @sweep FFEF24 8 9 --set8 18 00 --set8 19 02 --set8 5E FF --set8 00 00 --set8 01 18 --set8 DC FF --set8 DD FF --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 03 --set8 FFF021 00 --set8 FFF024 03 --set8 FFF025 00 --set8 4A 00 --set8 1E 00 --set8 0E 00 --set8 0F 04 --max 32
 * @mutant s/d3 = t.found ? (uint8_t)t.dy : 0xFFu;//
 * @mutant s/t.dy > 7u/t.dy > 6u/
 * @mutant s/t.dx > 0x46u/t.dx > 0x40u/
 * @mutant s/t.dx <= 0x10u/t.dx <= 0x08u/
 * @mutant s/set_anim(self, 0x3Au)/set_anim(self, 0x38u)/
 * @mutant s/OBJ_STATE, 0x1Cu)/OBJ_STATE, 0x1Eu)/
 * @mutant s/OBJ_FRAME) == 2u)/OBJ_FRAME) == 1u)/
 * @mutant s/speed + 0x00004000u)/speed + 0x00003000u)/
 * @mutant s/sor2_w16(self + OBJ_16, 1u);/sor2_w16(self + OBJ_16, 2u);/
 * @mutant s/(height \& 0x80000000u) == 0u/(height \& 0x80000000u) != 0u/
 * @mutant s/sor2_w8(self + OBJ_FREEZE, (uint8_t)(wait - 1u));/sor2_w8(self + OBJ_FREEZE, 0u);/
 * @mutant s/t.dx <= 0x6Eu/t.dx <= 0x60u/
 * @mutant s/t.dy <= 7u/t.dy <= 5u/
 * @mutant s/set_anim(self, 0x30u)/set_anim(self, 0x32u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind18_leap_attack(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0173DCu, call, "sor2_kind18_leap_attack", 2u)
