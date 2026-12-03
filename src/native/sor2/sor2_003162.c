/*
 * $003162: the background plane's scroll for the stage section, and the
 * column or row of it that comes into view (task 10, EXP-0050 batch 4).
 * Called once a frame (from $0076A4; also $008968, $00A566).
 *
 * The original jumps through a two-level table (stage $FFFC42, section
 * $FFFC44, from $003178) to a handler per section. Three are written
 * here. The handler at $003218 (EXP-0050; Stage 1 sections 0 and 2): the
 * background's Y ($FFFC1E) = the camera's ($FFFC26), its X ($FFFC1A) =
 * twice the camera's ($FFFC22). The one at $00323A (EXP-0058; sections 8
 * and 10): the same Y, X = the camera's + the camera's >> 2 (ASR; D1.W =
 * the camera's X). Both go on to the common tail at $0037FC:
 *  - when the background X differs from the last column drawn
 *    ($FFFC80): that is updated, $FFFC46/$FFFC48 = X/Y and $003BE0 draws
 *    a column with the command at $FFFC78 (D5) and the list at $003DF6
 *    for the stage (A0, saved on the stack around the call);
 *  - when the background Y differs from the last row drawn ($FFFC82):
 *    D4 = $F0 (0 when Y is below it, unsigned; never on the route), that
 *    is updated, $FFFC48/$FFFC46 = Y/X, and the routine ends in $003CCA
 *    (a BRA: its RTS returns from this routine).
 * $003BE0 and $003CCA are native and called as C, with the time so far
 * passed to the bus first and the stack as the original has it.
 *
 * The one at $00322C (EXP-0058; sections 4 and 6, EXP-0057's route to
 * Jack) only copies the camera's Y and X to the background's and returns:
 * D0.W is left as the section and A0 as $00322C, the condition codes from
 * the last MOVE.W (X as at entry).
 *
 * The one at $003448 (EXP-0069; stage $06 section 0, the heaviest 68000
 * code of the whole-game routes): the background Y = the camera's, D1.W =
 * the camera's X and D3.W = that >> 1 (ASR); from A0 = $FFEBB0 down, 144
 * line pairs (D1.W, then D2.W = the word at $2098 + D5.W plus D3.W, with
 * D5.W = $FFFC72 and its low byte stepping by 2), ADDQ.B #2,$FFFC73, then
 * 14 groups of 8 (D1.W, D3.W) pairs; its RTS returns from this routine.
 * An odd $FFFC73 (an address error in the original) or a table outside the
 * cartridge hands the routine back.
 *
 * EXP-0088 adds the handlers at $0032D6 (stage $02 sections $0A and $0C:
 * $003448's line scroll with another table and order) and $003354 (stage
 * $04 section $08, also stage $0E section $10 and stage $10 section $04: a
 * line scroll sway while the camera X is $FE40, flat line scroll
 * otherwise); see wave2_handler and sway_handler.
 *
 * Any other handler, or a table outside the cartridge and work RAM, hands
 * the routine back at entry (nat_decline).
 *
 * Registers left as the original leaves them: D0.W the background Y (or
 * $FFFF after $003CCA), D4.W = $F0, A0 the tail's list (or $003CCA's), and
 * D5 and the callees' registers when they draw.
 *
 * Condition codes: from CMP.W $FFFC82,D0, or the SR $003CCA restores
 * (MOVE.L $FFFC78,D5); X from the handler's ADD.W.
 *
 * Cycles: the original's per path, callees included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x00003162u,
    HANDLERS = 0x00003178u, /* LEA $10(PC,D0.W),A0 at $003166 */
    HANDLER = 0x00003218u,      /* sections 0 and 2: X = 2 * camera */
    HANDLER_COPY = 0x0000322Cu, /* sections 4 and 6: copy, no tail */
    HANDLER_5_4 = 0x0000323Au,  /* sections 8 and 10: X = camera * 5 / 4 */
    HANDLER_WAVE = 0x00003448u, /* stage $06 section 0: line scroll wave */
    WAVE_TABLE = 0x00002098u,   /* LEA $2098(PC),A1 at $00345A */
    WAVE_END = 0xFFFFEBB0u,     /* LEA $EBB0.W,A0 */
    WAVE_PHASE = 0xFFFFFC72u,
    HANDLER_WAVE2 = 0x000032D6u, /* stage $02 sections $0A, $0C (EXP-0088) */
    WAVE2_TABLE = 0x00002198u,   /* LEA $2198(PC),A1 at $0032E8 */
    HANDLER_SWAY = 0x00003354u,  /* stage $04 section $08 and others (EXP-0088) */
    SWAY_CAMERA_X = 0xFE40u,     /* CMPI.W #$FE40,$FC22 */
    SWAY_LINES = 0xFFFFE7B0u,    /* LEA $E7B0.W,A0: 256 line pairs */
    SWAY_COLUMNS = 0xFFFFEBD8u,  /* LEA $EBD8.W,A0 */
    SWAY_ACC = 0xFFFFFC74u,      /* LEA $FC74.W,A2: a long accumulator */
    SWAY_OFFSET = 0xFFFFFC4Eu,
    HANDLER_HAZE = 0x00003596u,  /* stage $08 sections $06-$0A, stage $10 section $08 (EXP-0100) */
    HAZE_STEPS = 0x00003576u,    /* MOVE.W $C(PC,D0.W),D0 at $003568 */
    HAZE_SPEED = 0xFFFFFC64u,
    HAZE_WAVE = 0xFFFFA000u,     /* LEA $A000.W,A1: 64 longs below it */
    TAIL_LISTS = 0x00003DF6u,
    STAGE = 0xFFFFFC42u,
    SECTION = 0xFFFFFC44u,
    CAMERA_X = 0xFFFFFC22u,
    CAMERA_Y = 0xFFFFFC26u,
    BACK_X = 0xFFFFFC1Au,
    BACK_Y = 0xFFFFFC1Eu,
    LAST_COLUMN = 0xFFFFFC80u,
    LAST_ROW = 0xFFFFFC82u,
    DRAW_X = 0xFFFFFC46u,
    DRAW_Y = 0xFFFFFC48u,
    PLANE_COMMAND = 0xFFFFFC78u,
};

