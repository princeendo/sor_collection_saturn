/* A letter of a level's name. */
#include "sor3_b004.h"

SOR3_COLD_CODE

/* @routine $004C46
 * On to the state in which a letter stays. */
void sor3_letter_wait(uint32_t object) { sor3_w16(object, 0x0Eu); }
