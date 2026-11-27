/*
 * $00EFA0: one step of an enemy's walk in one of eight directions
 * (EXP-0046).
 *
 * Input: A2 the enemy, D3.W its walking animation. The direction is
 * +$D2 & 7 and the speed +$D6 (a word, in 1/16 pixel: the step is
 * speed << 12 in 16.16). A table beside the code ($00EF90: dY, dX bytes
 * per direction, each -1, 0 or 1) gives the signs; the step is added to
 * the velocity at +$44 (Y) and +$40 (X). The animation request +$0E keeps
 * its facing bit and gets D3.W when the enemy walks the way it faces (or
 * does not move in X), else 2 (walking backwards). Then $00EDDC applies
 * the velocity inside the walkable area; when that clamped X, or the
 * position did not change, the walk counter +$D0 is cleared.
 *
 * Needs: the enemy and A7 in work RAM; otherwise it hands itself back to
 * the 68000 code before anything changes (nat_decline).
 *
 * Registers left as the original leaves them: as $00EDDC leaves them
 * (sor2_00eddc.c), except that D6 and D7 are saved and restored around it,
 * and the upper words of D1 and D2 are this routine's (the X step, and the
 * speed in 16.16). The saved D6/D7 and the return address of the call to
 * $00EDDC stay below A7.
 *
 * Condition codes: X from $00EDDC; Z set when the counter was cleared,
 * else N Z V C of the CMP.L that found the position changed.
 *
 * Cycles: the original's instruction times summed per path, $00EDDC's
 * included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x0000EFA0u,
    STEP_SIGNS = 0x0000EF90u, /* in the cartridge, beside the code */
};

/*
 * The step in one axis from its sign byte (CMP.B against 0 decides: equal,
 * negative result, or positive result); `cycles` gets its time.
 */
static uint32_t step_for(uint8_t sign, uint32_t step, uint32_t *cycles) {
    *cycles += 4u + 14u; /* MOVEQ #0,D1, CMP.B */
    const uint8_t r = (uint8_t)(0u - sign);
    if (r == 0u) {
        *cycles += 10u;
        return 0u;
    }
    if ((r & 0x80u) != 0u) {
        *cycles += 12u + 10u + 4u;
        return step;
    }
    *cycles += 12u + 12u + 4u + 6u + 10u;
    return 0u - step;
}

uint32_t sor2_00efa0_walk_step(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    const uint32_t obj = cpu->a[2];
    const uint32_t sp = cpu->a[7] - 4u; /* the original's A7: the hook pushes no return address */
    if (ram == 0 || !nat_in_wram(obj) || !nat_in_wram(sp)) {
        return nat_decline(cpu, ENTRY);
    }
    uint32_t cycles = 12u + 4u + 12u + 4u + 16u + 8u + 4u;
    const uint16_t direction = (uint16_t)((nat_ram_r16(ram, obj + 0xD2u) & 7u) * 2u);
    const uint32_t speed = (uint32_t)((int32_t)((uint32_t)nat_ram_r16(ram, obj + 0xD6u) << 16) >> 4);
    const uint32_t signs = STEP_SIGNS + direction;

    const uint32_t step_y = step_for(nat_r8(cpu, signs), speed, &cycles);
    nat_ram_w32(ram, obj + 0x44u, nat_ram_r32(ram, obj + 0x44u) + step_y);
    const uint32_t step_x = step_for(nat_r8(cpu, signs + 1u), speed, &cycles);
    nat_ram_w32(ram, obj + 0x40u, nat_ram_r32(ram, obj + 0x40u) + step_x);
    cycles += 24u + 24u + 8u + 20u; /* ADD.L, ADD.L, MOVE.W #2, ANDI.W */

    /* The animation: walking the way it faces, or backwards. */
    const uint16_t facing = (uint16_t)(nat_ram_r16(ram, obj + 0x0Eu) & 1u);
    const bool backwards = facing != 0u ? (step_x & 0x80000000u) == 0u : (step_x & 0x80000000u) != 0u;
    if (facing != 0u) {
        cycles += 10u + 4u + (backwards ? 10u : 12u + 4u);
    } else {
        cycles += 12u + 4u + (backwards ? 10u : 12u + 10u + 4u);
    }
    nat_ram_w16(ram, obj + 0x0Eu, (uint16_t)(facing | (backwards ? 2u : (uint16_t)cpu->d[3])));

    /* MOVEM.L D6-D7,-(A7); BSR $00EDDC; MOVEM.L (A7)+,D6-D7 */
    const uint32_t old_x = nat_ram_r32(ram, obj + 0x20u);
    const uint32_t old_y = nat_ram_r32(ram, obj + 0x24u);
    nat_ram_w32(ram, sp - 8u, old_x);
    nat_ram_w32(ram, sp - 4u, old_y);
    nat_ram_w32(ram, sp - 12u, 0x0000F020u);
    cpu->d[1] = step_x;
    cpu->d[2] = speed;
    cycles += 16u + 16u + 16u + 24u + 18u + 16u + 28u + 4u; /* OR.W ... TST.B, the RTS included */
    /* $00EDDC as C at the original's depth (below the saved D6/D7), so its
     * hand-back, if any, runs where the original's BSR would. */
    const uint32_t hook_sp = cpu->a[7];
    cpu->a[7] = sp - 8u;
    cycles += sor2_00eddc_move_in_area(cpu);
    cpu->a[7] = hook_sp;
    if (cpu->faulted) {
        return 0u;
    }
    cpu->d[6] = old_x;
    cpu->d[7] = old_y;

    const unsigned x = nat_ccr(cpu) & NAT_X;
    bool stuck;
    if ((uint8_t)cpu->d[5] != 0u) {
        stuck = true;
        cycles += 10u;
    } else {
        const uint32_t new_x = nat_ram_r32(ram, obj + 0x20u);
        cycles += 8u + 18u;
        if (new_x != old_x) {
            nat_set_ccr(cpu, x | nat_ccr_cmp32(old_x, new_x));
            return cycles + 10u;
        }
        const uint32_t new_y = nat_ram_r32(ram, obj + 0x24u);
        cycles += 8u + 18u;
        if (new_y != old_y) {
            nat_set_ccr(cpu, x | nat_ccr_cmp32(old_y, new_y));
            return cycles + 10u;
        }
        stuck = true;
        cycles += 8u;
    }
    if (stuck) {
        nat_ram_w16(ram, obj + 0xD0u, 0u);
        cycles += 16u;
    }
    nat_set_ccr(cpu, x | NAT_Z);
    return cycles;
}
