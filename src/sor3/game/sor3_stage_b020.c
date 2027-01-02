/* Colours that change in a stage, and objects that it sets up while it runs. */
#include "sor3_b020.h"

/* A stage's two pairs of a counter of frames and a step. */
enum { COUNT_A = 0xFF8804, STEP_A = 0xFF8805, COUNT_B = 0xFF8806, STEP_B = 0xFF8807 };

SOR3_ADDR(k_colour_03FFFC, 0x04003E, 0x04128E, 0x04003E);

/* @routine $03FFFC
 * Two colours change between two sets, every 8 frames. */
void sor3_stage_colour_03FFFC(void) {
    if (!sor3_due(COUNT_A, 8u)) return;
    sor3_colours_send();
    const uint8_t *const set = sor3_data(SOR3_ED(k_colour_03FFFC) + 4u * sor3_step_other(STEP_A), 4u);
    sor3_colour(61u, set);
    sor3_colour(62u, set + 2);
}

SOR3_ADDR(k_colour_040046, 0x040096, 0x0412E6, 0x040096);

/* @routine $040046
 * One colour goes through four, every 8 frames. */
void sor3_stage_colour_040046(void) {
    if (!sor3_due(COUNT_B, 8u)) return;
    sor3_colours_send();
    sor3_colour(63u, sor3_data(SOR3_ED(k_colour_040046) + 2u * sor3_step_on(STEP_B, 4u), 2u));
}

SOR3_ADDR(k_colour_04009E, 0x0400E2, 0x041332, 0x0400E2);

/* @routine $04009E
 * A colour blinks, 4 frames on and 4 off, in the frames $40 to $7F of a count, and stays red
 * from $80. */
void sor3_stage_colour_04009E(void) {
    const uint32_t count = sor3_r8(0xFF8853);
    if (count < 0x40u || count > 0x80u) return;
    sor3_colours_send();
    if (count == 0x80u) {
        sor3_w16(0xFFFA4C, 0x000Eu);
        return;
    }
    sor3_colour(38u, sor3_data(SOR3_ED(k_colour_04009E) + ((count & 4u) >> 1), 2u));
}

SOR3_ADDR(k_colour_04015E, 0x0401AE, 0x0413FE, 0x0401AE);

/* @routine $04015E
 * One colour goes through twelve, every 4 frames. */
void sor3_stage_colour_04015E(void) {
    if (!sor3_due(COUNT_B, 4u)) return;
    sor3_colours_send();
    sor3_colour(46u, sor3_data(SOR3_ED(k_colour_04015E) + 2u * sor3_step_on(STEP_B, 12u), 2u));
}

/* Ten values for each of three colours. */
SOR3_ADDR(k_colour_0401C6, 0x040222, 0x041472, 0x040222);

/* @routine $0401C6
 * Three colours go through ten values, every 8 frames. */
void sor3_stage_colour_0401C6(void) {
    if (!sor3_due(COUNT_A, 8u)) return;
    sor3_colours_send();
    const uint8_t *const at = sor3_data(SOR3_ED(k_colour_0401C6) + 2u * sor3_step_on(STEP_A, 10u), 42u);
    sor3_colour(55u, at);
    sor3_colour(56u, at + 20);
    sor3_colour(57u, at + 40);
}

/* @routine $0404B4
 * An object of kind $C0; the caller gives its place. */
void sor3_scenery_0404B4(uint32_t object) { sor3_scenery_new(object, 0xC0u, 0x410Eu, 0x14u); }

/* @routine $0407B2
 * An object at y $90 for which the caller gives kind, look and x. */
void sor3_scenery_0407B2(uint32_t object) {
    sor3_w16(object, 2u);
    sor3_w16(object + 0x38u, 0u);
    sor3_w16(object + 0x3Cu, 0u);
    sor3_w16(object + 0x44u, 0x90u);
    sor3_w16(object + 0x0Eu, 0u);
    sor3_w16(object + 0x10u, 0xFFFFu);
    sor3_bits_on(object + 0x1Eu, 0x1Au);
    sor3_bits_on(object + 0x5Au, 0x80u);
    sor3_w16(object + 0x7Cu, 0u);
}

