/*
 * The last stage's clear (M2.2c): the stage clear with no extra lives.
 * One slot of the area dispatcher $0081FA's tables.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    NO_INPUT = 0xFFFFFCC9u,       /* byte: nonzero, the players' buttons are ignored */
    NO_EXTRA_LIVES = 0xFFFFFCFEu, /* byte: nonzero, scores give no extra lives */
};

/*
 * @routine $008976
 *
 * The stage clear of the last stage: $FFFCFE set (the bonuses give no
 * extra lives) and $FFFCC9 cleared (the buttons count again), then the
 * stage clear $00897E, which the original falls into, returning the D2
 * it leaves (sor2_stage_clear). The dispatcher reads no other register
 * it leaves.
 */
uint32_t sor2_stage_clear_last(void) {
    sor2_w8(NO_EXTRA_LIVES, 0xFFu);
    sor2_w8(NO_INPUT, 0u);
    return sor2_stage_clear();
}
