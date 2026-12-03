/*
 * $00F06A: every eighth frame, an enemy turns to face its target (task
 * 10, EXP-0050 batch 4). Called from enemy handlers ($013DD8, $013E18,
 * $0165C6, $0165FE) after $00F234 left D1 (bit 0: the target not to the
 * left).
 *
 * D4.B = the frame counter $FFFC11 & 7; when that is 0, D4.W = D1.W & 1
 * and bit 0 of the object's +$0E (facing) takes it.
 *
 * Registers left as the original leaves them: D4 as above.
 *
 * Condition codes: N Z of D4.B (other frames) or of the new +$0E word; V
 * and C clear; X as on entry.
 *
 * Cycles: 30, or 80 when it turns.
 */
#include "../native.h"
#include "sor2.h"

enum {
    FRAME_COUNT = 0xFFFFFC11u,
};

uint32_t sor2_00f06a_face_target(m68k_t *cpu) {
    const unsigned x = nat_ccr(cpu) & NAT_X;
    const uint8_t phase = (uint8_t)(nat_r8(cpu, FRAME_COUNT) & 7u);
    cpu->d[4] = nat_with_b(cpu->d[4], phase);
    if (phase != 0u) {
        nat_set_ccr(cpu, x | nat_ccr_nz8(phase));
        return 12u + 8u + 10u; /* MOVE.B, ANDI.B, BNE.W */
    }
    const uint16_t facing = (uint16_t)(nat_dw(cpu, 1u) & 1u);
    cpu->d[4] = nat_with_w(cpu->d[4], facing);
    const uint32_t field = cpu->a[2] + 0x0Eu;
    nat_w16(cpu, field, (uint16_t)(nat_r16(cpu, field) & 0xFFFEu));
    const uint16_t turned = (uint16_t)(nat_r16(cpu, field) | facing);
    nat_w16(cpu, field, turned);
    nat_set_ccr(cpu, x | nat_ccr_nz16(turned));
    /* MOVE.B, ANDI.B, BNE.W not taken, MOVE.W, ANDI.W, ANDI.W, OR.W */
    return 12u + 8u + 12u + 4u + 20u + 8u + 16u;
}