/* A0 + the word at A0 + index, the word in the cartridge or work RAM; 0
 * when it is not. */
static uint32_t follow(m68k_t *cpu, uint32_t base, uint16_t index) {
    const uint32_t at = base + nat_sx16(index);
    if ((at & 1u) != 0u || nat_host(cpu, at, 2u) == 0) return 0u;
    return at + nat_sx16(nat_r16(cpu, at));
}

/* The handler at $003448, with the dispatch before it (see the header). */
static uint32_t wave_handler(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    const uint16_t phase = nat_r16(cpu, WAVE_PHASE);
    /* D5.W's high byte stays; its low byte runs through one 256-byte page. */
    const uint32_t page = WAVE_TABLE + nat_sx16((uint16_t)(phase & 0xFF00u));
    const uint8_t *const table = nat_host(cpu, page, 256u);
    if (ram == 0 || table == 0 || (phase & 1u) != 0u || (page & 1u) != 0u) {
        return nat_decline(cpu, ENTRY);
    }
    nat_ram_w16(ram, BACK_Y, nat_ram_r16(ram, CAMERA_Y)); /* MOVE.W $FC26,$FC1E */
    const uint16_t d1 = nat_ram_r16(ram, CAMERA_X);       /* MOVE.W $FC22,D1 */
    const uint16_t d3 = (uint16_t)((int16_t)d1 >> 1);     /* MOVE.W D1,D3; ASR.W #1,D3 */
    uint32_t a0 = WAVE_END;
    uint8_t low = (uint8_t)phase;
    uint16_t d2 = 0u;
    for (unsigned i = 0u; i < 144u; i++) { /* MOVE.W #$8F,D0 ... DBRA D0 */
        d2 = (uint16_t)(nat_be16(table + low) + d3); /* MOVE.W (A1,D5.W),D2; ADD.W D3,D2 */
        a0 -= 2u;
        nat_ram_w16(ram, a0, d1); /* MOVE.W D1,-(A0) */
        a0 -= 2u;
        nat_ram_w16(ram, a0, d2); /* MOVE.W D2,-(A0) */
        low = (uint8_t)(low + 2u); /* ADDQ.B #2,D5 */
    }
    const uint8_t step = nat_ram_r8(ram, WAVE_PHASE + 1u);
    nat_ram_w8(ram, WAVE_PHASE + 1u, (uint8_t)(step + 2u)); /* ADDQ.B #2,$FC73 */
    const unsigned x = step >= 0xFEu ? NAT_X : 0u;
    for (unsigned i = 0u; i < 14u * 8u; i++) { /* MOVE.W #$D,D0; 8 x (D1, D3) ... DBRA D0 */
        a0 -= 2u;
        nat_ram_w16(ram, a0, d1);
        a0 -= 2u;
        nat_ram_w16(ram, a0, d3);
    }
    cpu->d[0] = nat_with_w(cpu->d[0], 0xFFFFu);
    cpu->d[1] = nat_with_w(cpu->d[1], d1);
    cpu->d[2] = nat_with_w(cpu->d[2], d2);
    cpu->d[3] = nat_with_w(cpu->d[3], d3);
    cpu->d[5] = nat_with_w(cpu->d[5], (uint16_t)((phase & 0xFF00u) | low));
    cpu->a[0] = a0;
    cpu->a[1] = WAVE_TABLE;
    nat_set_ccr(cpu, x | nat_ccr_nz16(d3)); /* the last MOVE.W D3,-(A0) */
    /*
     * The dispatch (MOVE.W, LEA, ADDA.W, MOVE.W, LEA, ADDA.W, JMP (A0)), then
     * MOVE.W abs,abs; MOVE.W abs,D1; MOVE.W; ASR.W #1; LEA; LEA; MOVE.W #;
     * MOVE.W abs,D5; 144 x (14 + 4 + 8 + 8 + 4) with 143 DBRA taken (10) and
     * one expired (14); ADDQ.B #2,abs; MOVE.W #; 14 x 8 x (8 + 8) with 13
     * DBRA taken and one expired. The RTS is the caller's to add.
     */
    return (12u + 12u + 12u + 12u + 12u + 12u + 8u) +
           (20u + 12u + 4u + 8u + 8u + 8u + 8u + 12u) +
           (144u * 38u + 143u * 10u + 14u) + (16u + 8u) +
           (14u * 128u + 13u * 10u + 14u);
}

