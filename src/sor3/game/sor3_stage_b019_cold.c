/* Bounds, colours and objects that a stage sets up when it starts. */
#include "sor3_b019.h"

SOR3_COLD_CODE

/* @routine $03B8DC
 * 160 cells of a picture in work RAM are to lie in front of the sprites. */
void sor3_cells_front_03B8DC(uint32_t cells) {
    for (uint32_t i = 0u; i < 320u; i += 2u) sor3_w16(cells + i, sor3_r16(cells + i) | 0x8000u);
}

/* @routine $03BDC6
 * An object of kind $FE at y $30 of the screen, which keeps the stage's place at the start. */
void sor3_scenery_03BDC6(uint32_t object) {
    sor3_scenery_new(object, 0xFEu, 0x4140u, 0x12u);
    sor3_bits_off(object + 0x1Eu, 4u);
    sor3_w16(object + 0x44u, 0x30u);
    sor3_w16(object + 0x78u, sor3_r16(0xFF8890));
    sor3_w16(object + 0x7Au, sor3_r16(0xFF8894));
}

/* Left and right bound for each way through the stage. */
SOR3_ADDR(k_bounds_03DC8E, 0x03DCAC, 0x03EF62, 0x03DCAC);

/* @routine $03DC8E
 * The stage's bounds by the way that was taken. */
void sor3_stage_bounds_03DC8E(void) {
    const uint8_t *const bounds = sor3_data(SOR3_ED(k_bounds_03DC8E) + 4u * sor3_r8(0xFF88E3), 4u);
    sor3_w16(0xFF8862, sor3_be16(bounds));
    sor3_w16(0xFF8864, sor3_be16(bounds + 2));
}

/* @routine $03E16E
 * An object of kind $DA that hangs at the one in slot $FFEB80, 10 lines further back. */
void sor3_scenery_03E16E(uint32_t object) {
    sor3_scenery_new(object, 0xDAu, 0x607Du, 0x14u);
    sor3_place(object, sor3_r16(0xFFEBC0), (uint16_t)(sor3_r16(0xFFEBC4) - 10u));
    sor3_w16(object + 0x38u, 0xFFF0u);
    sor3_w16(object + 0x3Cu, 0xFF81u);
    sor3_bits_on(object + 0x58u, 0x80u);
    sor3_w16(object + 0x30u, 12u);
    sor3_bits_on(object + 0x5Bu, 0x10u);
    sor3_w8(object + 0x1Fu, 0u);
}

/* @routine $03E2AC
 * An object of kind $D0 at x $90 that goes at the speed in +$70; the caller gives the rest. */
void sor3_scenery_03E2AC(uint32_t object) {
    sor3_scenery_new(object, 0xD0u, 0x6087u, 0x14u);
    sor3_w16(object + 0x40u, 0x90u);
    sor3_bits_on(object + 0x5Bu, 0x10u);
    sor3_w32(object + 0x50u, sor3_r32(object + 0x70u));
}

/* @routine $03EBBC
 * The object of kind $106 as the part before left it: its state, health and maximum were kept as
 * 256ths of a quarter. */
void sor3_scenery_03EBBC(uint32_t object) {
    sor3_scenery_new(object, 0x106u, 0x01F3u, 0x1Cu);
    sor3_w16(object, sor3_r16(0xFF88E8));
    sor3_place(object, 0x588u, 0x40u);
    sor3_w8(object + 0x6Cu, (sor3_r16(0xFF88EA) >> 6) & 0xFCu);
    sor3_w8(object + 0x6Du, (sor3_r16(0xFF88F4) >> 6) & 0xFCu);
    sor3_w8(object + 0x1Fu, 0x21u);
}

/* @routine $03FB0C
 * The same word eight times, `step` bytes apart. */
uint32_t sor3_words_03FB0C(uint32_t to, uint16_t value, uint16_t step) {
    for (uint32_t i = 0u; i < 8u; i++) {
        sor3_w16(to, value);
        to += (uint32_t)(int32_t)(int16_t)step;
    }
    return to;
}

SOR3_ADDR(k_colours_03FEEA, 0x03FF5C, 0x0411AC, 0x03FF5C);

/* @routine $03FEEA
 * At four places of the stage 16 colours change to the next set. */
void sor3_stage_colours_03FEEA(void) {
    const uint32_t place = sor3_r16(0xFF8880);
    if (place != 0x40u && place != 0x80u && place != 0xC0u && place != 0x100u) return;
    const uint32_t set = place >> 6;
    sor3_w8(0xFF8805, (uint8_t)set);
    sor3_colours_send();
    const uint8_t *const colours = sor3_data(SOR3_ED(k_colours_03FEEA) + 32u * set, 32u);
    for (uint32_t i = 0u; i < 32u; i += 2u) sor3_w16(0xFFFA60u + i, sor3_be16(colours + i));
}
