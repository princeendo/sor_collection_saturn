/* Pieces that many objects use. +$0C is an object's kind, +$0E its frame (bit 0: looks
 * right), +$40 and +$44 its place, +$48 and +$50 a speed. */
#include <string.h>

#include "sor3_b014.h"

enum { CAMERA_X = 0xFFF710, PALETTE = 0xFFFA00 };

/* The cry of a kind that was hit: a sample's number, for the kinds $00 to $4E but $18. */
SOR3_ADDR(k_voices, 0x023A80, 0x0247EE, 0x023A80);
SOR3_VALUE(uint32_t, k_voice, 0x00FF0200, 0x00810200, 0x00FF0200);

/* @routine $023A54
 * @routine JP $0247C2 */
void sor3_hit_voice(uint32_t object) {
    const uint32_t kind = sor3_r16(object + 0x0Cu);
    if (kind == 0x18u || kind > 0x4Eu) return;
    (void)sor3_sound_request(SOR3_ED(k_voice) | *sor3_data(SOR3_ED(k_voices) + kind / 2u, 1u));
}

/* @routine $023B30 */
void sor3_foe_restart(uint32_t object) {
    sor3_w16(object + 0xCEu, 0u);
    sor3_w16(object + 0xD0u, 0u);
    sor3_w8(object + 0x58u, (sor3_r8(object + 0x58u) & 0x4Fu) | 0x80u);
    sor3_w16(object + 0x3Cu, 0u);
    sor3_w16(object + 0x0Eu, sor3_r16(object + 0x0Eu) & 1u);
    sor3_w16(object, 2u);
}

/* @routine $024080
 * Keep the first palette line in the sixth's place and blank the second, for an object that
 * flashes. True: another one has it. */
bool sor3_flash_busy(uint32_t object) {
    const uint8_t busy = sor3_r8(0xFFF574);
    sor3_w8(0xFFF574, busy | 0x80u);
    if ((busy & 0x80u) != 0u) return true;
    memset(&g_wram[(PALETTE + 0x20) & 0xFFFF], 0, 0x20u);
    memcpy(&g_wram[(PALETTE + 0xA0) & 0xFFFF], &g_wram[PALETTE & 0xFFFF], 0x20u);
    sor3_w8(0xFFF500, 1u);
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | 0x10u);
    sor3_w8(object + 0x0Au, sor3_r8(object + 0x0Au) | 0x20u);
    sor3_w8(0xFFF50B, 0u);
    sor3_w8(0xFFF50C, 0u);
    return false;
}

/* Per kind the address of its boxes: 8 bytes each, for looking left and right. */
SOR3_ADDR(k_boxes, 0x04CF02, 0x04B644, 0x04CF02);

/* @routine $0242E6
 * The box in which an object can be hit, from its frame: +$28 left, right, far and near. */
void sor3_object_box(uint32_t object) {
    const uint32_t box = sor3_r8(object + 0x32u);
    if (box == 0u) {
        sor3_w32(object + 0x28u, 0u);
        sor3_w32(object + 0x2Cu, 0u);
        return;
    }
    const uint32_t kind = SOR3_ED(k_boxes) + (uint32_t)(int16_t)(uint16_t)(2u * sor3_r16(object + 0x0Cu));
    const uint32_t boxes = sor3_be32(sor3_data(kind, 4u));
    const uint8_t *const b = sor3_data(boxes + 8u * box + 4u * (sor3_r8(object + 0x0Fu) & 1u), 4u);
    const uint16_t left = (uint16_t)(sor3_r16(object + 2u) + (int8_t)b[0]);
    const uint16_t far = (uint16_t)(sor3_r16(object + 6u) + (int8_t)b[2]);
    sor3_w16(object + 0x28u, left);
    sor3_w16(object + 0x2Au, (uint16_t)(left + (int8_t)b[1]));
    sor3_w16(object + 0x2Cu, far);
    sor3_w16(object + 0x2Eu, (uint16_t)(far + (int8_t)b[3]));
}

/* @routine $024C22
 * False for the kind $06 in six of its frames. */
bool sor3_frame_unlisted(uint32_t object) {
    if (object == 0u) return true; /* there the original reads a vector, which is no 6 */
    if (sor3_r16(object + 0x0Cu) != 6u) return true;
    switch (sor3_r16(object + 0x0Eu) & 0xFFFEu) {
    case 0x5Eu: case 0x60u: case 0x62u: case 0x8Au: case 0x8Cu: case 0x8Eu: return false;
    default: return true;
    }
}

/* @routine $0253F8 */
bool sor3_off_screen(uint32_t object) {
    const int16_t x = (int16_t)(uint16_t)(sor3_r16(object + 0x40u) - sor3_r16(CAMERA_X));
    return x <= -8 || x > 0x148;
}

/* @routine $02554C
 * Whether an object is a player who has chosen character 3. */
bool sor3_player_kind3(uint32_t object) {
    object &= 0xFFFFu;
    if (object >= 0xE100u) return false;
    return sor3_r8(object == 0xDF00u ? 0xFFFF24 : 0xFFFF2A) == 3u;
}

/* @routine $0255B2 */
bool sor3_kind_34(uint32_t object) { return sor3_r16(object + 0x0Cu) == 0x34u; }

/* @routine $0268F8
 * Nothing. */
void sor3_foe_268f8(uint32_t object) { (void)object; }

/* Whether an object in this state takes its other part along. */
static bool follows(uint32_t object) {
    const int16_t state = (int16_t)sor3_r16(object);
    return state >= 0x0C || state <= 4;
}

/* @routine $0268FA
 * Put an object's other part (+$70) at its place, 8 to the right. */