/* The dispatch before every handler: MOVE.W, LEA, ADDA.W, MOVE.W, LEA,
 * ADDA.W, JMP (A0). */
enum { DISPATCH_CYCLES = 12u + 12u + 12u + 12u + 12u + 12u + 8u };

/*
 * The handler at $0032D6 (EXP-0088): $003448's pattern with another table
 * and order. Background Y = camera Y; D1.W = camera X, D3.W = D1 >> 1
 * (ASR); from A0 = $FFEBB0 down, 80 line pairs (D2.W = the word at
 * $2198 + D5.W plus D3.W, then D1.W, with D5.W = $FFFC72 and its low byte
 * stepping by 2), ADDQ.B #2,$FFFC73, then 22 groups of 8 (D3.W, D1.W)
 * pairs; its RTS returns from this routine. An odd $FFFC72 (an address
 * error in the original) or a table outside the cartridge hands the
 * routine back.
 */
static uint32_t wave2_handler(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    const uint16_t phase = nat_r16(cpu, WAVE_PHASE);
    const uint32_t page = WAVE2_TABLE + nat_sx16((uint16_t)(phase & 0xFF00u));
    const uint8_t *const table = nat_host(cpu, page, 256u);
    if (ram == 0 || table == 0 || (phase & 1u) != 0u) {
        return nat_decline(cpu, ENTRY);
    }
    nat_ram_w16(ram, BACK_Y, nat_ram_r16(ram, CAMERA_Y)); /* MOVE.W $FC26,$FC1E */
    const uint16_t d1 = nat_ram_r16(ram, CAMERA_X);       /* MOVE.W $FC22,D1 */
    const uint16_t d3 = (uint16_t)((int16_t)d1 >> 1);     /* MOVE.W D1,D3; ASR.W #1,D3 */
    uint32_t a0 = WAVE_END;
    uint8_t low = (uint8_t)phase;
    uint16_t d2 = 0u;
    for (unsigned i = 0u; i < 80u; i++) { /* MOVE.W #$4F,D0 ... DBRA D0 */
        d2 = (uint16_t)(nat_be16(table + low) + d3); /* MOVE.W 0(A1,D5.W),D2; ADD.W D3,D2 */
        a0 -= 2u;
        nat_ram_w16(ram, a0, d2); /* MOVE.W D2,-(A0) */
        a0 -= 2u;
        nat_ram_w16(ram, a0, d1); /* MOVE.W D1,-(A0) */
        low = (uint8_t)(low + 2u); /* ADDQ.B #2,D5 */
    }
    const uint8_t step = nat_ram_r8(ram, WAVE_PHASE + 1u);
    nat_ram_w8(ram, WAVE_PHASE + 1u, (uint8_t)(step + 2u)); /* ADDQ.B #2,$FC73 */
    const unsigned x = step >= 0xFEu ? NAT_X : 0u;
    for (unsigned i = 0u; i < 22u * 8u; i++) { /* MOVE.W #$15,D0; 8 x (D3, D1) ... DBRA D0 */
        a0 -= 2u;
        nat_ram_w16(ram, a0, d3);
        a0 -= 2u;
        nat_ram_w16(ram, a0, d1);
    }
    cpu->d[0] = nat_with_w(cpu->d[0], 0xFFFFu);
    cpu->d[1] = nat_with_w(cpu->d[1], d1);
    cpu->d[2] = nat_with_w(cpu->d[2], d2);
    cpu->d[3] = nat_with_w(cpu->d[3], d3);
    cpu->d[5] = nat_with_w(cpu->d[5], (uint16_t)((phase & 0xFF00u) | low));
    cpu->a[0] = a0;
    cpu->a[1] = WAVE2_TABLE;
    nat_set_ccr(cpu, x | nat_ccr_nz16(d1)); /* the last MOVE.W D1,-(A0) */
    /*
     * MOVE.W abs,abs; MOVE.W abs,D1; MOVE.W; ASR.W #1; LEA; LEA; MOVE.W #;
     * MOVE.W abs,D5; 80 x (14 + 4 + 8 + 8 + 4) with 79 DBRA taken (10) and
     * one expired (14); ADDQ.B #2,abs; MOVE.W #; 22 x 8 x (8 + 8) with 21
     * DBRA taken and one expired. The RTS is the caller's to add.
     */
    return DISPATCH_CYCLES + (20u + 12u + 4u + 8u + 8u + 8u + 8u + 12u) +
           (80u * 38u + 79u * 10u + 14u) + (16u + 8u) + (22u * 128u + 21u * 10u + 14u);
}

