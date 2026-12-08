/*
 * $012462 sor2_kind24_break_free_state: the enemy in A2, the dispatcher's
 * D3.B (for $004FB2). The dispatcher reads no register it leaves; work
 * RAM is compared.
 *
 * No recorded route runs state $2C of kind $24 (M2.2c-coverage): only
 * its held-from-behind state ($012560, the write at $012592) sets it,
 * and no bot grabbed kind $24 from behind. The captures are kind $24's
 * dash state ($0125AA, the same dispatcher and A2) replayed from $012462
 * (@capture-at), the same captures as 0125AA.c, with the first player
 * ($FFEF00) as +$8A. Every sweep sets the state word to $2C. The sweeps:
 * thrown (+$48 bit 7); before the animation's end waiting (+$4A 2) and
 * not (with animation $3C, its own); at its end. The state $0E it takes
 * when thrown has no mutant: $00EC54 thrown always sets state $12 over
 * it ($00ED46), so no replay can see it.
 *
 * @capture-at 0125AA
 * @from 75230
 * @every 1
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 2C --set8 8A 00 --set8 8B FF --set8 8C EF --set8 8D 00 --or8 48 80
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 2C --set8 48 00 --set8 1E 00 --set8 4A 02
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 2C --set8 48 00 --set8 1E 00 --set8 4A 00 --set8 0E 00 --set8 0F 3C
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 2C --set8 48 00 --or8 1E 01
 * @mutant s/OBJ_FLAGS_48) \& 0x80u) != 0u) {/OBJ_FLAGS_48) \& 0x40u) != 0u) {/
 * @mutant s/        if (sor2_kind24_wait(self)) return;//
 * @mutant s/        sor2_enemy_hit_test(self, d3);//
 * @mutant s/    sor2_w16(self + OBJ_STATE, 2u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_break_free_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x012462u, call, "sor2_kind24_break_free_state", 2u)
