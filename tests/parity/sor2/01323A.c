/*
 * $01323A sor2_kind38_grab_state: the enemy in A2. The dispatcher reads
 * no register it leaves; work RAM is compared.
 *
 * The route calls it twice (1p-air, ticks 86667 and 87749), both no
 * longer holding (+$49 bit 5 clear). The path that still holds ($013244,
 * sor2_kind38_grab_holding) no route runs; its own spec (013244.c) sweeps
 * it from these captures, so no sweep here sets bit 5. The sweeps: +$49 bit 7
 * clear, +$DE bit 0 set (its clear), and the animations $35 and $0136.
 * $00EC22 (in $013382) already sets +$49 bit 7, the animation 0 with the
 * facing kept, and state 2, so a mutant that drops the same writes here
 * changes nothing; the mutants change their values instead (the
 * animation's mask: none left that $00EC22's does not hide).
 *
 * @route 1p-air
 * @every 1
 * @from 86600
 * @sweep FFFC22 0 0 --set8 49 01 --or8 DE 01 --set8 0F 35
 * @sweep FFFC22 0 0 --set8 49 00 --set8 0F 36 --set8 0E 01
 * @mutant s/OBJ_FLAGS_49) \& 0x20u) != 0u)/OBJ_FLAGS_49) \& 0x20u) == 0u)/
 * @mutant s/| 0x80u));/| 0x40u));/
 * @mutant s/\& ~0x01u));/\& ~0x02u));/
 * @mutant s/STATE_STAND = 2u/STATE_STAND = 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_grab_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01323Au, call, "sor2_kind38_grab_state", 2u)
