/* Objects and cells that a stage sets up when it starts. */
#include "sor3_b020.h"

SOR3_COLD_CODE

/* @routine $04069A
 * An object of kind $C2 at a fixed place of the screen, 40 over the ground. */
void sor3_scenery_04069A(uint32_t object) {
    sor3_scenery_new(object, 0xC2u, 0x415Au, 0x1Au);
    sor3_bits_off(object + 0x1Eu, 4u);
    sor3_place(object, 0x108u, 0x28u);
    sor3_w16(object + 0x3Cu, 0xFFD8u);
}

/* @routine $040710
 * An object of kind $E2; the caller gives its place, state and animation. */
void sor3_scenery_040710(uint32_t object) {
    sor3_scenery(object, 0x415Au, 0x1Au);
    sor3_bits_off(object + 0x1Eu, 4u);
    sor3_w16(object + 0x0Cu, 0xE2u);
}

/* @routine $0408BE
 * An object of kind $DE at y $78 that can be hit and is not seen yet; the caller gives its x. */
void sor3_scenery_0408BE(uint32_t object) {
    sor3_scenery_new(object, 0xDEu, 0xC17Cu, 0x0Cu);
    sor3_bits_off(object + 0x1Eu, 0x10u);
    sor3_w16(object + 0x44u, 0x78u);
    sor3_bits_on(object + 0x58u, 0x80u);
    sor3_w16(object + 0x30u, 8u);
    sor3_bits_on(object + 0x5Bu, 0x10u);
    sor3_w8(object + 0x1Fu, 0u);
}

/* @routine $0409D4
 * An object of kind $E6 at a fixed place. */
void sor3_scenery_0409D4(uint32_t object) {
    sor3_scenery_new(object, 0xE6u, 0x428Cu, 0x1Cu);
    sor3_place(object, 0x78u, 0x78u);
    sor3_w16(object + 0x38u, 0x78u);
}

/* For each difficulty the two speeds of kind $F6; a step of 2 in the difficulty is one pair. */
SOR3_ADDR(k_speeds_040A2A, 0x040AB6, 0x041D06, 0x040AB6);

/* @routine $040A2A
 * The object of kind $F6, which the others here hang on, with a health from $FF8850. */
void sor3_scenery_040A2A(uint32_t object) {
    sor3_scenery_new(object, 0xF6u, 0x416Bu, 0x14u);
    sor3_place(object, 0xF0u, 0xB0u);
    sor3_w16(object + 0x38u, 0xFFF0u);
    sor3_w16(object + 0x3Cu, 0xFF38u);
    sor3_bits_on(object + 0x58u, 0x80u);
    sor3_w16(object + 0x30u, 0x10u);
    sor3_bits_on(object + 0x5Bu, 0x10u);
    const uint8_t health = (sor3_r16(0xFF8850) >> 2) & 0xFCu;
    sor3_w8(object + 0x6Cu, health);
    sor3_w8(object + 0x6Du, health);
    sor3_w8(object + 0x1Fu, 0x20u);
    const uint32_t place = (uint32_t)(int32_t)(int16_t)(uint16_t)(sor3_r16(0xFFFB14) << 2);
    const uint8_t *const speeds = sor3_data(SOR3_ED(k_speeds_040A2A) + place, 8u);
    sor3_w32(object + 0x70u, sor3_be32(speeds));
    sor3_w32(object + 0x74u, sor3_be32(speeds + 4));
}

/* Where the object in slot $FFEC00 is. */
static void place_origin(uint32_t object, uint16_t back) {
    sor3_place(object, sor3_r16(0xFFEC40), (uint16_t)(sor3_r16(0xFFEC44) - back));
}

/* @routine $0411EA
 * An object of kind $E8 that hangs on the one in slot $FFEC00. */
void sor3_scenery_0411EA(uint32_t object) {
    sor3_scenery_new(object, 0xE8u, 0x416Bu, 0x14u);
    place_origin(object, 0x80u);
    sor3_w16(object + 0x38u, 0xFFF0u);
    sor3_w16(object + 0x3Cu, 0x78u);
}

/* @routine $04125A
 * An object of kind $EC that hangs on the same. */
