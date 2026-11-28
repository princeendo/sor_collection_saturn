/*
 * $01101A-$011120: place an object's linked object (EXP-0058). Called by
 * the object pass ($020BDC, step 3) after each large object's animation
 * tick, with A5 = the object.
 *
 * When bit 0 of the byte +$32 is clear, returns at once. Otherwise A0 =
 * the long at +$34 (the linked object; on EXP-0057's route to Jack the
 * bit was set on Donovans and on the player, which fits a held weapon) and:
 *  - the linked object's animation set +$0C = the word at +$38;
 *  - A1 = a per-animation-set table: the word at $011024 + the object's
 *    +$0C added to its own address; the word at A1 + (+$0E & $FFFE) is
 *    the offset of the animation's frame records (4 bytes per frame of
 *    +$18), and zero hides the linked object;
 *  - frame record bytes at -4, -3, -2: X offset, Y offset, flags; flags
 *    negative hides the linked object. X and Y become longs (byte << 16),
 *    X negated when the object faces left (+$0F bit 0), which also sets
 *    bit 0 of the doubled flags;
 *  - the linked object's +$20/+$24 (shadow position) = the object's, its
 *    +$5A/+$5E = the offsets plus the object's +$5A/+$5E; flags bit 4
 *    moves it one unit ($10000) down in +$24 and up in the offset; flags
 *    bit 5 turns it: +$0E = ((flags + 8) & $F) ^ 1;
 *  - its +$0E = the flags left, its position +$02/+$06 = offset +
 *    shadow position, and bit 4 of +$1E (visible) is set.
 * Hiding clears bit 4 of the linked object's +$1E.
 *
 * Registers left as the original leaves them: A0, A1, D0.W, D1 and D2 as
 * above (D1 and D2 in full on the placing path; D2.W and D0.W or D0.B on
 * the hiding paths).
 *
 * Condition codes: Z from the last bit test (BTST, BSET or BCLR); N, V
 * and C from the instruction before it; X from the last ADD/SUB/NEG.
 *
 * Cycles: the original's instruction times per path, without the RTS.
 */
#include "../native.h"
#include "sor2.h"

enum { TABLE = 0x00011024u };

/* ADD.L a + b: X N Z V C. */
static unsigned ccr_add32(uint32_t a, uint32_t b) {
    const uint32_t r = a + b;
    const unsigned c = r < a ? (NAT_C | NAT_X) : 0u;
    return nat_ccr_nz32(r) | (((~(a ^ b) & (a ^ r)) & 0x80000000u) ? NAT_V : 0u) | c;
}

/* SUB.L a - b: X N Z V C. */
static unsigned ccr_sub32(uint32_t a, uint32_t b) {
    const unsigned f = nat_ccr_cmp32(a, b);
    return f | ((f & NAT_C) ? NAT_X : 0u);
}

/* MOVE of a value with flags `nz`: V C clear, X kept. */
static unsigned ccr_move(unsigned ccr, unsigned nz) {
    return (ccr & NAT_X) | nz;
}

/* BTST/BSET/BCLR/BCHG: only Z, set when the bit was clear. */
static unsigned ccr_bit(unsigned ccr, bool was_set) {
    return (ccr & ~NAT_Z) | (was_set ? 0u : NAT_Z);
}

/* BCLR #4,$1E(A0) and the hiding paths' end. */
static uint32_t hide(m68k_t *cpu, uint32_t held, unsigned ccr, uint32_t cycles) {
    const uint8_t shown = nat_r8(cpu, held + 0x1Eu);
    nat_w8(cpu, held + 0x1Eu, (uint8_t)(shown & ~0x10u));
    nat_set_ccr(cpu, ccr_bit(ccr, (shown & 0x10u) != 0u));
    return cycles + 20u;
}

