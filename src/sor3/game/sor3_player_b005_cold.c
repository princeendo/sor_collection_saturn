/* The battle's states, and pieces that are seldom needed. +$00 is an object's state, +$0E its
 * frame (bit 0: looks right), +$1E bit 0: its frames have run through. */
#include "sor3_b005.h"

SOR3_COLD_CODE

static bool frames_done(uint32_t object) { return (sor3_r8(object + 0x1Eu) & 1u) != 0u; }

/* @routine $005800
 * @routine $0072EC
 * @routine $0073BC
 * Set the VDP to write VRAM at a byte address. */
void sor3_vram_go(uint16_t vram) {
    sor3_dev_write(SOR3_VDP_CTRL, (0x4000u | (vram & 0x3FFFu)) << 16 | (uint32_t)vram >> 14, 4u);
}

/* @routine $005CB6 */
void sor3_battle_5cb6(uint32_t object) {
    if (!frames_done(object)) return;
    sor3_w16(object, 2u);
    sor3_w16(object + 0x0Eu, sor3_r16(object + 0x0Eu) & 1u);
}

/* @routine $005CD4
 * Go on once the other object (+$6C) is at its step 1. */
void sor3_battle_5cd4(uint32_t object) {
    if (!frames_done(object)) return;
    if (sor3_r16(sor3_r32(object + 0x6Cu) + 0x18u) == 1u) sor3_w16(object, 8u);
}

/* @routine $005CF2 */
void sor3_battle_5cf2(uint32_t object) {
    if (!frames_done(object)) return;
    sor3_w16(object, 0x0Au);
    sor3_w16(object + 0x0Eu, sor3_r16(object + 0x0Eu) & 1u);
}

/* @routine $005D10
 * Nothing. */
void sor3_battle_5d10(uint32_t object) { (void)object; }

/* @routine $005DB8 */
void sor3_battle_5db8(uint32_t object) {
    if (frames_done(object)) sor3_w16(object, 8u);
}

static void leave(uint32_t object) {
    sor3_w16(object, 0u);
    sor3_w16(object + 0x0Cu, 0u);
    sor3_w8(object + 0x58u, 0u);
    sor3_w8(object + 0x1Eu, 0u);
}

/* @routine $005DC8 */
void sor3_battle_5dc8(uint32_t object) {
    leave(object);
    sor3_w8(0xFFF517, 0xFFu);
}

/* @routine $005DDE */
void sor3_battle_5dde(uint32_t object) {
    sor3_w8(0xFFF508, 1u);
    if (!frames_done(object)) return;
    sor3_w8(0xFFF508, 0u);
    sor3_w8(0xFFF528, 0u);
    leave(object);
}

/* @routine $006F26
 * Begin both players' points (+$80) and three other fields anew. */
void sor3_battle_reset(void) {
    sor3_w16(0xFFFB0A, 0u);
    for (uint32_t player = 0xFFDF00u; player <= 0xFFE000u; player += 0x100u) {
        sor3_w8(player + 0xE7u, 0u);
        sor3_w8(player + 0xE9u, 0u);
        sor3_w32(player + 0x80u, 0u);
        sor3_w32(player + 0xEAu, 0u);
    }
}

/* @routine JP $008268
 * A random byte of Japan's battle. */
uint8_t sor3_jp_random(void) {
    const uint16_t next = (uint16_t)(5u * sor3_r16(0xFFFB0E) + 14097u);
    sor3_w16(0xFFFB0E, next);
    return (uint8_t)(next >> 8);
}

/* @routine $007B48
 * The last free one of the thirteen slots from $FFEB80 on, emptied. If all are in use, the one
 * before them, as it is. */
uint32_t sor3_slot_7b48(void) {
    uint32_t slot = 0xFFFFF180u;
    for (uint32_t n = 0u; n < 13u; n++, slot -= 0x80u) {
        if (sor3_r16(slot) != 0u) continue;
        sor3_w32(slot + 0x50u, 0u);
        sor3_w32(slot + 0x54u, 0u);
        sor3_w8(slot + 0x1Fu, 0u);
        sor3_w8(slot + 0x58u, 0u);
        sor3_w8(slot + 0x5Au, 0u);
        sor3_w8(slot + 0x5Bu, 0u);
        break;
    }
    return slot;
}

/* For each step two bytes: along the screen, and up. */
SOR3_ADDR(k_places_db38, 0x00DB76, 0x00D8A8, 0x00DB76);

/* @routine $00DB38
 * In the frame $3F the place of a player beside another by the step. */
void sor3_player_db38(uint32_t object) {
    if (sor3_r16(object + 0x0Eu) >> 1 != 0x3Fu) return;
    uint16_t step = sor3_r16(object + 0x18u);
    if (sor3_r16(object + 0x16u) == 1u) step = (uint16_t)(step - 1u);
    const uint32_t at = SOR3_ED(k_places_db38) + (uint32_t)(int32_t)(int16_t)(uint16_t)(2u * step);
    const uint8_t *const place = sor3_data(at, 2u);
    const int16_t along = (int8_t)place[0];
    sor3_w16(object + 0x38u, (uint16_t)((sor3_r8(object + 0x0Fu) & 1u) != 0u ? -along : along));
    sor3_w16(object + 0x3Cu, (uint16_t)(int8_t)place[1]);
}
