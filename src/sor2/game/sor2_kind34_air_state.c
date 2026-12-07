/*
 * Kind $22 enemies (state table $01751C): the state of a fall through the
 * air (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

/*
 * @routine $018040
 *
 * Kind $22's state $22: the hit reaction ($00541A; taken: nothing more),
 * then one frame in the air ($018000). The pass reads no register it
 * leaves.
 */
void sor2_kind34_air_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    sor2_kind22_air(self);
}