/*
 * The handler at $003354 (EXP-0088). Background Y = camera Y. When the
 * camera X is not $FE40: from $FFE7B0 up, 256 line pairs (0, camera X),
 * then from $FFEBB0 up, 20 pairs (0, camera Y + $FFFC4E); RTS.
 *
 * When it is $FE40, a sway driven by the phase word P = $FFFC72 (bit 1 of
 * its low byte $FFFC73 gives the direction, bit 0 whether P rises or falls):
 *  - D3.L = P zero-extended, negated when bit 1 is set; the long at $FFFC74
 *    = -(D3 << 7); D3 = D3 >> 2 (ASR.L). From $FFE7B0 up, 256 pairs (the
 *    long's high word, camera X), adding D3 to the long after each.
 *  - D1.W = camera Y + $FFFC4E, D4.L = 2P, the long cleared; 10 times the
 *    long += D4, D2.W = its high word and D3.W = the same, one of them
 *    negated (D3 when bit 1 is set, else D2); pairs (D2, D1) are written
 *    down from $FFEBD8 and (D3, D1) up from it.
 *  - Bit 0 clear: P += $200; on a carry, bit 0 is set and P -= $200. Bit 0
 *    set: P -= $200; on a borrow, bit 0 is cleared, bit 1 flipped and
 *    P += $200. Its RTS returns from this routine.
 *
 * Registers: D0.W = $FFFF, D1.W as written last, A0 the end of its last
 * run; on the sway also D2.W, D3 and D4 as above, A1 = $FFEC00 and
 * A2 = $FFFC74. Condition codes: from the last ADD.W (X too), or from the
 * last ADDI.W/SUBI.W on P.
 */