uint32_t sor2_01101a_place_linked(m68k_t *cpu) {
    const uint32_t obj = cpu->a[5];
    unsigned ccr = nat_ccr(cpu);
    if ((nat_r8(cpu, obj + 0x32u) & 0x01u) == 0u) {
        nat_set_ccr(cpu, ccr_bit(ccr, false));
        return 16u + 8u; /* BTST, BNE not taken */
    }
    uint32_t cycles = 16u + 10u; /* BTST, BNE taken */

    const uint32_t held = nat_r32(cpu, obj + 0x34u); /* MOVEA.L $34(A5),A0 */
    cpu->a[0] = held;
    const uint16_t set = nat_r16(cpu, obj + 0x38u); /* MOVE.W $38(A5),$0C(A0) */
    nat_w16(cpu, held + 0x0Cu, set);
    const uint16_t anim_set = nat_r16(cpu, obj + 0x0Cu); /* MOVE.W $0C(A5),D0 */
    uint32_t table = TABLE + nat_sx16(anim_set);           /* LEA (-$4C,PC,D0.W),A1 */
    table += nat_sx16(nat_r16(cpu, table));                /* ADDA.W (A1),A1 */
    cpu->a[1] = table;
    const uint16_t anim = nat_r16(cpu, obj + 0x0Eu) & 0xFFFEu; /* MOVE.W, ANDI.W #$FFFE */
    cpu->d[0] = nat_with_w(cpu->d[0], anim);
    const uint16_t offset = nat_r16(cpu, table + nat_sx16(anim)); /* MOVE.W (A1,D0.W),D2 */
    cpu->d[2] = nat_with_w(cpu->d[2], offset);
    cycles += 16u + 20u + 12u + 12u + 12u + 12u + 8u + 14u;
    if (offset == 0u) { /* BEQ taken: N clear, Z set, V C clear */
        return hide(cpu, held, ccr_move(ccr, NAT_Z), cycles + 10u);
    }
    cycles += 12u; /* BEQ not taken */

    const uint16_t frames_left = nat_r16(cpu, obj + 0x18u);
    const uint16_t step = (uint16_t)(frames_left * 4u);        /* ADD.W D0,D0 twice */
    const uint16_t index = (uint16_t)(offset + anim + step);  /* ADD.W D0,D2 twice */
    ccr = (ccr & ~0x1Fu) | nat_ccr_add16((uint16_t)(offset + anim), step);
    cpu->d[0] = nat_with_w(cpu->d[0], step);
    cpu->d[2] = nat_with_w(cpu->d[2], index);
    const uint32_t record = table + nat_sx16(index);
    const uint8_t flags = nat_r8(cpu, record - 2u); /* MOVE.B -2(A1,D2.W),D0 */
    cpu->d[0] = nat_with_b(cpu->d[0], flags);
    cycles += 4u + 12u + 4u + 4u + 4u + 14u;
    if ((flags & 0x80u) != 0u) { /* BMI taken */
        return hide(cpu, held, ccr_move(ccr, NAT_N), cycles + 10u);
    }
    cycles += 12u; /* BMI not taken */

    const uint8_t dx = nat_r8(cpu, record - 4u); /* MOVE.B -4(A1,D2.W),D1 */
    const uint8_t dy = nat_r8(cpu, record - 3u); /* MOVE.B -3(A1,D2.W),D2 */
    /* EXT.W x3, SWAP x2, CLR.W x2: the offsets as 16.16 longs. */
    uint32_t x = (uint32_t)(int32_t)(int8_t)dx << 16;
    uint32_t y = (uint32_t)(int32_t)(int8_t)dy << 16;
    uint16_t d0 = (uint16_t)(int16_t)(int8_t)flags;
    ccr = (ccr & ~0x1Fu) | nat_ccr_add16(d0, d0); /* ADD.W D0,D0 */
    d0 = (uint16_t)(d0 * 2u);
    cycles += 14u + 14u + 4u + 4u + 4u + 4u + 4u + 4u + 4u + 4u + 16u;
    if ((nat_r8(cpu, obj + 0x0Fu) & 0x01u) == 0u) { /* BTST #0,$0F(A5); BEQ taken */
        cycles += 10u;
    } else {
        ccr = (ccr & ~0x1Fu) | ccr_sub32(0u, x); /* NEG.L D1 */
        x = 0u - x;
        ccr = ccr_bit(ccr, (d0 & 0x01u) != 0u); /* BSET #0,D0 */
        d0 |= 0x01u;
        cycles += 8u + 6u + 10u;
    }

    const uint32_t shadow_x = nat_r32(cpu, obj + 0x20u); /* MOVE.L $20(A5),$20(A0) */
    nat_w32(cpu, held + 0x20u, shadow_x);
    const uint32_t shadow_y = nat_r32(cpu, obj + 0x24u); /* MOVE.L $24(A5),$24(A0) */
    nat_w32(cpu, held + 0x24u, shadow_y);
    const uint32_t base_x = nat_r32(cpu, obj + 0x5Au); /* ADD.L $5A(A5),D1 */
    x += base_x;
    const uint32_t base_y = nat_r32(cpu, obj + 0x5Eu); /* ADD.L $5E(A5),D2 */
    ccr = (ccr & ~0x1Fu) | ccr_add32(y, base_y);
    y += base_y;
    cycles += 28u + 28u + 18u + 18u + 12u; /* ..., BCLR #4,D0 */
    const bool down = (d0 & 0x10u) != 0u;
    d0 &= (uint16_t)~0x10u;
    if (!down) { /* BEQ taken */
        ccr = ccr_bit(ccr, false);
        cycles += 10u;
    } else {
        const uint32_t lower = nat_r32(cpu, held + 0x24u); /* SUBI.L #$10000,$24(A0) */
        nat_w32(cpu, held + 0x24u, lower - 0x10000u);
        ccr = (ccr & ~0x1Fu) | ccr_add32(y, 0x10000u); /* ADDI.L #$10000,D2 */
        y += 0x10000u;
        cycles += 8u + 32u + 16u;
    }
    nat_w32(cpu, held + 0x5Au, x); /* MOVE.L D1,$5A(A0) */
    nat_w32(cpu, held + 0x5Eu, y); /* MOVE.L D2,$5E(A0) */
    cycles += 16u + 16u + 12u;      /* ..., BCLR #5,D0 */
    const bool turn = (d0 & 0x20u) != 0u;
    d0 &= (uint16_t)~0x20u;
    if (!turn) { /* BEQ taken */
        ccr = ccr_bit((ccr & NAT_X) | nat_ccr_nz32(y), false);
        cycles += 10u;
    } else {
        ccr = (ccr & ~0x1Fu) | nat_ccr_add16(d0, 8u); /* ADDQ.W #8,D0 */
        d0 = (uint16_t)((d0 + 8u) & 0x000Fu);          /* ANDI.W #$F,D0 */
        ccr = ccr_bit(ccr_move(ccr, nat_ccr_nz16(d0)), (d0 & 0x01u) != 0u); /* BCHG #0,D0 */
        d0 ^= 0x01u;
        cycles += 8u + 4u + 8u + 10u;
    }
    cpu->d[0] = nat_with_w(cpu->d[0], d0);
    nat_w16(cpu, held + 0x0Eu, d0); /* MOVE.W D0,$0E(A0) */
    x += nat_r32(cpu, held + 0x20u); /* ADD.L $20(A0),D1 */
    nat_w32(cpu, held + 0x02u, x);   /* MOVE.L D1,$02(A0) */
    const uint32_t final_y = nat_r32(cpu, held + 0x24u); /* ADD.L $24(A0),D2 */
    const unsigned x_flag = ccr_add32(y, final_y) & NAT_X;
    y += final_y;
    nat_w32(cpu, held + 0x06u, y); /* MOVE.L D2,$06(A0) */
    cpu->d[1] = x;
    cpu->d[2] = y;
    const uint8_t shown = nat_r8(cpu, held + 0x1Eu); /* BSET #4,$1E(A0) */
    nat_w8(cpu, held + 0x1Eu, (uint8_t)(shown | 0x10u));
    nat_set_ccr(cpu, ccr_bit(x_flag | nat_ccr_nz32(y), (shown & 0x10u) != 0u));
    return cycles + 12u + 18u + 16u + 18u + 16u + 20u;
}
