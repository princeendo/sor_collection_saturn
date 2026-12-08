/*
 * $012560 sor2_kind24_held_behind_state: the enemy in A2. The dispatcher
 * reads no register it leaves; work RAM is compared.
 *
 * No recorded route runs state $0E of kind $24 (M2.2c-coverage): the
 * shared hold reaction ($00552C, its write at $00558A) sets it when a
 * player grabs the enemy from behind, which no bot did to kind $24. The
 * captures are kind $24's walk state ($01201A, the same dispatcher and
 * A2) replayed from $012560 (@capture-at), the same captures as
 * 01201A.c, with the first player ($FFEF00) as the holder +$8A. Every
 * sweep sets the state word to $0E. The sweeps: the holder in the air;
 * on the ground with +$C3 from $0F to $12 and its +$50 0 and 1.
 *
 * @capture-at 01201A
 * @from 74550
 * @every 1
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 0E --set8 8A 00 --set8 8B FF --set8 8C EF --set8 8D 00 --set8 FFEF5E 00 --set8 FFEF5F 10 --set8 C3 05
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 0E --set8 8A 00 --set8 8B FF --set8 8C EF --set8 8D 00 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFEF60 00 --set8 FFEF61 00 --set8 FFEF50 00 --set8 FFEF51 00 --set8 C3 0F
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 0E --set8 8A 00 --set8 8B FF --set8 8C EF --set8 8D 00 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFEF60 00 --set8 FFEF61 00 --set8 FFEF50 00 --set8 FFEF51 00 --set8 C3 11
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 0E --set8 8A 00 --set8 8B FF --set8 8C EF --set8 8D 00 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFEF60 00 --set8 FFEF61 00 --set8 FFEF50 00 --set8 FFEF51 01 --set8 C3 10
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 0E --set8 8A 00 --set8 8B FF --set8 8C EF --set8 8D 00 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFEF60 00 --set8 FFEF61 00 --set8 FFEF50 00 --set8 FFEF51 01 --set8 C3 11
 * @mutant s/HELD_FRAMES = 0x12u,/HELD_FRAMES = 0x11u,/
 * @mutant s/OBJ_TIMER_50) != 0u) {/OBJ_TIMER_50) == 0u) {/
 * @mutant s/sor2_w8(self + OBJ_C3, (uint8_t)(held - 1u));//
 * @mutant s/STATE_BREAK_FREE = 0x2Cu,/STATE_BREAK_FREE = 0x2Eu,/
 * @mutant s/ANIM_BREAK_FREE = 0x3Cu,/ANIM_BREAK_FREE = 0x3Au,/
 * @mutant s/OBJ_HEIGHT) != 0u) {/OBJ_HEIGHT) == 0u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_held_behind_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x012560u, call, "sor2_kind24_held_behind_state", 2u)
