/*
 * $00F234: an enemy picks the player it goes for (EXP-0046).
 *
 * Input: A2 the enemy. It keeps its target at +$D8 (a player object, $FFEF00
 * or $FFF000) and a countdown at +$DC. Each call counts down; while the
 * count is not negative and the target is still in play (its state word
 * +$00 nonzero and below $32), the enemy keeps it. Otherwise it picks the
 * nearer of the players in play ($00E610 tests $FFEF00, $00E624 $FFF000:
 * carry clear when in play), by |dX| + |dY| on the positions at +$20/+$24
 * (the first player on a tie), stores it and restarts the count at $1E.
 * With no player in play the count is cleared and the routine returns with
 * carry set.
 *
 * $00F342 (sor2_00f342.c) is the same with stricter rules (see there); the
 * shared code is sor2_nearest_player here.
 *
 * Outputs (carry clear): A0 the target, D0.W |dX| + |dY|, D2.W |dX|, D3.W
 * |dY|, D1 = bit 0 target not to the left, bit 1 target not above, bit 2
 * the two face different ways (bit 0 of +$0E). With carry set: D1 = $F,
 * A0 = $FFEF00, D2 = D3 = -1.
 *
 * Only one player was in play on EXP-0042's route; the paths with the
 * second player, or none, were checked by replay with the players' state
 * words changed in the captures (EXP-0046).
 *
 * Needs: the enemy in work RAM, and A7 in work RAM; otherwise it hands
 * itself back to the 68000 code before anything changes (nat_decline).
 *
 * Registers left as the original leaves them: D0, D2, D3 low words (D2 and
 * D3 all of them, -1 in the upper word, when the target is picked anew), D1,
 * A0. D4-D7 and A1 are saved and restored; their copies, and the return
 * address of the last call to $00E610/$00E624, stay below A7 as the
 * original leaves them.
 *
 * Condition codes: carry clear: N and Z of D1.W, X clear (the last LSL);
 * carry set: Z and C set, X from the count's SUBQ.
 *
 * Cycles: the original's instruction times summed per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    IN_PLAY_LIMIT = 0x32u,
    RECHECK = 0x1Eu,
    SAVED_BYTES = 20u, /* MOVEM.L D4-D7/A1 */
};

/* One variant's return addresses and instruction times. */
typedef struct {
    bool strict;
    uint32_t ret_test1;          /* after BSR $00E610 */
    uint32_t ret_test2_after1;   /* after BSR $00E624 once player 1 is taken */
    uint32_t ret_test2_alone;    /* after BSR $00E624 when player 1 is not */
} variant_t;

static const variant_t VARIANTS[2] = {
    { false, 0x0000F290u, 0x0000F2C0u, 0x0000F2CEu },
    { true, 0x0000F3C0u, 0x0000F3FAu, 0x0000F412u },
};

typedef struct {
    m68k_t *cpu;
    uint8_t *ram;
    uint32_t self;
    uint32_t sp; /* the original's A7 on entry: the hook's A7 - 4 (its return address there) */
    uint32_t cycles;
} ctx_t;

/*
 * BSR to $00E610 or $00E624 for the player object at `player`: true (carry
 * clear) when its state word is nonzero and below $32. Pushes the return
 * address below the saved registers as the BSR does.
 */
static bool call_in_play(ctx_t *c, uint32_t player, uint32_t ret) {
    nat_ram_w32(c->ram, c->sp - SAVED_BYTES - 4u, ret);
    const uint16_t state = nat_ram_r16(c->ram, player);
    c->cycles += 18u + 12u + 16u; /* BSR, TST.W, RTS */
    if (state == 0u) {
        c->cycles += 10u + 20u; /* BEQ, ORI #1,CCR */
        return false;
    }
    c->cycles += 8u + 16u + 10u + 20u; /* BEQ, CMPI.W, BCC, ANDI/ORI CCR */
    if (state >= IN_PLAY_LIMIT) {
        return false;
    }
    c->cycles -= 2u; /* the BCC not taken */
    return true;
}

/*
 * |dX| and |dY| from the enemy to `target`, clearing bit `bit` of D1 when
 * dX is negative and bit `bit` + 1 when dY is.
 */
