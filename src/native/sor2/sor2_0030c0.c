/*
 * $0030C0-$003160: decompress an LZ stream from A0 to A1 (EXP-0100). Called
 * with BSR or JSR from about thirty places (stage and enemy graphics: ROM
 * to the work RAM buffer at $FFA900, for instance $005C12); in the worst
 * frames of play it was most of the 68000 code that ran translated rather
 * than native.
 *
 * The stream is a list of blocks, each a little-endian length word (the
 * block's end is its start plus the length) and opcodes up to that end,
 * followed by a flag byte: nonzero, another block follows; zero, done.
 * Opcode byte b:
 *   b7 = 0, b6 = 0: literal run of (b & $1F) bytes, or ((b & $1F) << 8 |
 *     next) when b5 is set; a count of 0 copies 65,536 bytes (SUBQ, DBF).
 *   b7 = 0, b6 = 1: (b & $2F) + 4 copies of the next byte, or
 *     (((b & $2F) << 8) | next) + 4 when b4 is set (b5 is not cleared).
 *   b7 = 1: copy ((b >> 5) & 3) + 4 bytes from A1 - (((b & $1F) << 8) |
 *     next); then while the next byte's top bits are %011 and the block
 *     has not ended, that byte & $1F (0: 65,536) more bytes from where the
 *     copy left off.
 *
 * The original saves D0-D2/A2 with MOVEM below its return address and
 * restores them, so on return D0-D2 and A2 are as on entry, A0 is past the
 * final flag byte and A1 past the output. The CCR is the final MOVE.B's (Z
 * set, N V C clear) with X from the last instruction that set it (LSL,
 * ADD.L, ADDQ, SUBQ): tracked here through the same register values.
 *
 * Interrupts. A call can take longer than is left before the run's end,
 * where the caller raises the next interrupt (VBlank). The routine works
 * one step at a time (from the opcode loop's top, $0030D2, back to it),
 * each only when it fits in nat_body_budget; otherwise it hands the rest
 * to the 68000 code at $0030D2 (nat_rest) with the registers, CCR and
 * stack the original has there, so the interrupt is taken where the
 * original takes it. It hands itself back at entry (nat_decline) when not
 * even the save and the first block header fit.
 *
 * Memory only: it also hands itself back unless A0 is in the cartridge or
 * work RAM and A1 in work RAM, so no access reaches a device and no time
 * has to be passed to the bus inside it.
 *
 * Cycles: the original's, instruction by instruction on each path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x000030C0u,
    LOOP = 0x000030D2u,       /* CMPA.L D2,A0: the opcode loop's top */
    SAVE = 40u,               /* MOVEM.L D0-D2/A2,-(A7) */
    HEADER = 58u,             /* $30C4-$30D0 */
    RESTORE = 44u,            /* MOVEM.L (A7)+,D0-D2/A2 */
    END_CHECK = 6u + 10u + 8u /* CMPA.L, BEQ.W taken, MOVE.B (A0)+,D0 */
};

/* A 68000 address the routine may read without a device: ROM or work RAM. */
static inline int plain_memory(uint32_t a) {
    a &= NAT_ADDR_MASK;
    return a < 0x00400000u || a >= NAT_WRAM_BASE;
}

/* N and Z of a byte, V and C clear (MOVE.B). */
static inline unsigned move_ccr(uint32_t v) {
    return ((v & 0x80u) != 0u ? NAT_N : 0u) | ((v & 0xFFu) == 0u ? NAT_Z : 0u);
}

typedef struct {
    uint32_t d0, d1, d2, a0, a1, a2;
    unsigned x;   /* the X flag */
    unsigned nzvc; /* N, Z, V, C as the original has them at LOOP */
} state_t;

