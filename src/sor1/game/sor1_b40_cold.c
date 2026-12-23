/* Batch 40, cold: the shared start of an animation that only the menus use. */
#include "sor1_game.h"

SOR1_COLD_CODE

/* @routine $00B1E2
 * sor1_state_next() with the table's fourth animation. */
void sor1_state_next_6(uint32_t object, uint32_t animations, uint16_t tile) { sor1_state_next(object, animations, 6u, tile); }