static void offset_to(ctx_t *c, uint32_t target, uint16_t *adx, uint16_t *ady, uint32_t *d1, unsigned bit) {
    const uint16_t dx = (uint16_t)(nat_r16(c->cpu, target + 0x20u) - nat_ram_r16(c->ram, c->self + 0x20u));
    const uint16_t dy = (uint16_t)(nat_r16(c->cpu, target + 0x24u) - nat_ram_r16(c->ram, c->self + 0x24u));
    c->cycles += 12u + 12u + 12u + 12u; /* MOVE.W, MOVE.W, SUB.W, SUB.W */
    if ((dx & 0x8000u) != 0u) {
        *adx = (uint16_t)(0u - dx);
        *d1 &= ~(1u << bit);
        c->cycles += 8u + 4u + 12u; /* BPL, NEG.W, BCLR */
    } else {
        *adx = dx;
        c->cycles += 10u;
    }
    if ((dy & 0x8000u) != 0u) {
        *ady = (uint16_t)(0u - dy);
        *d1 &= ~(2u << bit);
        c->cycles += 8u + 4u + 12u;
    } else {
        *ady = dy;
        c->cycles += 10u;
    }
}

uint32_t sor2_nearest_player(m68k_t *cpu, bool strict) {
    uint8_t *const ram = nat_wram(cpu);
    const variant_t *const v = &VARIANTS[strict ? 1 : 0];
    ctx_t c = { cpu, ram, cpu->a[2], cpu->a[7] - 4u, 0u };
    if (ram == 0 || !nat_in_wram(c.self) || !nat_in_wram(c.sp)) {
        return nat_decline(cpu, strict ? 0x0000F342u : 0x0000F234u);
    }
    /* MOVEM.L D4-D7/A1,-(A7) */
    for (unsigned i = 0u; i < 4u; i++) {
        nat_ram_w32(ram, c.sp - SAVED_BYTES + 4u * i, cpu->d[4u + i]);
    }
    nat_ram_w32(ram, c.sp - 4u, cpu->a[1]);

    uint32_t d0 = cpu->d[0];
    uint32_t d1 = 0x0Fu;
    uint32_t d2 = cpu->d[2];
    uint32_t d3 = cpu->d[3];
    uint32_t a0 = cpu->a[0];
    const uint16_t count = nat_ram_r16(ram, c.self + 0xDCu);
    nat_ram_w16(ram, c.self + 0xDCu, (uint16_t)(count - 1u));
    const unsigned x_count = nat_ccr_sub16(count, 1u) & NAT_X;
    c.cycles = 48u + 4u + 16u; /* MOVEM, MOVEQ, SUBQ */

    bool found = false;
    if (((uint16_t)(count - 1u) & 0x8000u) != 0u) {
        c.cycles += 10u;
    } else {
        /* Keep the target while it is in play. */
        a0 = nat_ram_r32(ram, c.self + 0xD8u);
        const uint16_t state = nat_r16(cpu, a0);
        d0 = nat_with_w(d0, state);
        c.cycles += 12u + 16u + 12u; /* BMI, MOVEA.L, MOVE.W */
        bool keep = false;
        if (state == 0u) {
            c.cycles += 10u;
        } else if (c.cycles += 12u + 8u, state >= IN_PLAY_LIMIT) {
            c.cycles += 10u;
        } else if (!strict) {
            c.cycles += 12u;
            keep = true;
        } else {
            /* $00F342: not in states $0A, $06 or $08. */
            c.cycles += 12u + 8u;
            if (state == 0x0Au) {
                c.cycles += 10u;
            } else if (c.cycles += 12u + 8u, state == 0x06u) {
                c.cycles += 10u;
            } else if (c.cycles += 12u + 8u, state == 0x08u) {
                c.cycles += 10u;
            } else {
                c.cycles += 12u;
                keep = true;
            }
        }
        if (keep) {
            uint16_t adx;
            uint16_t ady;
            offset_to(&c, a0, &adx, &ady, &d1, 0u);
            d2 = nat_with_w(d2, adx);
            d3 = nat_with_w(d3, ady);
            d0 = nat_with_w(d0, (uint16_t)(adx + ady));
            d1 &= 3u;
            c.cycles += 4u + 4u + 8u + 10u; /* MOVE.W, ADD.W, ANDI.B, BRA */
            found = true;
        }
    }

    if (!found) {
        /* Pick the nearer player in play. */
        a0 = PLAYER1;
        d2 = 0xFFFFFFFFu;
        d3 = 0xFFFFFFFFu;
        c.cycles += 8u + 8u + 4u + 4u; /* LEA, LEA, MOVEQ #-1,D2, MOVEQ #-1,D3 */
        uint16_t d4 = (uint16_t)cpu->d[4];
        uint16_t d5 = (uint16_t)cpu->d[5];
        uint16_t d6 = (uint16_t)cpu->d[6];
        uint16_t d7 = (uint16_t)cpu->d[7];

        bool first = true;
        if (strict) {
            c.cycles += 16u;
            if ((nat_ram_r8(ram, PLAYER1 + 0x49u) & 0x80u) == 0u) {
                first = false;
                c.cycles += 10u;
            } else {
                c.cycles += 12u;
            }
        }
        if (first) {
            first = call_in_play(&c, PLAYER1, v->ret_test1);
            c.cycles += first ? 12u : 10u; /* BCS.W */
        }
        bool second;
        if (first) {
            offset_to(&c, PLAYER1, &d4, &d5, &d1, 0u);
            d0 = nat_with_w(d0, d4);
            d2 = nat_with_w(d2, (uint16_t)(d4 + d5));
            c.cycles += 4u + 4u + 4u; /* MOVE.W, MOVE.W, ADD.W */
            second = true;
            if (strict) {
                c.cycles += 16u;
                if ((nat_ram_r8(ram, PLAYER2 + 0x49u) & 0x80u) == 0u) {
                    second = false;
                    c.cycles += 10u;
                } else {
                    c.cycles += 12u;
                }
            }
            if (second) {
                second = call_in_play(&c, PLAYER2, v->ret_test2_after1);
                /* BCC.W to player 2, else BRA.W to the comparison */
                c.cycles += second ? 10u : 12u + 10u;
            }
        } else {
            second = true;
            if (strict) {
                c.cycles += 16u;
                if ((nat_ram_r8(ram, PLAYER2 + 0x49u) & 0x80u) == 0u) {
                    second = false;
                    c.cycles += 10u;
                } else {
                    c.cycles += 12u;
                }
            }
            if (second) {
                second = call_in_play(&c, PLAYER2, v->ret_test2_alone);
                c.cycles += second ? 12u : 10u; /* BCS.W */
            }
            if (!second) {
                /* No player in play. */
                nat_ram_w16(ram, c.self + 0xDCu, 0u);
                c.cycles += 16u + 20u + 52u; /* CLR.W, ORI #1,CCR, MOVEM */
                cpu->d[0] = d0;
                cpu->d[1] = d1;
                cpu->d[2] = d2;
                cpu->d[3] = d3;
                cpu->a[0] = a0;
                nat_set_ccr(cpu, x_count | NAT_Z | NAT_C);
                return c.cycles;
            }
        }
        if (second) {
            offset_to(&c, PLAYER2, &d6, &d7, &d1, 2u);
            d0 = nat_with_w(d0, d6);
            d3 = nat_with_w(d3, (uint16_t)(d6 + d7));
            c.cycles += 4u + 4u + 4u;
        }
        /* The nearer one; player 1 on a tie (an unsigned compare). */
        const uint16_t sum1 = (uint16_t)d2;
        const uint16_t sum2 = (uint16_t)d3;
        c.cycles += 4u + 4u; /* MOVE.W, CMP.W */
        if (sum1 <= sum2) {
            d0 = nat_with_w(d0, sum1);
            c.cycles += 10u;
        } else {
            a0 = PLAYER2;
            d0 = nat_with_w(d0, sum2);
            d4 = d6;
            d5 = d7;
            d1 = (d1 & ~0xFFu) | ((d1 & 0xFFu) >> 2);
            c.cycles += 8u + 4u + 4u + 4u + 4u + 10u; /* BLS, MOVEA, 3 MOVE.W, LSR.B */
        }
        d1 &= 3u;
        d2 = nat_with_w(d2, d4);
        d3 = nat_with_w(d3, d5);
        nat_ram_w32(ram, c.self + 0xD8u, a0);
        nat_ram_w16(ram, c.self + 0xDCu, RECHECK);
        c.cycles += 8u + 4u + 4u + 16u + 16u; /* ANDI.B, MOVE.W, MOVE.W, MOVE.L, MOVE.W */
    }

    /* Bit 2: the two face different ways. */
    const uint16_t facing = (uint16_t)((nat_r16(cpu, a0 + 0x0Eu) ^ nat_ram_r16(ram, c.self + 0x0Eu)) & 1u);
    d1 |= (uint32_t)facing << 2;
    c.cycles += 12u + 12u + 4u + 8u + 10u + 4u + 20u + 10u + 52u; /* ... ANDI #$FE,CCR, BRA, MOVEM */
    cpu->d[0] = d0;
    cpu->d[1] = d1;
    cpu->d[2] = d2;
    cpu->d[3] = d3;
    cpu->a[0] = a0;
    nat_set_ccr(cpu, nat_ccr_nz16((uint16_t)d1));
    return c.cycles;
}

uint32_t sor2_00f234_pick_target(m68k_t *cpu) {
    return sor2_nearest_player(cpu, false);
}