/* $30C4-$30D0, the block header: D2 = its end (the length word plus A0). */
static void header(m68k_t *cpu, state_t *s) {
    s->d1 = s->a0;                                           /* MOVE.L A0,D1 */
    uint32_t d2 = nat_r8(cpu, s->a0++);                      /* MOVEQ #0; MOVE.B (A0)+,D2 */
    s->d0 = (s->d0 & ~0xFFu) | nat_r8(cpu, s->a0++);         /* MOVE.B (A0)+,D0 */
    s->d0 = (s->d0 & 0xFFFF0000u) | ((s->d0 << 8) & 0xFFFFu); /* LSL.W #8,D0 */
    d2 |= s->d0 & 0xFFFFu;                                   /* OR.W D0,D2 */
    const uint32_t sum = d2 + s->d1;                         /* ADD.L D1,D2 */
    s->x = sum < d2;
    s->nzvc = ((sum & 0x80000000u) != 0u ? NAT_N : 0u) | (sum == 0u ? NAT_Z : 0u) |
              ((~(d2 ^ s->d1) & (d2 ^ sum) & 0x80000000u) != 0u ? NAT_V : 0u) |
              (s->x != 0u ? NAT_C : 0u);
    s->d2 = sum;
}

/* The cycles of the block end at $3156 and what follows it: the next
 * header, or the restore. */
static uint32_t end_cost(m68k_t *cpu, uint32_t a0) {
    return nat_r8(cpu, a0) != 0u ? 10u + HEADER : 12u + RESTORE;
}

/*
 * The cycles from LOOP back to LOOP (or to the routine's end) for the
 * opcode at A0, read without side effects; the copy loops' bytes counted
 * from their lengths.
 */
static uint32_t step_cost(m68k_t *cpu, const state_t *s) {
    uint32_t a0 = s->a0;
    if (a0 == s->d2) {
        return END_CHECK + end_cost(cpu, a0);
    }
    const uint32_t b = nat_r8(cpu, a0++);
    uint32_t cyc = 6u + 12u + 4u + 8u + 12u; /* CMPA, BEQ.W, MOVEQ, MOVE.B, BCLR #7 */
    if ((b & 0x80u) != 0u) {
        a0++;
        uint32_t n = ((b >> 5) & 3u) + 4u;
        cyc += 10u + 78u;                   /* BNE.W taken, $311A-$312E */
        for (;;) {
            cyc += n * 22u + 4u + 24u;      /* the copy loop; MOVE.B, ANDI.B, CMPI.B */
            if ((nat_r8(cpu, a0) & 0xE0u) != 0x60u) {
                return cyc + 10u;           /* BNE.W taken */
            }
            cyc += 12u + 6u;
            if (a0 == s->d2) {
                return cyc + 10u + 8u + end_cost(cpu, a0); /* to $3156 and on */
            }
            cyc += 12u + 8u + 16u + 4u + 10u;
            n = nat_r8(cpu, a0++) & 0x1Fu;
            if (n == 0u) n = 0x10000u;
        }
    }
    cyc += 12u + 12u;                       /* BNE.W not taken, BCLR #6 */
    if ((b & 0x40u) != 0u) {
        uint32_t v = b & 0x2Fu;
        cyc += 10u + 12u;
        if ((b & 0x10u) != 0u) {
            v = (v << 8) | nat_r8(cpu, a0);
            cyc += 12u + 22u + 8u;
        } else {
            cyc += 10u;
        }
        return cyc + 4u + 8u + (v + 4u) * 18u + 4u + 10u;
    }
    uint32_t v = b & 0x1Fu;
    cyc += 12u + 12u;
    if ((b & 0x20u) != 0u) {
        v = (v << 8) | nat_r8(cpu, a0);
        cyc += 12u + 22u + 8u;
    } else {
        cyc += 10u;
    }
    if (v == 0u) v = 0x10000u;
    return cyc + 4u + v * 22u + 4u + 10u;
}

/* The block end at $3156: true when another block follows (its header
 * read, back at LOOP), false at the routine's end. */
static int block_end(m68k_t *cpu, state_t *s, uint32_t *cyc) {
    const uint32_t flag = nat_r8(cpu, s->a0++);           /* MOVE.B (A0)+,D0 */
    s->d0 = (s->d0 & ~0xFFu) | flag;
    *cyc += 8u;
    if (flag == 0u) {
        *cyc += 12u;                                      /* BNE.W not taken */
        return 0;
    }
    *cyc += 10u + HEADER;
    header(cpu, s);
    return 1;
}