static uint32_t sway_handler(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    if (ram == 0) {
        return nat_decline(cpu, ENTRY);
    }
    uint32_t cycles = DISPATCH_CYCLES + 20u + 16u; /* MOVE.W abs,abs; CMPI.W #,abs */
    const uint16_t camera_y = nat_ram_r16(ram, CAMERA_Y);
    nat_ram_w16(ram, BACK_Y, camera_y);
    const uint16_t camera_x = nat_ram_r16(ram, CAMERA_X);
    const uint16_t offset = nat_ram_r16(ram, SWAY_OFFSET);
    const uint16_t d1 = (uint16_t)(camera_y + offset); /* MOVE.W $FC26,D1; ADD.W $FC4E,D1 */
    const unsigned d1_x = nat_ccr_add16(camera_y, offset) & NAT_X;
    uint32_t a0 = SWAY_LINES;

    if (camera_x != SWAY_CAMERA_X) {
        /* BNE taken; LEA, MOVE.W abs,D1, MOVE.W #,D0, CLR.W D2 */
        cycles += 10u + 8u + 12u + 8u + 4u;
        for (unsigned i = 0u; i < 256u; i++, a0 += 4u) {
            nat_ram_w16(ram, a0, 0u);
            nat_ram_w16(ram, a0 + 2u, camera_x);
        }
        cycles += 256u * 16u + 255u * 10u + 14u;
        a0 = WAVE_END;
        for (unsigned i = 0u; i < 20u; i++, a0 += 4u) {
            nat_ram_w16(ram, a0, 0u);
            nat_ram_w16(ram, a0 + 2u, d1);
        }
        /* LEA, MOVE.W abs,D1, ADD.W abs,D1, MOVE.W #,D0, CLR.W D2; 20 pairs */
        cycles += 8u + 12u + 12u + 8u + 4u + 20u * 16u + 19u * 10u + 14u;
        cpu->d[0] = nat_with_w(cpu->d[0], 0xFFFFu);
        cpu->d[1] = nat_with_w(cpu->d[1], d1);
        cpu->d[2] = nat_with_w(cpu->d[2], 0u);
        cpu->a[0] = a0;
        nat_set_ccr(cpu, d1_x | nat_ccr_nz16(d1)); /* the last MOVE.W D1,(A0)+ */
        return cycles;
    }

    /* BNE not taken; LEA, LEA, MOVE.W #, MOVE.W abs,D1, MOVE.W D1,D2,
     * MOVEQ, MOVE.W abs,D3, BTST */
    cycles += 12u + 8u + 8u + 8u + 12u + 4u + 4u + 12u + 16u;
    const uint16_t phase = nat_ram_r16(ram, WAVE_PHASE);
    const bool flip = (phase & 2u) != 0u;
    uint32_t d3 = phase;
    if (flip) {
        d3 = 0u - d3;
        cycles += 8u + 6u; /* BEQ not taken, NEG.L */
    } else {
        cycles += 10u;
    }
    uint32_t acc = 0u - (d3 << 7);
    cycles += 4u + 22u + 6u + 12u + 12u; /* MOVE.L, ASL.L #7, NEG.L, MOVE.L, ASR.L #2 */
    d3 = (uint32_t)((int32_t)d3 >> 2);
    for (unsigned i = 0u; i < 256u; i++, a0 += 4u) { /* MOVE.W (A2),(A0)+; MOVE.W D2,(A0)+; ADD.L D3,(A2) */
        nat_ram_w16(ram, a0, (uint16_t)(acc >> 16));
        nat_ram_w16(ram, a0 + 2u, camera_x);
        acc += d3;
    }
    cycles += 256u * 40u + 255u * 10u + 14u;

    /* LEA, MOVEA.L, MOVE.W abs, ADD.W abs, CLR.W, CLR.W, MOVEQ, MOVE.W abs,
     * MOVE.W #, CLR.L (A2), ADD.L D4,D4 */
    cycles += 8u + 4u + 12u + 12u + 4u + 4u + 4u + 12u + 8u + 20u + 8u;
    const uint32_t d4 = (uint32_t)phase * 2u;
    acc = 0u;
    a0 = SWAY_COLUMNS;
    uint32_t a1 = SWAY_COLUMNS;
    uint16_t d2 = 0u;
    uint16_t d3w = 0u;
    for (unsigned i = 0u; i < 10u; i++) {
        acc += d4;
        d2 = (uint16_t)(acc >> 16);
        d3w = d2;
        if (flip) {
            d3w = (uint16_t)(0u - d3w);
        } else {
            d2 = (uint16_t)(0u - d2);
        }
        a0 -= 2u;
        nat_ram_w16(ram, a0, d1);
        a0 -= 2u;
        nat_ram_w16(ram, a0, d2);
        nat_ram_w16(ram, a1, d3w);
        nat_ram_w16(ram, a1 + 2u, d1);
        a1 += 4u;
    }
    nat_ram_w32(ram, SWAY_ACC, acc);
    /* ADD.L, MOVE.W, MOVE.W, BTST; BNE taken + NEG.W, or BNE + NEG.W + BRA;
     * four MOVE.W */
    cycles += 10u * (20u + 8u + 4u + 16u + (flip ? 14u : 22u) + 32u) + 9u * 10u + 14u;

    cycles += 16u; /* BTST #0 */
    uint16_t p = phase;
    unsigned ccr;
    if ((phase & 1u) == 0u) {
        cycles += 12u + 20u; /* BNE.W not taken, ADDI.W */
        ccr = nat_ccr_add16(p, 0x200u);
        p = (uint16_t)(p + 0x200u);
        if ((ccr & NAT_C) == 0u) {
            cycles += 10u; /* BCC */
        } else {
            p |= 1u; /* BSET #0 */
            ccr = nat_ccr_sub16(p, 0x200u);
            p = (uint16_t)(p - 0x200u);
            cycles += 8u + 20u + 20u;
        }
    } else {
        cycles += 10u + 20u; /* BNE.W taken, SUBI.W */
        ccr = nat_ccr_sub16(p, 0x200u);
        p = (uint16_t)(p - 0x200u);
        if ((ccr & NAT_C) == 0u) {
            cycles += 10u; /* BCC */
        } else {
            p = (uint16_t)((p & ~1u) ^ 2u); /* BCLR #0, BCHG #1 */
            ccr = nat_ccr_add16(p, 0x200u);
            p = (uint16_t)(p + 0x200u);
            cycles += 8u + 20u + 20u + 20u;
        }
    }
    nat_ram_w16(ram, WAVE_PHASE, p);

    cpu->d[0] = nat_with_w(cpu->d[0], 0xFFFFu);
    cpu->d[1] = nat_with_w(cpu->d[1], d1);
    cpu->d[2] = nat_with_w(cpu->d[2], d2);
    cpu->d[3] = (d3 & 0xFFFF0000u) | d3w;
    cpu->d[4] = d4;
    cpu->a[0] = a0;
    cpu->a[1] = a1;
    cpu->a[2] = SWAY_ACC;
    nat_set_ccr(cpu, ccr);
    return cycles;
}

