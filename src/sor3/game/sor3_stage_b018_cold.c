/* Batch 18's seldom-run pieces: most of them make an object a thing that stands in a stage. */
#include "sor3_b018.h"

SOR3_COLD_CODE

/* @routine $035996 */
void sor3_thing_35996(uint32_t object) {
    sor3_thing_base(object, 0x6001u, 0xC4u, 0x1Eu);
    sor3_w16(object, 2u);
    sor3_w16(object + 0x0Eu, 0u);
    sor3_w16(object + 0x44u, 0xA0u);
    sor3_w16(object + 0x3Cu, 0xFFF0u);
}

/* @routine $036044
 * Two cells on five lines of a map. */
void sor3_cells_36044(uint32_t at, uint32_t cells) {
    for (uint32_t y = 0u; y < 5u; y++) sor3_w32(at + 0x40u * y, cells);
}

/* @routine $037018 */
void sor3_thing_37018(uint32_t object) {
    sor3_thing_base(object, 0xE11Au, 0xA8u, 0x16u);
    sor3_thing_at(object, 0x140u, 0x50u);
}

/* @routine $03706E */
void sor3_thing_3706e(uint32_t object) { sor3_thing_base(object, 0x60ECu, 0xBCu, 0x14u); }

/* @routine $03845E */
void sor3_thing_3845e(uint32_t object) {
    sor3_thing_base(object, 0x139u, 0xACu, 0x16u);
    sor3_thing_at(object, 0x140u, 0xB0u);
}

/* @routine $0385FE */
void sor3_thing_385fe(uint32_t object) {
    sor3_thing_base(object, 0x13Bu, 0xAAu, 0x16u);
    sor3_thing_at(object, 0x14u, 0xB8u);
}

/* @routine $03879E */
void sor3_thing_3879e(uint32_t object) {
    sor3_thing_base(object, 0x13Cu, 0xAEu, 0x16u);
    sor3_thing_at(object, 0xFFF0u, 0x50u);
    sor3_w32(object + 0x74u, 3u << 15);
}

/* @routine $038A34 */
void sor3_thing_38a34(uint32_t object) {
    sor3_thing_base(object, 0x61CDu, 0xB0u, 6u);
    sor3_thing_at(object, 0x30u, 0xC0u);
    sor3_w16(object + 0x3Cu, 0xFF80u);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x80u);
    sor3_w16(object + 0x30u, 4u);
}

/* @routine $03A3A6 */
void sor3_thing_3a3a6(uint32_t object) {
    sor3_thing_base(object, 0x616Au, 0xA2u, 0x1Au);
    sor3_thing_at(object, 0xA0u, 0x100u);
    sor3_w16(object + 0x3Cu, 0xFF80u);
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) & 0xFBu);
}
