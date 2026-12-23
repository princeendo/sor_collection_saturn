/* Batch 25, the entry that runs only in the menus. */
#include "sor1_game.h"
SOR1_COLD_CODE

/* @routine $0088D2
 * A step of the fade from black; after the last, the step $FFF910 goes on by 2. */
void sor1_fade_in_next(void) {
    if (sor1_fade_in_all() == 0u) sor1_w16(0xFFF910u, (uint16_t)(sor1_r16(0xFFF910u) + 2u));
}