/*
 * The handler at $003596 (EXP-0100): the sway fight's (stage $08, sections
 * $06-$0A; also stage $10 section $08). BSR $00355E: D0.W = the word at
 * $003576 + (($FFFC72 & $78) >> 2), stored at $FFFC64, and $FFFC72 + 1.
 * Then background Y = 0, D1.W = camera X, and from A0 = $FFEBB0 down:
 * 176 words D1; 64 pairs, each after SUB.L D3,-(A1) from A1 = $FFA000
 * (D3 = $10000, its low word less $300 after each): (D1, D2 = the long's
 * high word); 104 pairs (D1, 0). Its RTS returns from this routine.
 *
 * Registers: D0.W = $FFFF, D1.W camera X, D2.W = 0, D3 = $00014000,
 * A0 = $FFE7B0, A1 = $FF9F00. Condition codes: the last MOVE.W D2,-(A0)
 * (Z), X from the last SUBI.W.
 */
static uint32_t haze_handler(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    if (ram == 0) {
        return nat_decline(cpu, ENTRY);
    }
    const uint16_t phase = nat_ram_r16(ram, WAVE_PHASE);
    const uint16_t speed = nat_r16(cpu, HAZE_STEPS + ((phase & 0x78u) >> 2));
    nat_ram_w16(ram, HAZE_SPEED, speed);
    nat_ram_w16(ram, WAVE_PHASE, (uint16_t)(phase + 1u)); /* ADDQ.W #1,$FC72 */
    nat_ram_w16(ram, BACK_Y, 0u);                         /* CLR.W $FC1E */
    const uint16_t d1 = nat_ram_r16(ram, CAMERA_X);
    uint32_t a0 = WAVE_END;
    for (unsigned i = 0u; i < 176u; i++) { /* 11 x 16 x MOVE.W D1,-(A0) */
        a0 -= 2u;
        nat_ram_w16(ram, a0, d1);
    }
    uint32_t a1 = HAZE_WAVE;
    uint32_t d3 = 0x00010000u;
    unsigned x = 0u;
    for (unsigned i = 0u; i < 64u; i++) {
        a1 -= 4u;
        const uint32_t v = nat_ram_r32(ram, a1) - d3; /* SUB.L D3,-(A1) */
        nat_ram_w32(ram, a1, v);
        a0 -= 2u;
        nat_ram_w16(ram, a0, d1);                     /* MOVE.W D1,-(A0) */
        a0 -= 2u;
        nat_ram_w16(ram, a0, (uint16_t)(v >> 16));    /* MOVE.W (A1),D2; MOVE.W D2,-(A0) */
        const uint16_t w = (uint16_t)d3;
        x = w < 0x300u;                               /* SUBI.W #$300,D3 */
        d3 = (d3 & 0xFFFF0000u) | (uint16_t)(w - 0x300u);
    }
    for (unsigned i = 0u; i < 13u * 8u; i++) {        /* CLR.W D2; 13 x 8 x (D1, D2) */
        a0 -= 2u;
        nat_ram_w16(ram, a0, d1);
        a0 -= 2u;
        nat_ram_w16(ram, a0, 0u);
    }
    cpu->d[0] = nat_with_w(cpu->d[0], 0xFFFFu);
    cpu->d[1] = nat_with_w(cpu->d[1], d1);
    cpu->d[2] = nat_with_w(cpu->d[2], 0u);
    cpu->d[3] = d3;
    cpu->a[0] = a0;
    cpu->a[1] = a1;
    nat_set_ccr(cpu, NAT_Z | (x != 0u ? NAT_X : 0u));
    /*
     * The dispatch; BSR.S, $00355E (MOVE.W, ANDI.W, LSR.W #2, MOVE.W
     * d(PC,Dn), MOVE.W, ADDQ.W, RTS); CLR.W abs, LEA, MOVE.W abs, MOVE.W #;
     * 11 x 16 MOVE.W with 10 DBRA taken and one expired; LEA, MOVE.W #,
     * MOVE.L #; 64 x (22 + 8 + 8 + 8 + 8) with 63 DBRA taken; CLR.W,
     * MOVE.W #; 13 x 8 x (8 + 8) with 12 DBRA taken. The RTS is the
     * caller's to add.
     */
    return DISPATCH_CYCLES + 18u + (12u + 8u + 10u + 14u + 12u + 16u + 16u) +
           (16u + 8u + 12u + 8u) + (11u * 128u + 10u * 10u + 14u) + (8u + 8u + 12u) +
           (64u * 54u + 63u * 10u + 14u) + (4u + 8u) + (13u * 128u + 12u * 10u + 14u);
}