void sor3_part_follow(uint32_t object) {
    const uint32_t part = sor3_r16_address(object + 0x70u);
    if (!follows(object)) return;
    sor3_w32(part + 0x40u, sor3_r32(object + 0x40u));
    sor3_w16(part + 0x40u, (uint16_t)(sor3_r16(part + 0x40u) + 8u));
    sor3_w32(part + 0x44u, sor3_r32(object + 0x44u));
    sor3_w32(part + 2u, sor3_r32(object + 2u));
    sor3_w16(part + 2u, (uint16_t)(sor3_r16(part + 2u) + 8u));
    sor3_w32(part + 6u, sor3_r32(object + 6u));
}

/* @routine $026CE8
 * Left of the screen's right part an object that goes left moves the picture instead. True:
 * the picture is at its left end. */
bool sor3_scroll_push(uint32_t object) {
    const uint16_t camera = sor3_r16(CAMERA_X);
    if (camera == 0u) return true;
    if ((uint16_t)(sor3_r16(object + 0x40u) - camera) >= 0xF0u) return false;
    const uint32_t speed = sor3_r32(object + 0x50u);
    if ((speed & 0x80000000u) == 0u) return false;
    sor3_w32(object + 0x50u, 0u);
    sor3_w32(0xFFF70C, speed);
    return false;
}

/* @routine JP $02793A
 * Japan puts the object at its other part's place instead, $80 to the right. */
void sor3_jp_part_follow(uint32_t object) {
    const uint32_t part = sor3_r16_address(object + 0x70u);
    if (!follows(part)) return;
    sor3_w32(object + 0x40u, sor3_r32(part + 0x40u));
    sor3_w16(object + 0x40u, (uint16_t)(sor3_r16(object + 0x40u) + 0x80u));
    sor3_w32(object + 0x44u, sor3_r32(part + 0x44u));
    sor3_w32(object + 2u, sor3_r32(part + 2u));
    sor3_w32(object + 6u, sor3_r32(part + 6u));
}

/* @routine $026DEA
 * Nothing. */
void sor3_foe_26dea(uint32_t object) { (void)object; }

/* @routine $026E1C
 * Whether the second player is not in the game, or in a state that leaves him out. */
bool sor3_other_away(void) {
    const uint16_t state = sor3_r16(0xFFE000);
    if (state == 0u) return true;
    if (state >= 6u && ((int16_t)state <= 0x0A || (int16_t)state >= 0x58)) return true;
    return sor3_r16(0xFFE05C) != 0u;
}

/* @routine $02757E */
void sor3_foe_turn(uint32_t object) {
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) & 0x7Fu);
    if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
    sor3_w16(object + 0x5Cu, 0x1Eu);
    sor3_w8(object + 0xDEu, sor3_r8(object + 0xDEu) & 0xFEu);
    sor3_w8(object + 0x58u, (sor3_r8(object + 0x58u) & 0x4Fu) | 0x80u);
    sor3_w16(object + 0xCEu, 0u);
    sor3_w16(object + 0xD0u, 0u);
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) ^ 1u);
    sor3_w16(object, 2u);
}

/* @routine $0279DA
 * Go on at the speed so far, and gain up to the object's most (+$FF). */
void sor3_speed_up(uint32_t object) {
    const uint32_t speed = sor3_r32(object + 0x48u);
    sor3_w32(object + 0x50u, (sor3_r8(object + 0x0Fu) & 1u) != 0u ? speed : 0u - speed);
    const uint32_t most = (uint32_t)sor3_r8(object + 0xFFu) << 12;
    const uint32_t next = speed + 0x10000u;
    sor3_w32(object + 0x48u, next < most ? next : most);
}

/* @routine $027C4C
 * Blink for a time, then leave the game. */
void sor3_blink_away(uint32_t object) {
    const uint16_t left = (uint16_t)(sor3_r16(object + 0x68u) - 1u);
    sor3_w16(object + 0x68u, left);
    if (left == 0u) {
        sor3_w16(object, 0u);
        sor3_w8(object + 0x1Eu, 0u);
        return;
    }
    const uint8_t flags = sor3_r8(object + 0x1Eu);
    sor3_w8(object + 0x1Eu, (left & 2u) != 0u ? flags | 0x10u : flags & 0xEFu);
}

/* @routine $027D92
 * Wait for a time, then leave the game. */
void sor3_wait_away(uint32_t object) {
    const uint16_t left = sor3_r16(object + 0x68u);
    sor3_w16(object + 0x68u, (uint16_t)(left - 1u));
    if (left != 0u) return;
    sor3_w16(object, 0u);
    sor3_w8(object + 0x1Eu, 0u);
}

SOR3_ADDR(k_throws, 0x028632, 0x029B40, 0x028632);

/* @routine $0285DE
 * Throw an object's other part (+$9E) the way it looks, from a height by its frame. */
void sor3_part_throw(uint32_t object) {
    const uint32_t part = sor3_r16_address(object + 0x9Eu);
    sor3_w32(part + 0x40u, sor3_r32(object + 0x40u));
    sor3_w32(part + 0x44u, sor3_r32(object + 0x44u));
    const uint16_t right = sor3_r16(object + 0x0Eu) & 1u;
    sor3_w16(part + 0x0Eu, (uint16_t)((sor3_r16(part + 0x0Eu) & 0xFFFEu) | right));
    const uint32_t entry = SOR3_ED(k_throws) + (((sor3_r16(object + 0x1Au) - 2u) & 0xFFFFu) >> 2);
    const uint16_t height = (uint16_t)(sor3_r16(object + 0x3Cu) - 0x18u + sor3_be16(sor3_data(entry, 2u)));
    sor3_w16(part + 0x3Cu, height);
    sor3_w16(part + 0x38u, 0x14u);
    if (right == 0u) sor3_w32(part + 0x38u, 0u - sor3_r32(part + 0x38u));
}