/* The object that the next three start from. */
enum { ORIGIN = 0xFFEC00 };

/* @routine $041334
 * An object of kind $F0 at the one in slot $FFEC00, 40 lower. */
void sor3_scenery_041334(uint32_t object) {
    sor3_scenery_new(object, 0xF0u, 0x616Bu, 0x14u);
    sor3_place(object, sor3_r16(ORIGIN + 0x40), sor3_r16(ORIGIN + 0x44));
    sor3_w16(object + 0x38u, 0xFFF4u);
    sor3_w16(object + 0x3Cu, (uint16_t)(sor3_r16(ORIGIN + 0x3C) + 0x28u));
}

/* @routine $041478
 * An object of kind $EE one line in front of the one in slot $FFEC00, moved by +$78 and +$7A. */
void sor3_scenery_041478(uint32_t object) {
    sor3_scenery_new(object, 0xEEu, 0x016Bu, 0x14u);
    sor3_place(object, sor3_r16(ORIGIN + 0x40), (uint16_t)(sor3_r16(ORIGIN + 0x44) + 1u));
    sor3_w16(object + 0x38u, (uint16_t)(sor3_r16(ORIGIN + 0x38) + sor3_r16(object + 0x78u)));
    sor3_w16(object + 0x3Cu, (uint16_t)(sor3_r16(ORIGIN + 0x3C) + sor3_r16(object + 0x7Au)));
}

/* @routine $041598
 * An object that falls from `from`, 32 under its height; the caller gives kind, place and speeds. */
void sor3_scenery_041598(uint32_t object, uint32_t from) {
    sor3_scenery(object, 0x416Bu, 0x14u);
    sor3_w16(object, 2u);
    sor3_w16(object + 0x38u, sor3_r16(from + 0x38u));
    sor3_w16(object + 0x3Cu, (uint16_t)(sor3_r16(from + 0x3Cu) + 0x20u));
    sor3_w32(object + 0x48u, 0u);
    sor3_w32(object + 0x4Cu, 6u << 12);
    sor3_w16(object + 0x0Eu, 0u);
    sor3_w16(object + 0x7Cu, 0u);
}

/* @routine $041B08
 * An object of kind $86; the caller gives its place and state. */
void sor3_scenery_041B08(uint32_t object) {
    sor3_scenery(object, 0xA5ABu, 0x1Cu);
    sor3_w16(object + 0x0Cu, 0x86u);
    sor3_w16(object + 0x0Eu, 0u);
}

/* @routine $041C32
 * An object of kind $116 from a list: state, place and two speeds. */
uint32_t sor3_scenery_041C32(uint32_t object, uint32_t list) {
    const uint8_t *const entry = sor3_data(list, 14u);
    sor3_scenery_new(object, 0x116u, 0xE44Du, 0x1Cu);
    sor3_w16(object, sor3_be16(entry));
    sor3_place(object, sor3_be16(entry + 2), sor3_be16(entry + 4));
    sor3_w32(object + 0x70u, sor3_be32(entry + 6));
    sor3_w32(object + 0x74u, sor3_be32(entry + 10));
    sor3_w32(object + 0x48u, 0u);
    sor3_w32(object + 0x4Cu, 0x1000u);
    sor3_w16(object + 0x7Cu, 0u);
    return list + 14u;
}

/* @routine $0433A8
 * An object of kind $BA that comes in from the left; the stage goes the other way from then on. */
void sor3_scenery_0433A8(uint32_t object) {
    sor3_scenery_new(object, 0xBAu, 0x418Fu, 0x16u);
    sor3_place(object, 0x20u, 0xE0u);
    sor3_w16(object + 0x3Cu, 0xFFA0u);
    sor3_w32(object + 0x48u, 0u - (3u << 12));
    sor3_w32(object + 0x4Cu, 6u << 12);
    sor3_w32(object + 0x70u, 5u << 16);
    sor3_w32(object + 0x74u, 0u - (4u << 16));
    sor3_w16(object + 0x7Cu, 0u);
    sor3_w8(0xFF8815, 2u);
}