uint32_t sor2_003162_background_scroll(m68k_t *cpu) {
    const uint32_t list = follow(cpu, HANDLERS, nat_r16(cpu, STAGE));
    const uint16_t section = nat_r16(cpu, SECTION);
    const uint32_t handler = list == 0u ? 0u : follow(cpu, list, section);
    if (handler != HANDLER && handler != HANDLER_COPY && handler != HANDLER_5_4 &&
        handler != HANDLER_WAVE && handler != HANDLER_WAVE2 && handler != HANDLER_SWAY &&
        handler != HANDLER_HAZE) {
        return nat_decline(cpu, ENTRY);
    }
    if (handler == HANDLER_HAZE) {
        return haze_handler(cpu);
    }
    if (handler == HANDLER_WAVE) {
        return wave_handler(cpu);
    }
    if (handler == HANDLER_WAVE2) {
        return wave2_handler(cpu);
    }
    if (handler == HANDLER_SWAY) {
        return sway_handler(cpu);
    }
    const uint32_t sp = cpu->a[7];
    /* MOVE.W, LEA, ADDA.W, MOVE.W, LEA, ADDA.W, JMP (A0) */
    uint32_t cycles = 12u + 12u + 12u + 12u + 12u + 12u + 8u;

    const uint16_t back_y = nat_r16(cpu, CAMERA_Y);
    nat_w16(cpu, BACK_Y, back_y); /* MOVE.W $FC26,$FC1E */
    const uint16_t camera_x = nat_r16(cpu, CAMERA_X);
    if (handler == HANDLER_COPY) {
        nat_w16(cpu, BACK_X, camera_x); /* MOVE.W $FC22,$FC1A; RTS */
        cpu->d[0] = nat_with_w(cpu->d[0], section);
        cpu->a[0] = HANDLER_COPY;
        nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | nat_ccr_nz16(camera_x));
        return cycles + 20u + 20u;
    }
    uint16_t back_x;
    unsigned x;
    if (handler == HANDLER) {
        back_x = (uint16_t)(camera_x * 2u);
        x = nat_ccr_add16(camera_x, camera_x) & NAT_X;
        cycles += 20u + 12u + 4u + 12u + 10u; /* MOVE.W, MOVE.W, ADD.W, MOVE.W, BRA.W */
    } else {
        const uint16_t quarter = (uint16_t)((int16_t)camera_x >> 2); /* ASR.W #2,D0 */
        back_x = (uint16_t)(quarter + camera_x);
        x = nat_ccr_add16(quarter, camera_x) & NAT_X;
        cpu->d[1] = nat_with_w(cpu->d[1], camera_x); /* MOVE.W D0,D1 */
        /* MOVE.W, MOVE.W, MOVE.W, ASR.W, ADD.W, MOVE.W, BRA.W */
        cycles += 20u + 12u + 4u + 10u + 4u + 12u + 10u;
    }
    nat_w16(cpu, BACK_X, back_x);

    /* The tail at $0037FC. */
    uint32_t tail = TAIL_LISTS + nat_sx16(nat_r16(cpu, STAGE));
    tail += nat_sx16(nat_r16(cpu, tail));
    cpu->a[0] = tail;
    cycles += 8u + 12u + 12u + 12u + 12u + 12u; /* LEA, MOVE.W, LEA, ADDA.W, MOVE.W, CMP.W */
    if (back_x == nat_r16(cpu, LAST_COLUMN)) {
        cycles += 10u; /* BEQ */
    } else {
        nat_w16(cpu, LAST_COLUMN, back_x);
        nat_w16(cpu, DRAW_X, back_x);
        nat_w32(cpu, sp - 8u, tail); /* MOVE.L A0,-(A7) */
        nat_w16(cpu, DRAW_Y, nat_r16(cpu, BACK_Y));
        cpu->d[5] = nat_r32(cpu, PLANE_COMMAND);
        cpu->d[0] = nat_with_w(cpu->d[0], back_x);
        nat_set_ccr(cpu, x | nat_ccr_nz32(cpu->d[5]));
        cpu->a[7] = sp - 8u;
        /* BEQ, MOVE.W, MOVE.W, MOVE.L, MOVE.W, MOVE.L, BSR */
        nat_spend(cpu, cycles + 8u + 12u + 12u + 12u + 20u + 16u + 18u);
        cycles = sor2_003be0_draw_column(cpu) + 16u;
        if (cpu->faulted) return 0u;
        cpu->a[0] = nat_r32(cpu, sp - 8u); /* MOVEA.L (A7)+,A0 */
        cpu->a[7] = sp;
        cycles += 12u;
    }
    cpu->d[4] = nat_with_w(cpu->d[4], 0x00F0u);
    const uint16_t row = nat_r16(cpu, BACK_Y);
    cpu->d[0] = nat_with_w(cpu->d[0], row);
    const uint16_t last_row = nat_r16(cpu, LAST_ROW);
    cycles += 8u + 12u + 12u; /* MOVE.W #$F0, MOVE.W, CMP.W */
    if (row == last_row) {
        nat_set_ccr(cpu, x | nat_ccr_cmp16(row, last_row));
        return cycles + 10u; /* BEQ.W */
    }
    cycles += 12u; /* BEQ.W not taken */
    if (row < last_row) {
        cpu->d[4] = nat_with_w(cpu->d[4], 0u); /* BCC not taken, MOVE.W #0 (never on the route) */
        cycles += 8u + 8u;
    } else {
        cycles += 10u; /* BCC */
    }
    nat_w16(cpu, LAST_ROW, row);
    nat_w16(cpu, DRAW_Y, row);
    nat_w16(cpu, DRAW_X, nat_r16(cpu, BACK_X));
    cpu->d[5] = nat_r32(cpu, PLANE_COMMAND);
    nat_set_ccr(cpu, x | nat_ccr_nz32(cpu->d[5]));
    /* MOVE.W, MOVE.W, MOVE.W, MOVE.L, BRA.W to $003CCA, whose RTS is ours */
    nat_spend(cpu, cycles + 12u + 12u + 20u + 16u + 10u);
    return sor2_003cca_draw_row(cpu);
}