void sor3_scenery_04125A(uint32_t object) {
    sor3_scenery_new(object, 0xECu, 0x416Bu, 0x14u);
    place_origin(object, 0u);
    sor3_w16(object + 0x38u, 0xFFF0u);
    sor3_w16(object + 0x3Cu, 0xFF20u);
}

/* @routine $0412BE
 * An object of kind $EA that hangs on the same, 88 higher. */
void sor3_scenery_0412BE(uint32_t object) {
    sor3_scenery_new(object, 0xEAu, 0x416Bu, 0x14u);
    place_origin(object, 0u);
    sor3_w16(object + 0x38u, 0xFFF8u);
    sor3_w16(object + 0x3Cu, (uint16_t)(sor3_r16(0xFFEC3C) - 0x58u));
}

/* @routine $0413AA
 * An object of kind $F8 at a fixed place. */
void sor3_scenery_0413AA(uint32_t object) {
    sor3_scenery_new(object, 0xF8u, 0x011Bu, 0x14u);
    sor3_place(object, 0xF0u, 0x2Cu);
}

/* @routine $04167A
 * An object that keeps its y in +$7A; the caller gives its kind, place and speed. */
void sor3_scenery_04167A(uint32_t object) {
    sor3_scenery(object, 0x62A7u, 0x14u);
    sor3_w16(object, 2u);
    sor3_w16(object + 0x7Au, sor3_r16(object + 0x44u));
    sor3_w16(object + 0x0Eu, 0u);
}

/* Cells of a picture in work RAM, 64 bytes a row, are to lie in front of the sprites. */
static void front(uint32_t cells, uint32_t rows, uint32_t columns) {
    for (uint32_t row = 0u; row < rows; row++, cells += 0x40u) {
        for (uint32_t i = 0u; i < columns; i++) sor3_w16(cells + 2u * i, sor3_r16(cells + 2u * i) | 0x8000u);
    }
}

/* @routine $043236
 * Two parts of the picture, 9 and 7 cells wide and 11 high. */
void sor3_cells_front_043236(void) {
    front(0xFF116E, 11u, 9u);
    front(0xFF1940, 11u, 7u);
}

/* @routine $0432EA
 * An object of kind $B4 at y $38, 56 over the ground; the caller gives its x. */
void sor3_scenery_0432EA(uint32_t object) {
    sor3_scenery_new(object, 0xB4u, 0x40D4u, 0x16u);
    sor3_w16(object + 0x44u, 0x38u);
    sor3_w16(object + 0x3Cu, 0xFFC8u);
}

/* @routine $043352
 * An object of kind $B6 at a fixed place of the screen, 120 over the ground. */
void sor3_scenery_043352(uint32_t object) {
    sor3_scenery_new(object, 0xB6u, 0xA170u, 0x12u);
    sor3_bits_off(object + 0x1Eu, 4u);
    sor3_place(object, 0x16Cu, 0x100u);
    sor3_w16(object + 0x3Cu, 0xFF88u);
}

/* @routine $04348C
 * An object of kind $102 that flies up to the left. */
void sor3_scenery_04348C(uint32_t object) {
    sor3_scenery_new(object, 0x102u, 0xA13Eu, 0x12u);
    sor3_bits_off(object + 0x1Eu, 4u);
    sor3_place(object, 0x170u, 0xD0u);
    sor3_w32(object + 0x70u, 0u - (4u << 16));
    sor3_w32(object + 0x74u, 0u - (6u << 16));
    sor3_w32(object + 0x4Cu, 3u << 12);
}

/* @routine $043734
 * An object of kind $B8 at a fixed place, 152 over the ground. */
void sor3_scenery_043734(uint32_t object) {
    sor3_scenery_new(object, 0xB8u, 0x82ECu, 0x14u);
    sor3_bits_off(object + 0x1Eu, 2u);
    sor3_place(object, 0x170u, 0xF0u);
    sor3_w16(object + 0x3Cu, 0xFF68u);
    sor3_w32(object + 0x70u, 12u << 12);
    sor3_w32(object + 0x74u, 12u << 12);
    sor3_w16(object + 0x7Cu, 0u);
}

/* @routine $043D60
 * 18 strips of 8 lines take a layer's place. */
void sor3_layer_043D60(void) {
    const uint16_t place = sor3_r16(0xFF88A4);
    for (uint32_t strip = 0u; strip < 18u; strip++) sor3_w16(0xFF8FC2u + 0x20u * strip, place);
}