/* One step from LOOP: false when it ended the routine. */
static int step(m68k_t *cpu, state_t *s, uint32_t *cyc) {
    *cyc += 6u;                                           /* CMPA.L D2,A0 */
    if (s->a0 == s->d2) {
        *cyc += 10u;                                      /* BEQ.W taken */
        return block_end(cpu, s, cyc);
    }
    const uint32_t b = nat_r8(cpu, s->a0++);
    s->d0 = b;                                            /* MOVEQ #0,D0; MOVE.B (A0)+,D0 */
    *cyc += 12u + 4u + 8u + 12u;                          /* BEQ.W, MOVEQ, MOVE.B, BCLR #7 */
    if ((b & 0x80u) != 0u) {
        /* $311A: a copy from the output so far. */
        *cyc += 10u + 78u;
        s->d1 = b & 0x7Fu;                                /* BCLR #7; MOVE.L D0,D1 */
        s->d0 = ((b >> 5) & 3u) + 3u;                     /* ANDI.B #$60; ROL.B #3; ADDQ.W #3 */
        s->x = 0u;                                        /* ADDQ, then LSL.W #8 of a clear bit 8 */
        s->d1 = ((s->d1 & 0x1Fu) << 8) | nat_r8(cpu, s->a0++);
        s->a2 = s->a1 - s->d1;                            /* MOVEA.L A1,A2; SUBA.L D1,A2 */
        for (;;) {
            uint32_t n = (s->d0 & 0xFFFFu) + 1u;          /* $3130: MOVE.B (A2)+,(A1)+; DBF */
            *cyc += n * 22u + 4u;
            while (n-- != 0u) {
                nat_w8(cpu, s->a1++, nat_r8(cpu, s->a2++));
            }
            s->d0 |= 0xFFFFu;
            const uint32_t peek = nat_r8(cpu, s->a0) & 0xE0u;
            s->d1 = (s->d1 & ~0xFFu) | peek;              /* MOVE.B (A0),D1; ANDI.B #$E0 */
            *cyc += 8u + 8u + 8u;                         /* ..., CMPI.B #$60 */
            if (peek != 0x60u) {
                const uint32_t r = (peek - 0x60u) & 0xFFu;
                s->nzvc = ((r & 0x80u) != 0u ? NAT_N : 0u) | (peek < 0x60u ? NAT_C : 0u) |
                          (((peek ^ 0x60u) & (peek ^ r) & 0x80u) != 0u ? NAT_V : 0u);
                *cyc += 10u;                              /* BNE.W taken */
                return 1;
            }
            *cyc += 12u + 6u;                             /* BNE.W, CMPA.L D2,A0 */
            if (s->a0 == s->d2) {
                *cyc += 10u;                              /* BEQ.W taken */
                return block_end(cpu, s, cyc);
            }
            *cyc += 12u + 8u + 16u + 4u + 10u;            /* BEQ.W, MOVE.B, ANDI.L, SUBQ.W, BRA.S */
            const uint32_t v = nat_r8(cpu, s->a0++) & 0x1Fu;
            s->x = v == 0u;                               /* SUBQ.W #1,D0 */
            s->d0 = (v - 1u) & 0xFFFFu;
        }
    }
    *cyc += 12u + 12u;                                    /* BNE.W not taken, BCLR #6 */
    if ((b & 0x40u) != 0u) {
        /* $3102: a run of one byte. */
        s->d0 = b & 0x2Fu;                                /* bits 7, 6 and 4 cleared */
        *cyc += 10u + 12u;                                /* BNE.W taken, BCLR #4 */
        if ((b & 0x10u) != 0u) {
            *cyc += 12u + 22u + 8u;                       /* BEQ.W, LSL.W #8, MOVE.B */
            s->d0 = (s->d0 << 8) | nat_r8(cpu, s->a0++);
        } else {
            *cyc += 10u;                                  /* BEQ.W taken */
        }
        s->d0 += 3u;                                      /* ADDQ.W #3 (no carry) */
        s->x = 0u;
        const uint32_t v = nat_r8(cpu, s->a0++);
        s->d1 = (s->d1 & ~0xFFu) | v;                     /* MOVE.B (A0)+,D1 */
        uint32_t n = s->d0 + 1u;
        *cyc += 4u + 8u + n * 18u + 4u + 10u;             /* MOVE.B D1,(A1)+; DBF; BRA.S */
        while (n-- != 0u) {
            nat_w8(cpu, s->a1++, (uint8_t)v);
        }
        s->d0 |= 0xFFFFu;
        s->nzvc = move_ccr(v);
        return 1;
    }
    /* $30EC: a literal run. */
    s->d0 = b & 0x1Fu;                                    /* bits 7, 6 and 5 cleared */
    *cyc += 12u + 12u;                                    /* BNE.W not taken, BCLR #5 */
    if ((b & 0x20u) != 0u) {
        *cyc += 12u + 22u + 8u;                           /* BEQ.W, LSL.W #8, MOVE.B */
        s->d0 = (s->d0 << 8) | nat_r8(cpu, s->a0++);
    } else {
        *cyc += 10u;                                      /* BEQ.W taken */
    }
    s->x = s->d0 == 0u;                                   /* SUBQ.W #1 */
    s->d0 = (s->d0 - 1u) & 0xFFFFu;
    uint32_t n = s->d0 + 1u;
    *cyc += 4u + n * 22u + 4u + 10u;                      /* MOVE.B (A0)+,(A1)+; DBF; BRA.S */
    uint32_t last = 0u;
    while (n-- != 0u) {
        last = nat_r8(cpu, s->a0++);
        nat_w8(cpu, s->a1++, (uint8_t)last);
    }
    s->d0 |= 0xFFFFu;
    s->nzvc = move_ccr(last);
    return 1;
}

