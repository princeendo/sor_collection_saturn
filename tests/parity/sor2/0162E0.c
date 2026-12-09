/*
 * $0162E0 sor2_electra_return_d3: Electra in A2. The dispatcher hands the
 * D3.B she leaves to the next handler when +$DE bit 4 is set; work RAM,
 * the sound request's writes and D3.B are compared.
 *
 * The sweeps move her X +$20 off the screen's left and across the
 * players' reach ($40), one pixel a step near it; and with no player in
 * play (the count +$DC run out, the players' states cleared), on and off
 * the screen.
 *
 * Coming back in ends in sound request $0208, which polls the Z80 bus
 * in the driver; it replays like the rest, so that path has mutants
 * (the facing from $00F234's bits, and 1 with no player, animation $32,
 * state $1E, the Y speed, +$DE bit 0, +$0A bit 7, the sound), as has the
 * choice to wait. Clearing the X speed +$2A has no mutant: it is 0 on
 * every replay of that path, and a sweep setting it did not reach the
 * path either (the mutant survived).
 *
 * @every 1
 * @from 97300
 * @sweep 20 -512 512 --step 16 --max 32
 * @sweep 20 -80 80 --max 8
 * @sweep 20 -512 0 --step 128 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00
 * @sweep 20 0 512 --step 128 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00
 * @mutant s/if (x >= 0) {/if (x >= 1) {/
 * @mutant s/t.dx > 0x40u/t.dx > 0x50u/
 * @mutant s/| 0x10u));/| 0x20u));/
 * @mutant s/RETURN_SOUND = 0x0208u/RETURN_SOUND = 0x0209u/
 * @mutant s/| 0x32u));/| 0x30u));/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x1Eu);/sor2_w16(self + OBJ_STATE, 0x20u);/
 * @mutant s/sor2_w32(self + OBJ_SPEED_Y, 0u);//
 * @mutant s/OBJ_TAG) \& ~0x80u)/OBJ_TAG))/
 * @mutant s/OBJ_DE) \& ~0x01u)/OBJ_DE))/
 * @mutant s/(uint16_t)(t.dirs \& 1u) : 1u;/(uint16_t)(~t.dirs \& 1u) : 1u;/
 * @mutant s/(uint16_t)(t.dirs \& 1u) : 1u;/(uint16_t)(t.dirs \& 1u) : 0u;/
 * @mutant s/^            return sor2_target_d3(t);/            return 0u;/
 * @mutant s/^    return sor2_target_d3(t);/    return 0u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_electra_return_d3(in->a[2]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x0162E0u, call, "sor2_electra_return_d3", 2u)
