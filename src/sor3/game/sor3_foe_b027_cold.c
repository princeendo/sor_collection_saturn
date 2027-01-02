/* A state of the kinds that $013F86 handles that no route ran. */
#include "sor3_b027.h"
#include "sor3_b002.h"

SOR3_COLD_CODE

/* @routine $016E58
 * His colours back at once. */
void sor3_foe_colours_16e58(uint32_t object) {
    sor3_w8(object + 0xC3u, 0u);
    sor3_copy32(0xFFFAA0u, 0xFFFA20u);
    sor3_w8(0xFFF500, 1u);
}
