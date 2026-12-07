/*
 * $00B18A sor2_special_attack_state: the player in A2, the dispatcher's
 * D3.B (for $004CBE). Its callers ($00B47A, $00B516) read no register it
 * leaves; work RAM is compared.
 *
 * The sweeps: the wait +$4A; the animation's end with +$A6 set and
 * clear, and off the ground (+$5E); before it, +$A6 clear (the hit test
 * sets it on a hit).
 *
 * Some hit tests ($004CBE) make a $02xx sound request, which polls the
 * Z80 bus in the driver; those captures replay like the rest, so the
 * mark of a hit (+$A6 = $FF) after it has a mutant.
 *
 * @route 2p-ms-air
 * @every 1
 * @from 2850
 * @sweep FFFC22 0 0 --set8 4A 02
 * @sweep FFFC22 0 0 --set8 4A 00 --or8 1E 01 --set8 A6 FF
 * @sweep FFFC22 0 0 --set8 4A 00 --or8 1E 01 --set8 A6 00
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 1E 00 --set8 A6 00
 * @sweep FFFC22 0 0 --set8 4A 00 --or8 1E 01 --set8 5E FF --set8 5F F0
 * @mutant s/SPECIAL_COST = 8u/SPECIAL_COST = 6u/
 * @mutant s/OBJ_FLAGS_49) \& 0x02u)/OBJ_FLAGS_49) \& 0x04u)/
 * @mutant s/sor2_w8(self + OBJ_9E, 0u);//
 * @mutant s/sor2_w8(self + OBJ_HIT, 0u);//
 * @mutant s/| 0x80u));/| 0x40u));/
 * @mutant s/sor2_w32(self + OBJ_HEIGHT, 0u);//
 * @mutant s/sor2_w8(self + OBJ_FREEZE, (uint8_t)(wait - 1u));/sor2_w8(self + OBJ_FREEZE, 0u);/
 * @mutant s/sor2_w8(self + OBJ_HIT, 0xFFu);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_special_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B18Au, call, "sor2_special_attack_state", 2u)
