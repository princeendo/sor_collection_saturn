/*
 * @mutant 0x70000003u => 0x78000003u
 * @mutant sor3_w32(0xFFF200, 0u); => sor3_w16(0xFFF200, 0u);
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(000C2A) {
    sor3_sprites_none();
    return true;
}