uint32_t sor2_0030c0_decompress(m68k_t *cpu) {
    if (!plain_memory(cpu->a[0]) || (cpu->a[1] & NAT_ADDR_MASK) < NAT_WRAM_BASE) {
        return nat_decline(cpu, ENTRY);
    }
    const uint32_t budget = nat_body_budget(cpu);
    if (budget < SAVE + HEADER) {
        return nat_decline(cpu, ENTRY);
    }
    const bool top = nat_top_level(cpu, ENTRY);
    const uint32_t sp = cpu->a[7];
    /* MOVEM.L D0-D2/A2,-(A7) below the return address slot. */
    nat_w32(cpu, sp - 20u, cpu->d[0]);
    nat_w32(cpu, sp - 16u, cpu->d[1]);
    nat_w32(cpu, sp - 12u, cpu->d[2]);
    nat_w32(cpu, sp - 8u, cpu->a[2]);
    state_t s = { cpu->d[0], cpu->d[1], cpu->d[2], cpu->a[0], cpu->a[1], cpu->a[2],
                  (nat_ccr(cpu) & NAT_X) != 0u, 0u };
    uint32_t cyc = SAVE + HEADER;
    header(cpu, &s);
    for (;;) {
        if (cyc + step_cost(cpu, &s) > budget) {
            /* The rest as the 68000 code from the loop's top. */
            cpu->d[0] = s.d0;
            cpu->d[1] = s.d1;
            cpu->d[2] = s.d2;
            cpu->a[0] = s.a0;
            cpu->a[1] = s.a1;
            cpu->a[2] = s.a2;
            cpu->a[7] = sp - 20u;
            nat_set_ccr(cpu, s.nzvc | (s.x != 0u ? NAT_X : 0u));
            const uint32_t r = nat_rest(cpu, top, LOOP, sp, cyc);
            return cpu->faulted ? 0u : r;
        }
        if (!step(cpu, &s, &cyc)) break;
    }
    cpu->a[0] = s.a0;
    cpu->a[1] = s.a1;
    /* MOVEM.L (A7)+,D0-D2/A2 leaves the entry values; MOVE.B's CCR, X kept. */
    nat_set_ccr(cpu, NAT_Z | (s.x != 0u ? NAT_X : 0u));
    return cyc + RESTORE;
}
